#ifndef A3_SPI_H
#define A3_SPI_H
#include "ch32fun.h"
#include <assert.h>
#include <stdbool.h>

#include "utils/error.h"

#define DMI_MAX_TRANSFER 4095

#ifndef SPI0_PIN_ALT
#   define PIN_CS   PA12
#   define PIN_SCK  PA13
#   define PIN_MOSI  PA14
#   define PIN_MISO PA15
#else
#   define PIN_CS   PB12
#   define PIN_SCK  PB13
#   define PIN_MOSI  PB14
#   define PIN_MISO PB15
#endif

#define SPI_CLK_DIV 60
#define SPI_QUEUE_FACTOR 6
#define SPI_QUEUE_LEN 0x0f //((1 << SPI_QUEUE_FACTOR) - 1)

#define spi_idle() (R8_SPI0_INT_FLAG & RB_SPI_FREE)
// write 1 to clear
#define spi_dmi_end() (R8_SPI0_INT_FLAG & RB_SPI_IF_DMA_END)
#define spi_is_looping() (R8_SPI0_CTRL_CFG & RB_SPI_DMA_LOOP)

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
