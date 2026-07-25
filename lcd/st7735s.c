/* MIT License
 * Copyright (c) 2021, Michal Kozakiewicz, github.com/michal037
 *
 * code repository: https://github.com/michal037/driver-ST7735S
 * code version: 3.0.0
 *
 * There are many references to ST7735S Datasheet in this code,
 * please provide it as well.
 * When updating a PDF, update all references to the appropriate
 * version and page. This will avoid delivering multiple PDF files.
 * Convention used: (pdf VERSION PAGE/S)
 * Convention example: (pdf v1.4 p10) or (pdf v1.4 p68-70)
 */

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h> /* memcpy */
#include "st7735s.h"

#define HIGH 1
#define LOW  0

/* documented in header; see struct lcd_t */
#define DATAMODE_ACTIVESTATE HIGH
#define RESET_ACTIVESTATE    LOW

/* default pixel format; Based on the Reset Table, see: (pdf v1.4 p89-91) */
#define INTERFACE_PIXEL_FORMAT_DEFAULT LCD_PIXEL_FORMAT_666

/* ST7735S driver commands (pdf v1.4 p5) */
#define LCD_CMD_SWRESET 0x01 /* Software Reset (pdf v1.4 p108) */
#define LCD_CMD_SLPIN   0x10 /* Sleep In (pdf v1.4 p119) */
#define LCD_CMD_SLPOUT  0x11 /* Sleep Out (pdf v1.4 p120) */
#define LCD_CMD_INVOFF  0x20 /* Display Inversion Off (pdf v1.4 p123) */
#define LCD_CMD_INVON   0x21 /* Display Inversion On (pdf v1.4 p124) */
#define LCD_CMD_GAMSET  0x26 /* Gamma Set (pdf v1.4 p125) */
#define LCD_CMD_DISPOFF 0x28 /* Display Off (pdf v1.4 p126) */
#define LCD_CMD_DISPON  0x29 /* Display On (pdf v1.4 p127) */
#define LCD_CMD_CASET   0x2A /* Column Address Set (pdf v1.4 p128-129) */
#define LCD_CMD_RASET   0x2B /* Row Address Set (pdf v1.4 p130-131) */
#define LCD_CMD_RAMWR   0x2C /* Memory Write (pdf v1.4 p132) */
#define LCD_CMD_TEOFF   0x34 /* Tearing Effect Line OFF (pdf v1.4 p139) */
#define LCD_CMD_TEON    0x35 /* Tearing Effect Line ON (pdf v1.4 p140) */
#define LCD_CMD_MADCTL  0x36 /* Memory Data Access Control (pdf v1.4 p142) */
#define LCD_CMD_IDMOFF  0x38 /* Idle Mode Off (pdf v1.4 p147) */
#define LCD_CMD_IDMON   0x39 /* Idle Mode On (pdf v1.4 p148) */
#define LCD_CMD_COLMOD  0x3A /* Interface Pixel Format (pdf v1.4 p150) */

#define PIN_RST PB23
#define PIN_DCX PA15

unsigned char pixel_format = INTERFACE_PIXEL_FORMAT_DEFAULT; // BUG: put into enum!

lcd_status_t lcd_writeData(const unsigned char* buffer, size_t length) {
    /* check inputs */
    if(buffer == NULL) {
        return LCD_FAIL;
    }
    if(length <= 0) {
        return LCD_FAIL;
    }

    /* write data to the display driver */
    funDigitalWrite(
        PIN_DCX,
        1
    );
    lcd_spiWrite(buffer, length);

    return LCD_OK;
}

lcd_status_t lcd_writeCommand(const unsigned char* buffer, size_t length) {
    /* check inputs */
    if(buffer == NULL) {
        return LCD_FAIL;
    }

    /* write command to the display driver */
    funDigitalWrite(
        PIN_DCX,
        0 /* command is negative state */
    );
    lcd_spiWrite(buffer, length);

    return LCD_OK;
}

