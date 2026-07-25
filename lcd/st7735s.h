#ifndef ST7735S_H
#define ST7735S_H

#include "ch32fun.h"

#define LCD_WIDTH 128
#define LCD_HEIGHT 128

typedef enum {
    LCD_MADCTL_MY  = 1<<7, /* Row Address Order */
    LCD_MADCTL_MX  = 1<<6, /* Column Address Order */
    LCD_MADCTL_MV  = 1<<5, /* Row / Column Exchange */
    LCD_MADCTL_ML  = 1<<4, /* Vertical Refresh Order */
    LCD_MADCTL_BGR = 1<<3, /* RGB or BGR Order */
    LCD_MADCTL_MH  = 1<<2, /* Horizontal Refresh Order */
} __attribute__((flag_enum)) lcd_madctl;

typedef enum {
    LCD_TEARING_OFF = 255, /* no tearing */
    LCD_TEARING_V   = 0,   /* Vertical tearing */
    LCD_TEARING_VH  = 1,   /* V+H tearing */
} ldc_tearing;

typedef enum {
    LCD_GAMMA_PREDEFINED_1 = (1<<0),
    LCD_GAMMA_PREDEFINED_2 = (1<<1),
    LCD_GAMMA_PREDEFINED_3 = (1<<2),
    LCD_GAMMA_PREDEFINED_4 = (1<<3),
} __attribute__((flag_enum)) lcd_gamma;

typedef enum {
    LCD_PIXEL_FORMAT_444 = 3, /* 12-bit/pixel */
    LCD_PIXEL_FORMAT_565 = 5, /* 16-bit/pixel */
    LCD_PIXEL_FORMAT_666 = 6, /* 18-bit/pixel */
} lcd_pixfmt;

typedef enum {
    LCD_565_BLACK	= 0x0000,
    LCD_565_WHITE	= 0xFFFF,
    LCD_565_RED	    = 0xF800,
    LCD_565_GREEN	= 0x07E0,
    LCD_565_BLUE	= 0x001F,
    LCD_565_CYAN	= 0x07FF,
    LCD_565_MAGENTA	= 0xF81F,
    LCD_565_YELLOW	= 0xFFE0,
    LCD_565_ORANGE	= 0xFC00,
} lcd_565_ccolor;

typedef enum {
    NOP       = 0x00,
    SWRESET   = 0x01, /* Software Reset */
    RDDID     = 0x04, /* Read Display ID */
    RDDST     = 0x09, /* Read Display Status */
    RDDPM     = 0x0a, /* Read Display Power Mode */
    RDDMADCTL = 0x0b, /* Read Display MADCTL */
    RDDCOLMOD = 0x0c, /* Read Display Pixel Format */
    RDDIM     = 0x0d, /* Read Display Image Mode */
    RDDSM     = 0x0e, /* Read Display Signal Mode */
    RDDSDR    = 0x0f, /* Read Display Self-Diagnostic Result */
    SLPIN     = 0x10, /* Sleep In */
    SLPOUT    = 0x11, /* Sleep Out */
    PTLON     = 0x12, /* Partial Display Mode On */
    NORON     = 0x13, /* Normal Display Mode On */
    INVOFF    = 0x20, /* Display Inversion Off */
    INVON     = 0x21, /* Display Inversion On */
    GAMSET    = 0x26, /* Gamma Set */
    DISPOFF   = 0x28, /* Display Off */
    DISPON    = 0x29, /* Display On */
    CASET     = 0x2a, /* Column Address Set */
    RASET     = 0x2b, /* Row Address Set */
    RAMWR     = 0x2c, /* Memory Write */
    RGBSET    = 0x2d, /* Color Setting 4k, 65k, 262k */
    RAMRD     = 0x2e, /* Memory Read */
    PTLAR     = 0x30, /* Partial Area */
    SCRLAR    = 0x33, /* Scroll Area Set */
    TEOFF     = 0x34, /* Tearing Effect Line OFF */
    TEON      = 0x35, /* Tearing Effect Line ON */
    MADCTL    = 0x36, /* Memory Data Access Control */
    VSCSAD    = 0x37, /* Vertical Scroll Start Address of RAM */
    IDMOFF    = 0x38, /* Idle Mode Off */
    IDMON     = 0x39, /* Idle Mode On */
    COLMOD    = 0x3a, /* Interface Pixel Format */
    RDID1     = 0xda, /* Read ID1 Value */
    RDID2     = 0xdb, /* Read ID2 Value */
    RDID3     = 0xdc, /* Read ID3 Value */
    FRMCTR1   = 0xb1, /* Frame Rate Control in normal mode, full colors */
    FRMCTR2   = 0xb2, /* Frame Rate Control in idle mode, 8 colors */
    FRMCTR3   = 0xb3, /* Frame Rate Control in partial mode, full colors */
    INVCTR    = 0xb4, /* Display Inversion Control */
    PWCTR1    = 0xc0, /* Power Control 1 */
    PWCTR2    = 0xc1, /* Power Control 2 */
    PWCTR3    = 0xc2, /* Power Control 3 in normal mode, full colors */
    PWCTR4    = 0xc3, /* Power Control 4 in idle mode 8colors */
    PWCTR5    = 0xc4, /* Power Control 5 in partial mode, full colors */
    VMCTR1    = 0xc5, /* VCOM Control 1 */
    VMOFCTR   = 0xc7, /* VCOM Offset Control */
    WRID2     = 0xd1, /* Write ID2 Value */
    WRID3     = 0xd2, /* Write ID3 Value */
    NVFCTR1   = 0xd9, /* NVM Control Status */
    NVFCTR2   = 0xde, /* NVM Read Command */
    NVFCTR3   = 0xdf, /* NVM Write Command */
    GMCTRP1   = 0xe0, /* Gamma '+'Polarity Correction Characteristics Setting */
    GMCTRN1   = 0xe1, /* Gamma '-'Polarity Correction Characteristics Setting */
    GCV       = 0xfc, /* Gate Pump Clock Frequency Variable */
} ST7735S_Op;

void init_lcd();

/* Set active color in current color format!
 * returns previous active color */
u16 setColor(u16 color);
/* Select are on screen to fill
 * returns: area of a selected window
 */
u32 setWindow(u8 x0, u8 y0, u8 x1, u8 y1);
void fillWindow(u16 color, u16 size);

void drawPixel(u8 x, u8 y);
void blit(u8* buf, u32 len);

/* Raw command interface */
void TransmitData(const u8* restrict data, u16 len);
void TransmitCmd(const u8* restrict data, u16 len);

#endif
