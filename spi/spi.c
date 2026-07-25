#include "spi/spi.h"

#include "ch32fun.h"
#include "ch5xxhw.h"
#include "utils/error.h"
#include "utils/ring.h"
#include <stdio.h>
#define CS PA12
#define CLK PA13
#define SDA PA14

#define SPI_CLK_DIV 12
#define SPI_QUEUE_FACTOR 8
#define SPI_QUEUE_LEN ((1 << SPI_QUEUE_FACTOR) - 1)

#define spi_idle() (R8_SPI0_INT_FLAG & RB_SPI_FREE)
// write 1 to clear
#define spi_dmi_end() (R8_SPI0_INT_FLAG & RB_SPI_IF_DMA_END)
#define spi_is_looping() (R8_SPI0_CTRL_CFG & RB_SPI_DMA_LOOP;)

/* WARN: Hardware specific implementation of DMA tagged pointer
 * On CH573 only the last 14bits of DMA pointer are valid.
 * So we can pack 18bits of data into it without bit-fiddling on dma end */
typedef struct {
    u16 repeat:5; // make 0 a sentinel to sifgnify FIFO access!
    u16 single:1; // for single color stored in place of a pointer
    u16 buf_len:12;
} dma_tag;

typedef struct {
    dma_tag tag;
    u16 ptr;
} dma_op;

__attribute__((section(".dma_safe"))) 
struct {
    ring_info info;
    dma_op dma_queue[SPI_QUEUE_LEN];
} dma_buf;

/***---------- Ring buffer methods START ----------***/
#define ring_last_idx() ((dma_buf.info.offset + dma_buf.info.capacity - 1) & SPI_QUEUE_LEN)
#define ring_next_idx() ((dma_buf.info.offset + dma_buf.info.capacity) & SPI_QUEUE_LEN)
dev_error_t ring_push(dma_op obj) {
    puts("rp1\r");
    printf("rb.cap: %d, rb.off: %d @ 0x%x\r\n", dma_buf.info.capacity, dma_buf.info.offset, (u32) &dma_buf);
    if (dma_buf.info.capacity == SPI_QUEUE_LEN)
        return EWOULDBLOCK; // ring is full!

    puts("rp2");
    u32 idx = ring_next_idx();
    puts("rp3");
    dma_buf.dma_queue[idx] = obj;
    puts("rp4");
    dma_buf.info.capacity++;

    return OK;
}

dev_error_t ring_pop_last(dma_op* ret) {
    if (dma_buf.info.capacity == 0)
        return ENODATA;

    u32 idx = ring_last_idx() - 1;
    *ret = dma_buf.dma_queue[idx];
    dma_buf.info.capacity--;
    return OK;
}

dev_error_t ring_pop_first(dma_op* ret) {
    if (dma_buf.info.capacity == 0)
        return ENODATA;

    *ret = dma_buf.dma_queue[dma_buf.info.offset];
    dma_buf.info.capacity--;
    dma_buf.info.offset = (dma_buf.info.offset + 1) & SPI_QUEUE_LEN;
    return OK;
}
/***--------- Ringbuffer methods END ------------***/

void spi_init_def() {
    dma_buf.info = (ring_info) {0,0};
    R8_SPI0_CTRL_MOD = RB_SPI_MOSI_OE | RB_SPI_SCK_OE;
	// R8_SPI0_CTRL_CFG &= ~RB_SPI_DMA_ENABLE | RB_SPI_MST_DLY_EN;
    R8_SPI0_CLOCK_DIV = SPI_CLK_DIV;

    R8_SPI0_INTER_EN |= RB_SPI_IE_DMA_END;
    NVIC_EnableIRQ(SPI0_IRQn); 
}

/* maximum send_len/buf_len ratio is 31 */
dev_error_t spi_enque_transfer(void* restrict buf, u32 buf_len, u32 send_len) {
    assert(send_len < 4095 && "ch573 DMA can only transfer uo to 4095 bytes at a time!");

    dev_error_t res;
    dma_op op;

    if (buf_len == 2) {
        /* inline buffer */
        op.ptr = *(u16*)buf;
        op.tag.single = true;
        // swap 'repeat' and 'buf_len' for small buffers!
        op.tag.buf_len = send_len;
        op.tag.repeat = buf_len;
    } if (buf_len == 1) { 
        op.ptr = *(u8*)buf;
        op.tag.single = true;
        op.tag.buf_len = send_len;
        op.tag.repeat = buf_len;
    } else {
        op.tag.single = false;
        op.ptr = (u16)(u32)buf;
        op.tag.buf_len = buf_len;
        op.tag.repeat = send_len / buf_len;
    }
    res = ring_push(op);
    return res;
}