lcd_status_t lcd_writeCommandByte(unsigned char command) {
    /* write command to the display driver */
    funDigitalWrite(
        PIN_DCX,
        0
    );
    lcd_spiWrite(&command, sizeof(command));

    return LCD_OK;
}

// The DMA peripherals on the CH571/CH573 cannot access the low 2k of RAM
// ch32fun defines a dma_safe section for the CH571/CH573 guaranteed to be valid
// Note: this section is completely uninitalized at start
// We make it huge to demonstrate it will occupy no space in flash
// Observe the flash usage is less than the buffer size but the RAM usage is large
#ifdef CH571_CH573
__attribute__((section(".dma_safe"))) 
#endif
uint8_t dma_buf[4095];

void lcd_spiWrite(const unsigned char* buffer, size_t length) {
    // Wait for DMA to finish any pending transfer
    while (R16_SPI0_TOTAL_CNT) { }
    // printf("DMA active!\r");

    // FIXME: DMA init should be separated
	R32_SPI0_DMA_BEG = (uint32_t) &dma_buf;
	R32_SPI0_DMA_END = length + (uint32_t) &dma_buf;

    assert(length < sizeof(dma_buf));

    memcpy(dma_buf, buffer, length);

    // Start SPI TX by setting number of bytes
    // Data is pulled via DMA
    R16_SPI0_TOTAL_CNT = length;

}

lcd_status_t lcd_hardwareReset() {
    /* Reset Timing (pdf v1.4 p93) */

    /* activate reset */
    funDigitalWrite(
        PIN_RST,
        0
    );
    Delay_Ms(9); /* 1 millisecond; have to be longer than 9us (pdf v1.4 p93) */

    /* cancel reset */
    funDigitalWrite(
        PIN_RST,
        1
    );
    Delay_Ms(120); /* 120 milliseconds */

    return LCD_OK;
}

lcd_status_t lcd_softwareReset() {
    if(lcd_writeCommandByte(LCD_CMD_SWRESET) < LCD_OK) {
        return LCD_FAIL;
    }

    /* It is required to wait 120 milliseconds after issuing the command. */
    Delay_Ms(120); /* (pdf v1.4 p108) */

    return LCD_OK;
}

lcd_status_t lcd_initialize() {
    /* If the 'pin_reset' is connected (>= 0) then disable hardware reset. */
    funDigitalWrite(PIN_RST, 1);

    return LCD_OK;
}

lcd_status_t lcd_setSleepMode(unsigned char sleep) {
    /* This command turns ON or OFF sleep mode. */
    if(lcd_writeCommandByte(sleep ? LCD_CMD_SLPIN : LCD_CMD_SLPOUT) < LCD_OK) {
        return LCD_FAIL;
    }

    /* It is required to wait 120 milliseconds after issuing the command. */
    Delay_Ms(120); /* (pdf v1.4 p119-120) */

    return LCD_OK;
}

lcd_status_t lcd_setIdleMode(unsigned char idle) {
    /* This command turns ON or OFF idle mode. */
    if(lcd_writeCommandByte(idle ? LCD_CMD_IDMON : LCD_CMD_IDMOFF) < LCD_OK) {
        return LCD_FAIL;
    }

    return LCD_OK;
}

lcd_status_t lcd_setDisplayMode(unsigned char display) {
    lcd_status_t status;

    /* This command turns ON or OFF the display. */
    status = lcd_writeCommandByte(display ? LCD_CMD_DISPON : LCD_CMD_DISPOFF);
    if(status < LCD_OK) {
        return LCD_FAIL;
    }

    return LCD_OK;
}

lcd_status_t lcd_setDisplayInversion(unsigned char inversion) {
    lcd_status_t status;

    /* This command turns ON or OFF display inversion. */
    status = lcd_writeCommandByte(inversion ? LCD_CMD_INVON : LCD_CMD_INVOFF);
    if(status < LCD_OK) {
        return LCD_FAIL;
    }

    return LCD_OK;
}

