#include "spi/spi.h"

#include "ch5xxhw.h"
#define CS PA12
#define CLK PA13
#define SDA PA14

#define SPI_CLK_DIV 12;

#define spi_idle() (R8_SPI0_INT_FLAG & RB_SPI_FREE)
// write 1 to clear
#define spi_dmi_end() (R8_SPI0_INT_FLAG & RB_SPI_IF_DMA_END)

// keep track for DMA buffers larger than 4095
u32 g_spi_buf_counter = 0;

void spi_init_def() {
    R8_SPI0_CTRL_MOD = RB_SPI_MOSI_OE | RB_SPI_SCK_OE;
	R8_SPI0_CTRL_CFG &= ~RB_SPI_DMA_ENABLE | RB_SPI_MST_DLY_EN; /* Use FIFO by default */
    R8_SPI0_CLOCK_DIV = SPI_CLK_DIV;
}

void spi_dma_send(void* restrict dma_buf, u32 buf_len, bool loop) {
	R32_SPI0_DMA_BEG = (u32) &dma_buf;
	R32_SPI0_DMA_END = buf_len + (u32) &dma_buf;
    R8_SPI0_CTRL_CFG |= RB_SPI_DMA_ENABLE | RB_SPI_DMA_LOOP;

    if (!loop)
        R8_SPI0_CTRL_CFG &= ~RB_SPI_DMA_LOOP;

    // Start SPI TX by setting number of bytes
    // Data is pulled via DMA
    R16_SPI0_TOTAL_CNT = buf_len;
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
        R8_SPI0_CTRL_MOD &= ~(RB_SPI_FIFO_DIR | RB_SPI_DMA_ENABLE); // set FIFO out
        R8_SPI0_FIFO = data[i];
    }
}
