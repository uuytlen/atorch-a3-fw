#ifndef A3_SPI_H
#define A3_SPI_H
#include "ch32fun.h"
#include "ch5xxhw.h"
#include <assert.h>
#include <stdio.h>

extern u32 g_spi_buf_counter;

void init_spi(u32 flags);

void setup_spi_dmi(void* restrict dma_buf, u32 buf_len);
void sw_spi_recieve_2w(char* restrict buf, int len);
void spi_send_blocking(const u8* restrict data, u16 len);

#endif