lcd_status_t lcd_setGammaPredefined(unsigned char gamma) {
    /* check the input value; cannot be combined */
    switch(gamma) {
        /* correct arguments */
        case LCD_GAMMA_PREDEFINED_1: break;
        case LCD_GAMMA_PREDEFINED_2: break;
        case LCD_GAMMA_PREDEFINED_3: break;
        case LCD_GAMMA_PREDEFINED_4: break;

        /* incorrect argument */
        default: return LCD_FAIL;
    }

    /* Gamma Set */
    if(lcd_writeCommandByte(LCD_CMD_GAMSET) < LCD_OK) {
        return LCD_FAIL;
    }

    /* write argument */
    if(lcd_writeData(&gamma, sizeof(gamma)) < LCD_OK) {
        return LCD_FAIL;
    }

    return LCD_OK;
}

lcd_status_t lcd_setTearingEffectLine(unsigned char tearing) {
    /* check the input argument */
    if((tearing == LCD_TEARING_MODE_V) || (tearing == LCD_TEARING_MODE_VH)) {
        /* turn on tearing effect line */
        if(lcd_writeCommandByte(LCD_CMD_TEON) < LCD_OK) {
            return LCD_FAIL;
        }
        if(lcd_writeData(&tearing, sizeof(tearing)) < LCD_OK) {
            return LCD_FAIL;
        }
    } else {
        /* turn off tearing effect line */
        if(lcd_writeCommandByte(LCD_CMD_TEOFF) < LCD_OK) {
            return LCD_FAIL;
        }

        /* turning off does not require sending data about arguments */
    }

    return LCD_OK;
}

lcd_status_t lcd_setMemoryAccessControl(unsigned char flags) {
    unsigned char flags_copy = flags;

    /* Memory Access Control */
    if(lcd_writeCommandByte(LCD_CMD_MADCTL) < LCD_OK) {
        return LCD_FAIL;
    }

    /* write flags */
    if(lcd_writeData(&flags_copy, sizeof(flags_copy)) < LCD_OK) {
        return LCD_FAIL;
    }

    return LCD_OK;
}

lcd_status_t lcd_setInterfacePixelFormat(unsigned char format) {
    unsigned char format_copy = format;

    /* check the input value; cannot be combined */
    switch(format) {
        /* correct arguments */
        case LCD_PIXEL_FORMAT_444: break;
        case LCD_PIXEL_FORMAT_565: break;
        case LCD_PIXEL_FORMAT_666: break;

        /* incorrect argument */
        default: return LCD_FAIL;
    }

    /* Interface Pixel Format Set */
    if(lcd_writeCommandByte(LCD_CMD_COLMOD) < LCD_OK) {
        return LCD_FAIL;
    }

    /* write argument */
    if(lcd_writeData(&format_copy, sizeof(format_copy)) < LCD_OK) {
        return LCD_FAIL;
    }

    /* save interface pixel format for drawing functions */
    pixel_format = format;

    return LCD_OK;
}

