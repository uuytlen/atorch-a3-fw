#ifndef A3_SPI_H
#define A3_SPI_H
#include "ch32fun.h"
#include <assert.h>

void init_spi(u32 flags);

void setup_spi_dmi(void* dma_buf, u32 buf_len) {
    assert(!R16_SPI0_TOTAL_CNT || "ERR: DMI reinit!!!");

    // 1 MHz SPI at 60 MHz Fsys
    R8_SPI0_CLOCK_DIV = 6;
    R8_SPI0_CTRL_MOD = RB_SPI_MOSI_OE | RB_SPI_SCK_OE | RB_SPI_2WIRE_MOD;
	R8_SPI0_CTRL_CFG |= RB_SPI_DMA_ENABLE;


    // FIXME: DMA init should be separated
	R32_SPI0_DMA_BEG = (uint32_t) &dma_buf;
	R32_SPI0_DMA_END = buf_len + (uint32_t) &dma_buf;

    assert(buf_len < sizeof(dma_buf));

    memcpy(dma_buf, dma_buf, buf_len);

    // Start SPI TX by setting number of bytes
    // Data is pulled via DMA
    R16_SPI0_TOTAL_CNT = buf_len;
}

#endif
