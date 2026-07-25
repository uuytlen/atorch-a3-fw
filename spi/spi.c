#include "spi/spi.h"

#include "ch5xxhw.h"
#include "utils/error.h"
#include "utils/ring.h"
#define CS PA12
#define CLK PA13
#define SDA PA14

#define SPI_CLK_DIV 12
#define SPI_QUEUE_FACTOR 6
#define SPI_QUEUE_LEN (1 << SPI_QUEUE_FACTOR)

#define spi_idle() (R8_SPI0_INT_FLAG & RB_SPI_FREE)
// write 1 to clear
#define spi_dmi_end() (R8_SPI0_INT_FLAG & RB_SPI_IF_DMA_END)
#define spi_is_looping() (R8_SPI0_CTRL_CFG & RB_SPI_DMA_LOOP;)

// keep track for DMA buffers larger than 4095
u32 g_spi_buf_counter = 0;

/* WARN: Hardware specific implementation of DMA tagged pointer
 * On CH573 only the last 14bits of DMA pointer are valid.
 * So we can pack 18bits of data into it without bit-fiddling on dma end */
typedef struct {
    u16 buf_len:12;
    u16 single:1; // for single color stored in place of a pointer
    u16 repeat:5;
} dma_tag;

/* BUG: set the buffer first, then the tag */
typedef union {
    dma_tag tag;
    u16 ptr;
} dma_op;

/* XXX: featuregate this to optionaly save memory? */
__attribute__((section(".dma_safe"))) 
struct {
    ring_info info;
    dma_op dma_queue[SPI_QUEUE_LEN];
} dma_buf;

/*** Ring buffer methods ***/
#define ring_last_idx() ((dma_buf.info.offset + dma_buf.info.capacity) & (SPI_QUEUE_LEN - 1))
dev_error_t ring_push(dma_op obj) {
    if (dma_buf.info.capacity == SPI_QUEUE_LEN - 1)
        return EWOULDBLOCK; // ring is full!

    u32 idx = ring_last_idx();
    dma_buf.dma_queue[idx] = obj;
    dma_buf.info.capacity++;

    return OK;
}

dev_error_t ring_pop_last(dma_op* ret) {
    if (dma_buf.info.capacity == 0)
        return ENODATA;

    u32 idx = ring_last_idx();
    *ret = dma_buf.dma_queue[idx];
    dma_buf.info.capacity--;
    return OK;
}

dev_error_t ring_pop_first(dma_op* ret) {
    if (dma_buf.info.capacity == 0)
        return ENODATA;

    *ret = dma_buf.dma_queue[dma_buf.info.offset];
    dma_buf.info.capacity--;
    dma_buf.info.offset = (dma_buf.info.offset + 1) & (SPI_QUEUE_LEN - 1);
    return OK;
}
/*** Ringbuffer methods END ***/

void spi_init_def() {
    dma_buf.info = (ring_info) {0,0};
    R8_SPI0_CTRL_MOD = RB_SPI_MOSI_OE | RB_SPI_SCK_OE;
	R8_SPI0_CTRL_CFG &= ~RB_SPI_DMA_ENABLE | RB_SPI_MST_DLY_EN; /* Use FIFO by default */
    R8_SPI0_CLOCK_DIV = SPI_CLK_DIV;
}

dev_error_t spi_enque_transfer(u8* restrict buf, u32 size, bool loop) {

    return OK;
}

inline void spi_stop() {
    g_spi_buf_counter = 0;
    R8_SPI0_CTRL_MOD |= RB_SPI_ALL_CLEAR;
}


dev_error_t spi_dma_send(void* restrict dma_buf, u32 buf_len, bool loop) {
    if (!spi_idle())
        return EBUSY;

	R32_SPI0_DMA_BEG = (u32) &dma_buf;
	R32_SPI0_DMA_END = buf_len + (u32) &dma_buf;
    R8_SPI0_CTRL_CFG |= RB_SPI_DMA_ENABLE | RB_SPI_DMA_LOOP;

    if (!loop)
        R8_SPI0_CTRL_CFG &= ~RB_SPI_DMA_LOOP;

    // Start SPI TX by setting number of bytes
    // Data is pulled via DMA
    R16_SPI0_TOTAL_CNT = buf_len;

    return OK;
}

/* 
 * HACK: made for the ST7735 wied to MOSI, where HW 2wire mode is n/a
 * Uses the default SPI pins PA14(MOSI) and PA13(CLK)
 */
void sw_spi_recieve_2w(char* restrict buf, int len) {
    char tmp = R8_SPI0_CTRL_MOD; // & (RB_SPI_MOSI_OE | RB_SPI_SCK_OE);
    R8_SPI0_CTRL_MOD &= ~(RB_SPI_MOSI_OE | RB_SPI_SCK_OE); // take control from HW spi
    Delay_Ms(100);
    funPinMode(SDA, GPIO_ModeIN_Floating); // Set MOSI to HiZ input
    funDigitalWrite(CLK, 0);
    Delay_Ms(100);
    funDigitalWrite(CS, 0);
    Delay_Ms(2);

    /* Dummy CLK cycle*/
    funDigitalWrite(CLK, 1);
    Delay_Ms(4);
    funDigitalWrite(CLK, 0);
    Delay_Ms(4);

    for (int i=0; i < len; i++) {
        int sr = 0x1;
        while (!(sr & 0x100)) {
            sr = sr << 1;
            funDigitalWrite(CLK, 1); // CLK rising edge
            Delay_Ms(2);
            sr |= funDigitalRead(SDA); // Sample SDA
            funDigitalWrite(CLK, 0); // CLK falling edge (slave should shift out bit here)
            Delay_Ms(2);
        }
        buf[i] = sr & 0xFF;
    }

	funPinMode(PA14, GPIO_ModeOut_PP_20mA);
    R8_SPI0_CTRL_MOD = tmp;

}

void spi_send_blocking(const u8* restrict data, u16 len) {
    while (!spi_idle()); // wait for SPI to finish
    R16_SPI0_TOTAL_CNT = len;
    for (int i = 0; i < len; i++) {
        if (R8_SPI0_FIFO_COUNT == 8) {
            while (R8_SPI0_FIFO_COUNT); // wait for SPI to finish
        }
        R8_SPI0_CTRL_MOD &= ~RB_SPI_FIFO_DIR; // set FIFO out
        R8_SPI0_FIFO = data[i];
    }
}

static void dma_irq_handler() {
    /* check if its a dma interrupt */
    if (!(R8_SPI0_INT_FLAG & RB_SPI_IF_DMA_END) || !g_spi_buf_counter)
        return;

    /* TODO: This just "tiles" the transfer buffer.
     * Implement the "next block" callback */
    if (g_spi_buf_counter > DMI_MAX_TRANSFER) {
        R16_SPI0_TOTAL_CNT = DMI_MAX_TRANSFER;
        g_spi_buf_counter -= DMI_MAX_TRANSFER;
    } else {
        R16_SPI0_TOTAL_CNT = g_spi_buf_counter;
        g_spi_buf_counter = 0;
    }
}

__attribute__((interrupt))
void SPI_IRQHandler() {
    dma_irq_handler();
}