lcd_status_t lcd_setWindowPosition(
    unsigned short int column_start,
    unsigned short int row_start,
    unsigned short int column_end,
    unsigned short int row_end
) {
    unsigned char buffer[4]; /* four bytes */

    /* column ranges: (pdf v1.4 p105) (pdf v1.4 p128)
     * 'column_start' always must be less than or equal to 'column_end'.
     * When 'column_start' or 'column_end' are greater than maximum column
     * address, data of out of range will be ignored.
     *
     * 0 <= column_start <= column_end <= COLUMN_MAX
     */
    if(column_start > column_end) {
        return LCD_FAIL;
    }

    /* row ranges: (pdf v1.4 p105) (pdf v1.4 p130)
     * 'row_start' always must be less than or equal to 'row_end'.
     * When 'row_start' or 'row_end' are greater than maximum row address,
     * data of out of range will be ignored.
     *
     * 0 <= row_start <= row_end <= ROW_MAX
     */
    if(row_start > row_end) {
        return LCD_FAIL;
    }

    /* write column address; requires 4 bytes of the buffer */
    buffer[0] = (column_start >> 8) & 0x00FF; /* MSB */ /* =0 for ST7735S */
    buffer[1] =  column_start       & 0x00FF; /* LSB */
    buffer[2] = (column_end   >> 8) & 0x00FF; /* MSB */ /* =0 for ST7735S */
    buffer[3] =  column_end         & 0x00FF; /* LSB */
    if(lcd_writeCommandByte(LCD_CMD_CASET) < LCD_OK) {
        return LCD_FAIL;
    }
    if(lcd_writeData(buffer, 4) < LCD_OK) {
        return LCD_FAIL;
    }

    /* write row address; requires 4 bytes of the buffer */
    buffer[0] = (row_start >> 8) & 0x00FF; /* MSB */ /* =0 for ST7735S */
    buffer[1] =  row_start       & 0x00FF; /* LSB */
    buffer[2] = (row_end   >> 8) & 0x00FF; /* MSB */ /* =0 for ST7735S */
    buffer[3] =  row_end         & 0x00FF; /* LSB */
    if(lcd_writeCommandByte(LCD_CMD_RASET) < LCD_OK) {
        return LCD_FAIL;
    }
    if(lcd_writeData(buffer, 4) < LCD_OK) {
        return LCD_FAIL;
    }

    return LCD_OK;
}

lcd_status_t lcd_activateMemoryWrite() {
    /* This command activate memory write. */
    if(lcd_writeCommandByte(LCD_CMD_RAMWR) < LCD_OK) {
        return LCD_FAIL;
    }

    return LCD_OK;
}

lcd_status_t lcd_drawPixel(
    unsigned short int x,
    unsigned short int y,
    unsigned char      red,
    unsigned char      green,
    unsigned char      blue
) {
    unsigned char buffer[3]; /* three bytes */

    if(lcd_setWindowPosition(x, y, x, y) < LCD_OK) {
        return LCD_FAIL;
    }

    if(lcd_activateMemoryWrite() < LCD_OK) {
        return LCD_FAIL;
    }

    /* prepare buffer and write data */
    switch(pixel_format) {
        /* case LCD_PIXEL_FORMAT_444 is not supported for this function */

        case LCD_PIXEL_FORMAT_565:
            buffer[0] = (red & 0xF8)  |  ((green >> 5) & 0x07);
            buffer[1] = ((green << 3) & 0xE0)  |  ((blue >> 3) & 0x1F);

            if(lcd_writeData(buffer, 2) < LCD_OK) {
                return LCD_FAIL;
            }
            break;

        case LCD_PIXEL_FORMAT_666:
            buffer[0] = red;
            buffer[1] = green;
            buffer[2] = blue;

            if(lcd_writeData(buffer, 3) < LCD_OK) {
                return LCD_FAIL;
            }
            break;

        /* unknown interface pixel format */
        default:
            return LCD_FAIL;
    }

    return LCD_OK;
}

