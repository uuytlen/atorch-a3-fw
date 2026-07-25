#include "st7735s.h"
#include "spi/spi.h"
#include "utils/utils.h"
// #include "ST7735S/st7735s_compat.h"

#include <stdint.h>
#include <stdio.h>
#define PIN_MOSI PA14
#define PIN_SCK PA13
#define PIN_CS PA12
#define PIN_RS PA15
#define PIN_RST PB23

__attribute__((section(".dma_safe"))) 
u16 color_fg = LCD_565_MAGENTA;
__attribute__((section(".dma_safe"))) 
u8 lcd_dma_buf[4095];

void TransmitOp(u8 op) {
    funDigitalWrite(PIN_RS, 0);
    spi_send_blocking(&op, 1);
}

void init_lcd() {
    u8 cmd;
    /* funDigitalWrite(PIN_RST, 0);
    Delay_Ms(10);
    funDigitalWrite(PIN_RST, 1);
    Delay_Ms(250); */
    spi_fifo_enqueue(SLPOUT);
    puts("l1\r");
    // Delay_Ms(250);
    spi_fifo_enqueue(NORON);
    // Delay_Ms(120);
    spi_fifo_enqueue(COLMOD);
    puts("l2");
    cmd = LCD_PIXEL_FORMAT_565;
    spi_enque_transfer(to_ptr(cmd), 1, 1);
    puts("l3");
    spi_fifo_enqueue(MADCTL);
    puts("l4");
    cmd = 0x14;
    spi_enque_transfer(to_ptr(cmd), 1, 1);
    // Delay_Ms(10);
    spi_fifo_enqueue(DISPON);
    funDigitalWrite(PIN_RS, 1);
    spi_flush();
}

u16 setColor(u16 color){
    u16 tmp = color_fg;
    color_fg = color;
    return tmp;
}

u32 setWindow(u8 x0, u8 y0, u8 x1, u8 y1) {
    u8 tmp[5] = {CASET, 0x00, x0, 0x00, x1};
    TransmitCmd(tmp, 5);
    tmp[0] = RASET;
    tmp[2] = y0;
    tmp[4] = y1;
    TransmitCmd(tmp, 5);

    return (LCD_WIDTH * y0 + x0) - (LCD_WIDTH * y1 + x1);
}

void blit(u8* buf, u32 len) {
    spi_fifo_enqueue(RAMWR);
    spi_enque_transfer(buf, len, len);
}

void fillWindow(u16 color, u16 len) {
    spi_fifo_enqueue(RAMWR);
    spi_enque_transfer(&color, 1, len);
}

/* void TransmitData(const u8* restrict data, u16 len) {
    spi_enque_transfer((void*)data, len, len);
} */

void TransmitCmd(const u8* restrict cmd, u16 len) {
    spi_fifo_enqueue(*cmd++);
    if (--len) {
        if (len & 1) {
            spi_enque_transfer(to_ptr(*cmd), 1, 1);
            len--;
        }
        for (int i = 0; i < len; i+=2) {
            spi_enque_transfer((void*)cmd, 2, 2);
        }
    }
}
