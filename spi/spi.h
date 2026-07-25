#ifndef A3_SPI_H
#define A3_SPI_H
#include "ch32fun.h"
#include <assert.h>
#include <stdbool.h>

#include "utils/error.h"

#define DMI_MAX_TRANSFER 4095

/* typedef struct {
    u8 div; // system clock divider for SPI
    int is_dmi:1;
    int master:1; // be an SPI master or slave?
    int two_wire:1;
    int output:1;
    int clk_mod:1;
    int big_endian:1;
} spi_cfg; */

void spi_init_def();
void spi_init_dmi_irq();
/* 
 * Stop the SPI transfer
 * Reset FIFO, counter and IF.
 */
void spi_stop();

dev_error_t spi_use_dmi();
dev_error_t spi_use_fifo();

dev_error_t spi_enque_transfer(void* restrict buf, u32 buf_len, u32 send_len);
dev_error_t spi_fifo_enqueue(u8 msg);
dev_error_t spi_dma_send(void* restrict dma_buf, u32 buf_len, u32 send_len);
void sw_spi_recieve_2w(char* restrict buf, int len);
void spi_send_blocking(const u8* restrict data, u16 len);
void send_byte(u8 msg);
void spi_flush();

#endif