lcd_status_t lcd_drawHorizontalLine(
    unsigned short int x0,
    unsigned short int y0,
    unsigned short int x1,
    unsigned char      red,
    unsigned char      green,
    unsigned char      blue
) {
    unsigned short int length;
    unsigned char buffer[3];      /* three bytes */
    unsigned char buffer_temp[3]; /* three bytes */
    unsigned char buffer_required_size = 0;

    /* prepare buffer */
    switch(pixel_format) {
        /* case LCD_PIXEL_FORMAT_444 is not supported for this function */

        case LCD_PIXEL_FORMAT_565:
            buffer[0] = (red & 0xF8)  |  ((green >> 5) & 0x07);
            buffer[1] = ((green << 3) & 0xE0)  |  ((blue >> 3) & 0x1F);

            buffer_required_size = 2; /* two bytes required */
            break;

        case LCD_PIXEL_FORMAT_666:
            buffer[0] = red;
            buffer[1] = green;
            buffer[2] = blue;

            buffer_required_size = 3; /* three bytes required */
            break;

        /* unknown interface pixel format */
        default:
            return LCD_FAIL;
    }

    /* if(x0 > x1) then lcd_setWindowPosition will return LCD_FAIL */
    if(lcd_setWindowPosition(x0, y0, x1, y0) < LCD_OK) {
        return LCD_FAIL;
    }

    if(lcd_activateMemoryWrite() < LCD_OK) {
        return LCD_FAIL;
    }

    /* write data */
    for(length = x1 - x0 + 1; length > 0; length--) {
        /* copy buffer to buffer_temp */
        memcpy(buffer_temp, buffer, buffer_required_size);

        /* send a copy of the buffer; copy is overwritten with incoming data */
        if(lcd_writeData(buffer_temp, buffer_required_size) < LCD_OK) {
            return LCD_FAIL;
        }
    }

    return LCD_OK;
}

lcd_status_t lcd_drawVerticalLine(
    unsigned short int x0,
    unsigned short int y0,
    unsigned short int y1,
    unsigned char      red,
    unsigned char      green,
    unsigned char      blue
) {
    unsigned short int length;
    unsigned char buffer[3];      /* three bytes */
    unsigned char buffer_temp[3]; /* three bytes */
    unsigned char buffer_required_size = 0;

    /* prepare buffer */
    switch(pixel_format) {
        /* case LCD_PIXEL_FORMAT_444 is not supported for this function */

        case LCD_PIXEL_FORMAT_565:
            buffer[0] = (red & 0xF8)  |  ((green >> 5) & 0x07);
            buffer[1] = ((green << 3) & 0xE0)  |  ((blue >> 3) & 0x1F);

            buffer_required_size = 2; /* two bytes required */
            break;

        case LCD_PIXEL_FORMAT_666:
            buffer[0] = red;
            buffer[1] = green;
            buffer[2] = blue;

            buffer_required_size = 3; /* three bytes required */
            break;

        /* unknown interface pixel format */
        default:
            return LCD_FAIL;
    }

    /* if(y0 > y1) then lcd_setWindowPosition will return LCD_FAIL */
    if(lcd_setWindowPosition(x0, y0, x0, y1) < LCD_OK) {
        return LCD_FAIL;
    }

    if(lcd_activateMemoryWrite() < LCD_OK) {
        return LCD_FAIL;
    }


    /* write data */
    for(length = y1 - y0 + 1; length > 0; length--) {
        /* copy buffer to buffer_temp */
        memcpy(buffer_temp, buffer, buffer_required_size);

        /* send a copy of the buffer; copy is overwritten with incoming data */
        if(lcd_writeData(buffer_temp, buffer_required_size) < LCD_OK) {
            return LCD_FAIL;
        }
    }

    return LCD_OK;
}

lcd_status_t lcd_drawRectangle(
    unsigned short int x0,
    unsigned short int y0,
    unsigned short int x1,
    unsigned short int y1,
    unsigned char      red,
    unsigned char      green,
    unsigned char      blue
) {
    /* see: documentation/notes/lcd_drawRectangle/lcd_drawRectangle.png */

    if(
        ((x1 - x0 + 1) >= 3) /* width  >= 3 */
        &&
        ((y1 - y0 + 1) >= 3) /* height >= 3 */
    ) {
        /* Horizontal 1 */
        if(lcd_drawHorizontalLine(x0, y0, x1, red, green, blue) < LCD_OK) {
            return LCD_FAIL;
        }

        /* Horizontal 2 */
        if(lcd_drawHorizontalLine(x0, y1, x1, red, green, blue) < LCD_OK) {
            return LCD_FAIL;
        }

        /* Vertical 1 */
        if(
            lcd_drawVerticalLine(x0, y0 + 1, y1 - 1, red, green, blue) < LCD_OK
        ) {
            return LCD_FAIL;
        }

        /* Vertical 2 */
        if(
            lcd_drawVerticalLine(x1, y0 + 1, y1 - 1, red, green, blue) < LCD_OK
        ) {
            return LCD_FAIL;
        }
    }

    /* draw other shapes */
    if(lcd_drawFilledRectangle(x0, y0, x1, y1, red, green, blue) < LCD_OK) {
        return LCD_FAIL;
    }

    return LCD_OK;
}

