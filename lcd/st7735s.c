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
#ifdef CH571_CH573
__attribute__((section(".dma_safe"))) 
#endif
u8 dma_buf[4095];

void init_lcd() {
    u8 cmd;
    funDigitalWrite(PIN_RST, 0);
    Delay_Ms(10);
    funDigitalWrite(PIN_RST, 1);
    Delay_Ms(10);
	funDigitalWrite( PIN_CS, 0);
    cmd = 0x11; // Sleep out
    TransmitOp(cmd);
    Delay_Ms(250);
    cmd = 0x13; // Normal mode
    TransmitOp(cmd);
    Delay_Ms(10);
    cmd = 0x3a; // COLMOD
    TransmitOp(cmd);
    cmd = 0x05;
    TransmitData(1, &cmd);
    cmd = 0x36; // MADCTL mem access
    TransmitOp(cmd);
    cmd = 0x14;
    TransmitOp(cmd);
    Delay_Ms(10);
    cmd = 0x29; // DISPON
    TransmitOp(cmd);
}

u16 setColor(u16 color){
    u16 tmp = color_fg;
    color_fg = color;
    return tmp;
}

void drawAALine(axis_t axis, u8 x, u8 y, u8 len) {
    u8 tmp[] = {axis, 0x00, x, 0x00, x + len};
    TransmitCmd(sizeof(tmp), tmp);
    *tmp = 0x2a; // CASET
    SPI_TransmitCmd(1, tmp);
    *tmp = 0x00;
    SPI_TransmitData(1, tmp);
    *tmp = 0x10;
    SPI_TransmitData(1, tmp);
    *tmp = 0x00;
    SPI_TransmitData(1, tmp);
    *tmp = 0x50;
    SPI_TransmitData(1, tmp);

    *tmp = 0x2b; // PASET
    SPI_TransmitCmd(1, tmp);
    *tmp = 0x00;
    SPI_TransmitData(1, tmp);
    *tmp = 0x10;
    SPI_TransmitData(1, tmp);
    *tmp = 0x00;
    SPI_TransmitData(1, tmp);
    *tmp = 0x50;
    SPI_TransmitData(1, tmp);

    *tmp = 0x2C; // RAMWR
    SPI_TransmitCmd(1, tmp);
}

void setWindow(u8 x0, u8 y0, u8 x1, u8 y1) {
    u8 tmp[5] = {CASET, 0x00, x0, 0x00, x1};
    TransmitCmd(sizeof(tmp), tmp);
    tmp[0] = RASET;
    tmp[2] = y0;
    tmp[4] = y1;
    TransmitCmd(sizeof(tmp), tmp);
}

void drawBox(u8 x0, u8 y0, u8 x1, u8 y1) {
    setWindow(x0, y0, x1, y1);
    TransmitOp(RAMWR);
}

void TransmitOp(u8 op) {
    funDigitalWrite(PIN_RS, 0);
    spi_send_blocking(&op, 1);
}

void TransmitData(uint16_t len, const u8* restrict data) {
    funDigitalWrite(PIN_RS, 1);
    spi_send_blocking(data, len);
}

void TransmitCmd(uint16_t len, const u8* restrict cmd) {
    TransmitOp(*cmd++);
    if (--len)
       TransmitData(len, cmd);
}