dev_error_t spi_fifo_enqueue(u8 msg) {
    dma_op op = {
        .tag.repeat = 0,
        .ptr = msg,
    };
    puts("sp1\r");
    dev_error_t res = ring_push(op);
    puts("sp2");
    return res;
}

inline void spi_stop() {
    dma_buf.info.capacity = 0;
    R8_SPI0_CTRL_MOD |= RB_SPI_ALL_CLEAR;
}


dev_error_t spi_dma_send(void* restrict buf, u32 buf_len, u32 send_len) {
    puts("sds1\r");
    // assert(send_len < 4095 && "ch573 DMA can only transfer uo to 4095 bytes at a time!");
    /* if (!spi_idle())
        return EBUSY; */

	R32_SPI0_DMA_BEG = (u32) buf;
	R32_SPI0_DMA_END = (u32) buf + buf_len;
    puts("sds2");
    R8_SPI0_CTRL_CFG |= RB_SPI_DMA_ENABLE | RB_SPI_DMA_LOOP;

    // Start SPI TX by setting number of bytes
    puts("sds3");
    R16_SPI0_TOTAL_CNT = send_len;

    return OK;
}

/* 
 * HACK: made for the ST7735 wired to MOSI, where HW 2wire mode is useless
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
    R8_SPI0_CTRL_CFG &= ~RB_SPI_DMA_ENABLE; // disable DMA
    R8_SPI0_CTRL_MOD &= ~RB_SPI_FIFO_DIR; // set FIFO out
    R16_SPI0_TOTAL_CNT = len;
    for (int i = 0; i < len; i++) {
        if (R8_SPI0_FIFO_COUNT == 8) {
            while (R8_SPI0_FIFO_COUNT); // wait for SPI to finish
        }
        R8_SPI0_FIFO = data[i];
    }
}

void send_byte(u8 msg) {
    R8_SPI0_CTRL_CFG &= ~RB_SPI_DMA_ENABLE; // disable DMA
    R8_SPI0_FIFO = msg;
    R16_SPI0_TOTAL_CNT = 1;
}

static void queue_next() {
    puts("sd1\r");
    dma_op op;
    if (ring_pop_first(&op) != OK) // queue empty
        return; // nothing to do

    puts("sp2");
    if (!op.tag.repeat) {
        // send with FIFO
        funDigitalWrite(PA15, 0); // Ugly hack for st7735 command bytes
        R8_SPI0_INT_FLAG |= RB_SPI_IF_CNT_END; // sanity-check pre clear flag
        R8_SPI0_INTER_EN |= RB_SPI_IE_CNT_END;
        puts("spb");
        send_byte((u8)op.ptr);
        return;
    }

    puts("sp3");
    if (op.tag.single) {
        spi_dma_send(&op.ptr, op.tag.repeat, op.tag.buf_len * op.tag.repeat);
    } else {
        spi_dma_send((void*)(u32)op.ptr, op.tag.repeat, op.tag.buf_len * op.tag.repeat);
    }
}

void spi_flush() {
    queue_next();
}

__attribute__((interrupt))
void SPI0_IRQHandler() {
    printf("buf: %d\n\n", dma_buf.info.capacity);
    if (!dma_buf.info.capacity) 
        spi_stop();

    if (R8_SPI0_INT_FLAG & RB_SPI_IF_DMA_END) {
        R8_SPI0_INT_FLAG |= RB_SPI_IF_DMA_END; // clear interrupt flag
        queue_next();
    } else if (R8_SPI0_INT_FLAG & RB_SPI_IF_CNT_END) {
        R8_SPI0_INT_FLAG |= RB_SPI_IF_CNT_END;
        R8_SPI0_INTER_EN &= ~RB_SPI_IE_CNT_END;
        funDigitalWrite(PA15, 1); // Ugly hack for st7735 command bytes
        queue_next();
    }
}
