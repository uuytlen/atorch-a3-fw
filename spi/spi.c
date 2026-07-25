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

/* WARN: Hardware specific implementation of DMA tagged pointer
 * On CH573 only the last 14bits of DMA pointer are valid.
 * So we can pack 18bits of data into it without bit-fiddling on dma end */
typedef struct {
    u16 buf_len:12;
    u16 repeat:5;
    u16 single:1; // for single color stored in place of a pointer
} dma_tag;

/* BUG: set the buffer first, then the tag */
typedef struct {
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

/* maximum send_len/buf_len ratio is 31 */
dev_error_t spi_enque_transfer(u8* restrict buf, u32 buf_len, u32 send_len) {
    assert(send_len < 4095 && "ch573 DMA can only transfer uo to 4095 bytes at a time!");
    assert(send_len != 1 && "this implementation focuses on efficient transfer of 16 bit "
                            "values, please use fifo for single byte transfers!");

    dma_op op;
    op.tag.buf_len = buf_len;

    if (buf_len == 2) {
        /* inline buffer */
        op.ptr = (buf[0] << 8) | buf[1];
        op.tag.single = true;
        return ring_push(op);
    } // else

    op.tag.single = false;
    op.ptr = (u16)(u32)buf;
    op.tag.repeat = send_len / buf_len;
    return ring_push(op);
}

inline void spi_stop() {
    dma_buf.info.capacity = 0;
    R8_SPI0_CTRL_MOD |= RB_SPI_ALL_CLEAR;
}


dev_error_t spi_dma_send(void* restrict buf, u32 buf_len, u32 send_len) {
    assert(send_len < 4095 && "ch573 DMA can only transfer uo to 4095 bytes at a time!");
    if (!spi_idle())
        return EBUSY;

	R32_SPI0_DMA_BEG = (u32) &buf;
	R32_SPI0_DMA_END = (u32) &buf + buf_len;
    R8_SPI0_CTRL_CFG |= RB_SPI_DMA_ENABLE | RB_SPI_DMA_LOOP;

    if (buf_len < send_len)
        R8_SPI0_CTRL_CFG &= ~RB_SPI_DMA_LOOP;

    // Start SPI TX by setting number of bytes
    R16_SPI0_TOTAL_CNT = send_len;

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
    if (!(R8_SPI0_INT_FLAG & RB_SPI_IF_DMA_END) || !dma_buf.info.capacity)
        return;
    R8_SPI0_INT_FLAG |= RB_SPI_IF_DMA_END;

    dma_op op;
    if (ring_pop_first(&op) != OK) // queue empty
        return; // nothing to do

    if (op.tag.single) {
        spi_dma_send(&op.ptr, 2, op.tag.buf_len * op.tag.repeat);
    }
    spi_dma_send((void*)(u32)op.ptr, op.tag.buf_len, op.tag.buf_len * op.tag.repeat);
}

__attribute__((interrupt))
void SPI_IRQHandler() {
    dma_irq_handler();
}