lcd_status_t lcd_drawFilledRectangle(
    unsigned short int x0,
    unsigned short int y0,
    unsigned short int x1,
    unsigned short int y1,
    unsigned char      red,
    unsigned char      green,
    unsigned char      blue
) {
    unsigned short int ix, iy; /* variables for iteration */
    unsigned short int width;
    unsigned short int height;
    unsigned char buffer[3];      /* three bytes */
    unsigned char buffer_temp[3]; /* three bytes */
    unsigned char buffer_required_size = 0;

    /* prepare buffer */
    switch(pixel_format) {
        /* case LCD_PIXEL_FORMAT_444 is not supported for this function */

        case LCD_PIXEL_FORMAT_565:
            buffer[0] = (red & 0xF8)  |  ((green >> 5) & 0x07);
            buffer[1] = ((green << 3) & 0xE0)  |  ((blue >> 3) & 0x1F);

            buffer_required_size = 2; /* two bytes required */
            break;

        case LCD_PIXEL_FORMAT_666:
            buffer[0] = red;
            buffer[1] = green;
            buffer[2] = blue;

            buffer_required_size = 3; /* three bytes required */
            break;

        /* unknown interface pixel format */
        default:
            return LCD_FAIL;
    }

    if(lcd_setWindowPosition(x0, y0, x1, y1) < LCD_OK) {
        return LCD_FAIL;
    }

    if(lcd_activateMemoryWrite() < LCD_OK) {
        return LCD_FAIL;
    }

    /* if(x0 > x1) or if(y0 > y1) then
     * lcd_setWindowPosition will return LCD_FAIL
     */
    width  = x1 - x0 + 1;
    height = y1 - y0 + 1;

    /* write data */
    for(iy = 0; iy < height; iy++) for(ix = 0; ix < width; ix++) {
        /* copy buffer to buffer_temp */
        memcpy(buffer_temp, buffer, buffer_required_size);

        /* send a copy of the buffer; copy is overwritten with incoming data */
        if(lcd_writeData(buffer_temp, buffer_required_size) < LCD_OK) {
            return LCD_FAIL;
        }
    }

    return LCD_OK;
}

lcd_status_t lcd_clearScreen(
    unsigned char red,
    unsigned char green,
    unsigned char blue
) {
    /* clear screen */
    if(
        lcd_drawFilledRectangle(
            0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1,
            red, green, blue
        ) < LCD_OK
    ) {
        return LCD_FAIL;
    }

    return LCD_OK;
}

lcd_status_t lcd_framebuffer_send(
    const unsigned char * buffer,
    const    size_t length_buffer,
    const    size_t length_chunk
) {
    unsigned int i;
    unsigned int chunk_amount;
    unsigned int remainder;

    /* check inputs */
    if(buffer == NULL) {
        return LCD_FAIL;
    }

    chunk_amount = length_buffer / length_chunk; /* integer division */
    remainder    = length_buffer % length_chunk;

    /* send chunks */
    for(i = 0; i < chunk_amount; i++) {
        if(
            lcd_writeData(
                buffer + i * length_chunk,
                length_chunk
            ) < LCD_OK
        ) {
            return LCD_FAIL;
        }
    }

    /* send the remainder, if any */
    if(remainder > 0) {
        if(
            lcd_writeData(
                buffer + chunk_amount * length_chunk,
                remainder
            ) < LCD_OK
        ) {
            return LCD_FAIL;
        }
    }

    return LCD_OK;
}
