#include "st7735s.h"
#include "spi/spi.h"
// #include "ST7735S/st7735s_compat.h"

#include <stdint.h>
#define PIN_MOSI PA14
#define PIN_SCK PA13
#define PIN_CS PA12
#define PIN_RS PA15
#define PIN_RST PB23

#ifdef CH571_CH573
__attribute__((section(".dma_safe"))) 
#endif
u16 color_fg = LCD_565_MAGENTA;
/* #ifdef CH571_CH573
__attribute__((section(".dma_safe"))) 
#endif
u8 dma_pix_buf[4095]; */

void init_lcd() {
    u8 cmd;
    /* funDigitalWrite(PIN_RST, 0);
    Delay_Ms(10);
    funDigitalWrite(PIN_RST, 1);
    Delay_Ms(250); */
    TransmitOp(SLPOUT);
    // Delay_Ms(250);
    TransmitOp(NORON);
    // Delay_Ms(120);
    TransmitOp(COLMOD);
    cmd = LCD_PIXEL_FORMAT_565;
    TransmitData(&cmd, 1);
    TransmitOp(MADCTL);
    cmd = 0x14;
    TransmitData(&cmd, 1);
    // Delay_Ms(10);
    TransmitOp(DISPON);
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
    TransmitOp(RAMWR);
    spi_dma_send(buf, len, true);
}

void fillWindow(u16 color, u16 len) {
    TransmitOp(RAMWR);
    spi_dma_send(&color, len, true);
}

void TransmitOp(u8 op) {
    funDigitalWrite(PIN_RS, 0);
    spi_send_blocking(&op, 1);
}

void TransmitData(const u8* restrict data, u16 len) {
    funDigitalWrite(PIN_RS, 1);
    spi_send_blocking(data, len);
}

void TransmitCmd(const u8* restrict cmd, u16 len) {
    TransmitOp(*cmd++);
    if (--len)
       TransmitData(cmd, len);
}
