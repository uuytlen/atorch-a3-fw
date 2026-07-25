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

/* about size_t: https://stackoverflow.com/a/131833 */

/* from stdlib.h: size_t, malloc, free */
#include "ch32fun.h"
#include <stdlib.h>

#ifndef ST7735S_H
#define ST7735S_H

#define LCD_WIDTH 128
#define LCD_HEIGHT 128

/* flags for lcd_setMemoryAccessControl(); see (pdf v1.4 p142)
 *
 * For a description of how to use these flags,
 * see the documentation for the lcd_setMemoryAccessControl() function.
 */
#define LCD_MADCTL_MY  (1<<7) /* Row Address Order */
#define LCD_MADCTL_MX  (1<<6) /* Column Address Order */
#define LCD_MADCTL_MV  (1<<5) /* Row / Column Exchange */
#define LCD_MADCTL_ML  (1<<4) /* Vertical Refresh Order */
#define LCD_MADCTL_BGR (1<<3) /* RGB or BGR Order */
#define LCD_MADCTL_MH  (1<<2) /* Horizontal Refresh Order */
#define LCD_MADCTL_DEFAULT 0  /* Default state */

/* arguments for lcd_setTearingEffectLine(); see (pdf v1.4 p140) */
#define LCD_TEARING_MODE_V    0 /* turn on tearing with V-Blanking */
#define LCD_TEARING_MODE_VH   1 /* turn on tearing with V-Blanking H-Blanking */
#define LCD_TEARING_OFF     255 /* turn off tearing effect line */

/* arguments for lcd_setGammaPredefined(); see (pdf v1.4 p125) */
#define LCD_GAMMA_PREDEFINED_1 (1<<0) /* Gamma Curve 1 */
#define LCD_GAMMA_PREDEFINED_2 (1<<1) /* Gamma Curve 2 */
#define LCD_GAMMA_PREDEFINED_3 (1<<2) /* Gamma Curve 3 */
#define LCD_GAMMA_PREDEFINED_4 (1<<3) /* Gamma Curve 4 */

/* arguments for lcd_setInterfacePixelFormat(); see (pdf v1.4 p150) */
#define LCD_PIXEL_FORMAT_444 3 /* 12-bit/pixel */
#define LCD_PIXEL_FORMAT_565 5 /* 16-bit/pixel */
#define LCD_PIXEL_FORMAT_666 6 /* 18-bit/pixel */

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
} ST7735S_Command;

/* ########################################################################## */

/*
 * Description:
 *   Write 'length' bytes from 'buffer' to SPI.
 *   The 'length' must be equal to or less than the actual 'buffer' capacity.
 *   WARNING: THE DATA IN THE BUFFER CAN BE OVERWRITTEN!
 *   WARNING: THE LENGTH CANNOT EXCEED THE BUFFER CAPACITY!
 *
 * Parameters:
 * - buffer: pointer to memory block with data
 * - length: 'length' bytes to write
 *
 * Returns:
 *   Nothing
 */
void lcd_spiWrite(const unsigned char* buffer, size_t length);

/* Description:
 *   Write data to the display driver.
 *
 *   Write 'length' bytes from 'buffer' to SPI.
 *   The 'length' must be equal to or less than the actual 'buffer' capacity.
 *   WARNING: THE DATA IN THE BUFFER CAN BE OVERWRITTEN!
 *   WARNING: THE LENGTH CANNOT EXCEED THE BUFFER CAPACITY!
 *
 * Parameters:
 * - buffer: pointer to memory block with data
 * - length: 'length' bytes to write
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_writeData(const unsigned char* buffer, size_t length);

/* Description:
 *   Write command to the display driver.
 *
 *   Write 'length' bytes from 'buffer' to SPI.
 *   The 'length' must be equal to or less than the actual 'buffer' capacity.
 *   WARNING: THE DATA IN THE BUFFER CAN BE OVERWRITTEN!
 *   WARNING: THE LENGTH CANNOT EXCEED THE BUFFER CAPACITY!
 *
 * Parameters:
 * - buffer: pointer to memory block with command
 * - length: 'length' bytes to write
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_writeCommand(const unsigned char* buffer, size_t length);

/* Description:
 *   Write command to the display driver.
 *
 * Parameters:
 * - command: driver command
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_writeCommandByte(unsigned char command);

/* Description:
 *   Apply a hardware reset. 121 milliseconds for ST7735S.
 *
 * Parameters:
 *   Nothing
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_hardwareReset();

/* Description:
 *   Apply a software reset. 120 milliseconds for ST7735S.
 *
 * Parameters:
 *   Nothing
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_softwareReset();

/* Description:
 *   Display initialization. It have to be done for each display separately.
 *   Currently disables hardware reset before using the display.
 *
 * Parameters:
 *   Nothing
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_initialize();

/* Description:
 *   Sleep mode management.
 *   After 'Power On' or 'Hardware reset' or 'Software reset'
 *   display driver is in 'Sleep In' mode. (pdf v1.4 p89-91)
 *   Sleep mode reduces power consumption. (pdf v1.4 p30) (pdf v1.4 p87)
 *   120 milliseconds for ST7735S.
 *
 * Parameters:
 * - sleep: Anything that evaluates to true or false. Prepared definitions:
 *   LCD_SLEEP_IN  - (true)  turn on sleep mode
 *   LCD_SLEEP_OUT - (false) turn off sleep mode
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_setSleepMode(unsigned char sleep);

/* Description:
 *   Idle mode management.
 *   After 'Power On' or 'Hardware reset' or 'Software reset'
 *   idle mode is off. (pdf v1.4 p89-91)
 *   Idle mode reduces power consumption. (pdf v1.4 p30) (pdf v1.4 p87)
 *
 *   Idle Mode Off (pdf v1.4 p147):
 *   1. LCD can display 4096, 65k or 262k colors.
 *   2. Normal frame frequency is applied.
 *
 *   Idle Mode On (pdf v1.4 p148):
 *   1. Color expression is reduced. The primary and the secondary colors using
 *      MSB of each R, G and B in the Frame Memory, 8 color depth data
 *      are displayed.
 *   2. 8-Color mode frame frequency is applied.
 *
 * Parameters:
 * - idle: Anything that evaluates to true or false. Prepared definitions:
 *   LCD_IDLE_ON  - (true)  turn on idle mode
 *   LCD_IDLE_OFF - (false) turn off idle mode
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_setIdleMode(unsigned char idle);

/* Description:
 *   Display mode management.
 *   After 'Power On' or 'Hardware reset' or 'Software reset'
 *   display is off. (pdf v1.4 p89-91)
 *
 * Parameters:
 * - display: Anything that evaluates to true or false. Prepared definitions:
 *   LCD_DISPLAY_ON  - (true)  turn on the display
 *   LCD_DISPLAY_OFF - (false) turn off the display
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_setDisplayMode(unsigned char display);

/* Description:
 *   Display inversion management.
 *
 * Parameters:
 * - inversion: Anything that evaluates to true or false. Prepared definitions:
 *   LCD_INVERSION_ON  - (true) turn on inversion
 *   LCD_INVERSION_OFF - (false) turn off inversion
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_setDisplayInversion(unsigned char inversion);

/* Description:
 *   Set predefined gamma correction. The gamma correction profile depends
 *   on the setting of the physical GS line.
 *   Arguments cannot be combined together.
 *
 * Parameters:
 * - gamma: Predefined gamma curve. Prepared definitions:
 *   LCD_GAMMA_PREDEFINED_1 - GS_1: 2.2; or GS_0: 1.0;
 *   LCD_GAMMA_PREDEFINED_2 - GS_1: 1.8; or GS_0: 2.5;
 *   LCD_GAMMA_PREDEFINED_3 - GS_1: 2.5; or GS_0: 2.2;
 *   LCD_GAMMA_PREDEFINED_4 - GS_1: 1.0; or GS_0: 1.8;
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_setGammaPredefined(unsigned char gamma);

/* Description:
 *   Management of the tearing effect line. It is a physical line to connect to
 *   the MCU to help synchronize the image. (pdf v1.4 p140)
 *   Arguments cannot be combined together.
 *
 * Parameters:
 * - tearing: line signal control. Prepared definitions:
 *   LCD_TEARING_MODE_V  - turn on tearing with V-Blanking
 *   LCD_TEARING_MODE_VH - turn on tearing with V-Blanking and H-Blanking
 *   LCD_TEARING_OFF     - turn off tearing effect line
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_setTearingEffectLine(unsigned char tearing);

/* Description:
 *   This function sets the MADCTL register in the display driver. It controls
 *   the direction in which the image is displayed, the way the display
 *   is refreshed and the order of RGB bytes. (pdf v1.4 p142)
 *
 *   The default state of this register for the ST7735S driver is
 *   all flags disabled. This means that when you use the flags below, you are
 *   just turning them on. Based on the Reset Table, see: (pdf v1.4 p89-91)
 *
 *   For a description of the MY, MX, and MV flags that control the display
 *   direction of the image, see (pdf v1.4 p77-78) and (pdf v1.4 p68-70) and
 *   (pdf v1.4 p74-76).
 *   Changing MV flag requires the correction of the values of variables
 *   holding the width and height of the display and their offsets. This is done
 *   automatically by the library.
 *
 *   By default, the RGB sequence is used. By setting the LCD_MADCTL_BGR flag,
 *   you select the BGR order. This flag does not change the way data
 *   are transferred. It is for the physical connection of the driver
 *   with the display which may differ depending on the display module.
 *
 *   You can combine flags together using the addition operator '+'
 *   or bitwise inclusive OR '|'.
 *
 *   WARNING: HAVE TO BE REFRESHED IN INITIALIZATION TO PREVENT BUGS!
 *
 * Parameters:
 * - flags: The flags to be set. Prepared definitions:
 *   LCD_MADCTL_MY  (1<<7) Row Address Order
 *   LCD_MADCTL_MX  (1<<6) Column Address Order
 *   LCD_MADCTL_MV  (1<<5) Row / Column Exchange
 *   LCD_MADCTL_ML  (1<<4) Vertical Refresh Order
 *   LCD_MADCTL_BGR (1<<3) RGB or BGR ORDER
 *   LCD_MADCTL_MH  (1<<2) Horizontal Refresh Order
 *   LCD_MADCTL_DEFAULT 0  Default state
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_setMemoryAccessControl(unsigned char flags);

/* Description:
 *   Set the way pixel data are sent to the display driver.
 *   Arguments cannot be combined together.
 *
 *   WARNING: HAVE TO BE REFRESHED IN INITIALIZATION TO PREVENT BUGS!
 *
 * Parameters:
 * - format: Interface Pixel Format. Prepared definitions:
 *   LCD_PIXEL_FORMAT_444 - 12-bit/pixel
 *   LCD_PIXEL_FORMAT_565 - 16-bit/pixel
 *   LCD_PIXEL_FORMAT_666 - 18-bit/pixel
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_setInterfacePixelFormat(unsigned char format);

/* Description:
 *   Set the window where you will draw. After setting the window, you can
 *   enable memory write and start sending data to the display driver.
 *
 *   column ranges: (pdf v1.4 p105) (pdf v1.4 p128)
 *   'column_start' always must be less than or equal to 'column_end'.
 *   When 'column_start' or 'column_end' are greater than maximum column
 *   address, data of out of range will be ignored.
 *   0 <= column_start <= column_end <= COLUMN_MAX
 *   width_offset :: column :: X
 *
 *   row ranges: (pdf v1.4 p105) (pdf v1.4 p130)
 *   'row_start' always must be less than or equal to 'row_end'.
 *   When 'row_start' or 'row_end' are greater than maximum row address,
 *   data of out of range will be ignored.
 *   0 <= row_start <= row_end <= ROW_MAX
 *   height_offset :: row :: Y
 *
 * Parameters:
 * - column_start: x0 column line where to start
 * - row_start: y0 row line where to start
 * - column_end: x1 column line where to end; included
 * - row_end: y1 row line where to end; included
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_setWindowPosition(
    unsigned short int column_start,
    unsigned short int row_start,
    unsigned short int column_end,
    unsigned short int row_end
);

/* Description:
 *   Activate memory write. After that, you can start sending data
 *   to the display driver. Before Memory Write activation, you have to set
 *   the Window Position where will you draw.
 *
 * Parameters:
 *   Nothing
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_activateMemoryWrite();

/* ########################################################################## */

/* SCHEME OF USED BITS FOR DRAWING FUNCTIONS [IMPORTANT NOTES]
 *
 * case LCD_PIXEL_FORMAT_444:
 *   (pdf v1.4 p51) 'Note 2: (...) Only complete pixel data will be stored
 *   in the frame memory.'
 *   For 4-line SPI interface the smallest chunk is 1 byte consisting of 8 bits.
 *   The 444 format contains 12 bits per pixel. The smallest chunk of data
 *   in which a pixel can be placed is 2 bytes consisting of 16 bits.
 *   There is a loss of 4 bits when sending 1 pixel. Only an even number of
 *   pixels is efficient for this method and it is certain that it will not
 *   cause errors. I DON'T SUPPORT THE 444 PIXEL FORMAT FOR DRAWING FUNCTIONS.
 *
 *
 * case LCD_PIXEL_FORMAT_565:
 *   4 3 2 1 0 5 4 3    2 1 0 4 3 2 1 0    bits      [R]ed
 *   R R R R R G G G    G G G B B B B B    in        [G]reen
 *   7 6 5 4 3 2 1 0    7 6 5 4 3 2 1 0    buffer    [B]lue
 *   1st byte           2nd byte
 *
 *   MSB 7 6 5 4 3 2 1 0 LSB
 *       X X X X X - - -
 *   'X' bit is used; '-' bit is unused;
 *   scheme of used bits from input variables: Red Blue
 *
 *   MSB 7 6 5 4 3 2 1 0 LSB
 *       X X X X X X - -
 *   'X' bit is used; '-' bit is unused;
 *   scheme of used bits from input variable: Green
 *
 *
 * case LCD_PIXEL_FORMAT_666:
 *   5 4 3 2 1 0 - -    5 4 3 2 1 0 - -    5 4 3 2 1 0 - -    bits      [R]ed
 *   R R R R R R - -    G G G G G G - -    B B B B B B - -    in        [G]reen
 *   7 6 5 4 3 2 1 0    7 6 5 4 3 2 1 0    7 6 5 4 3 2 1 0    buffer    [B]lue
 *   1st byte           2nd byte           3rd byte
 *
 *   MSB 7 6 5 4 3 2 1 0 LSB
 *       X X X X X X - -
 *   'X' bit is used; '-' bit is unused;
 *   scheme of used bits from input variables: Red Green Blue
 */

/* Description:
 *   Draw pixel on the screen.
 *
 *   This function supports the following pixel formats:
 *   - LCD_PIXEL_FORMAT_565
 *   - LCD_PIXEL_FORMAT_666
 *   Check 'SCHEME OF USED BITS FOR DRAWING FUNCTIONS' (above) to know which
 *   bits are used for the color. In brief: the most significant.
 *
 *   This function is slow, but checks for errors at every step.
 *   The faster way to draw is to send part of the image in a custom buffer.
 *   The fastest way to draw is to send whole frames at once.
 *
 * Parameters:
 * - x: Starting point on the horizontal axis.
 * - y: Starting point on the vertical axis.
 * - red: The red color intensity of the pixel.
 * - green: The green color intensity of the pixel.
 * - blue: The blue color intensity of the pixel.
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_drawPixel(
    unsigned short int x,
    unsigned short int y,
    unsigned char      red,
    unsigned char      green,
    unsigned char      blue
);

/* Description:
 *   Draw horizontal line on the screen.
 *
 *   This function supports the following pixel formats:
 *   - LCD_PIXEL_FORMAT_565
 *   - LCD_PIXEL_FORMAT_666
 *   Check 'SCHEME OF USED BITS FOR DRAWING FUNCTIONS' (above) to know which
 *   bits are used for the color. In brief: the most significant.
 *
 *   This function is slow, but checks for errors at every step.
 *   The faster way to draw is to send part of the image in a custom buffer.
 *   The fastest way to draw is to send whole frames at once.
 *
 * Parameters:
 * - x0: Starting point on the horizontal axis.
 * - y0: Starting point on the vertical axis.
 * - x1: Ending point on the horizontal axis, included.
 * - red: The red color intensity of the pixel.
 * - green: The green color intensity of the pixel.
 * - blue: The blue color intensity of the pixel.
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_drawHorizontalLine(
    unsigned short int x0,
    unsigned short int y0,
    unsigned short int x1,
    unsigned char      red,
    unsigned char      green,
    unsigned char      blue
);

/* Description:
 *   Draw vertical line on the screen.
 *
 *   This function supports the following pixel formats:
 *   - LCD_PIXEL_FORMAT_565
 *   - LCD_PIXEL_FORMAT_666
 *   Check 'SCHEME OF USED BITS FOR DRAWING FUNCTIONS' (above) to know which
 *   bits are used for the color. In brief: the most significant.
 *
 *   This function is slow, but checks for errors at every step.
 *   The faster way to draw is to send part of the image in a custom buffer.
 *   The fastest way to draw is to send whole frames at once.
 *
 * Parameters:
 * - x0: Starting point on the horizontal axis.
 * - y0: Starting point on the vertical axis.
 * - y1: Ending point on the vertical axis, included.
 * - red: The red color intensity of the pixel.
 * - green: The green color intensity of the pixel.
 * - blue: The blue color intensity of the pixel.
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_drawVerticalLine(
    unsigned short int x0,
    unsigned short int y0,
    unsigned short int y1,
    unsigned char      red,
    unsigned char      green,
    unsigned char      blue
);

/* Description:
 *   Draw rectangle on the screen.
 *
 *   This function supports the following pixel formats:
 *   - LCD_PIXEL_FORMAT_565
 *   - LCD_PIXEL_FORMAT_666
 *   Check 'SCHEME OF USED BITS FOR DRAWING FUNCTIONS' (above) to know which
 *   bits are used for the color. In brief: the most significant.
 *
 *   This function is slow, but checks for errors at every step.
 *   The faster way to draw is to send part of the image in a custom buffer.
 *   The fastest way to draw is to send whole frames at once.
 *
 * Parameters:
 * - x0: Starting point on the horizontal axis.
 * - y0: Starting point on the vertical axis.
 * - x1: Ending point on the horizontal axis, included.
 * - y1: Ending point on the vertical axis, included.
 * - red: The red color intensity of the pixel.
 * - green: The green color intensity of the pixel.
 * - blue: The blue color intensity of the pixel.
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_drawRectangle(
    unsigned short int x0,
    unsigned short int y0,
    unsigned short int x1,
    unsigned short int y1,
    unsigned char      red,
    unsigned char      green,
    unsigned char      blue
);

/* Description:
 *   Draw filled rectangle on the screen.
 *
 *   This function supports the following pixel formats:
 *   - LCD_PIXEL_FORMAT_565
 *   - LCD_PIXEL_FORMAT_666
 *   Check 'SCHEME OF USED BITS FOR DRAWING FUNCTIONS' (above) to know which
 *   bits are used for the color. In brief: the most significant.
 *
 *   This function is slow, but checks for errors at every step.
 *   The faster way to draw is to send part of the image in a custom buffer.
 *   The fastest way to draw is to send whole frames at once.
 *
 * Parameters:
 * - x0: Starting point on the horizontal axis.
 * - y0: Starting point on the vertical axis.
 * - x1: Ending point on the horizontal axis, included.
 * - y1: Ending point on the vertical axis, included.
 * - red: The red color intensity of the pixel.
 * - green: The green color intensity of the pixel.
 * - blue: The blue color intensity of the pixel.
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_drawFilledRectangle(
    unsigned short int x0,
    unsigned short int y0,
    unsigned short int x1,
    unsigned short int y1,
    unsigned char      red,
    unsigned char      green,
    unsigned char      blue
);

/* Description:
 *   Clear the screen.
 *
 *   This function supports the following pixel formats:
 *   - LCD_PIXEL_FORMAT_565
 *   - LCD_PIXEL_FORMAT_666
 *   Check 'SCHEME OF USED BITS FOR DRAWING FUNCTIONS' (above) to know which
 *   bits are used for the color. In brief: the most significant.
 *
 *   This function is slow, but checks for errors at every step.
 *   The faster way to draw is to send part of the image in a custom buffer.
 *   The fastest way to draw is to send whole frames at once.
 *
 * Parameters:
 * - red: The red color intensity of the pixel.
 * - green: The green color intensity of the pixel.
 * - blue: The blue color intensity of the pixel.
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_clearScreen(
    unsigned char red,
    unsigned char green,
    unsigned char blue
);

/* Description:
 *   Send frame buffer to the display driver.
 *   Some libraries refuses to send a large buffer at one time. This function
 *   breaks up a large block of memory into chunks that library is able
 *   to transfer the fastest.
 *
 *   WARNING: THE DATA IN THE BUFFER CAN BE OVERWRITTEN!
 *   WARNING: THE LENGTH_BUFFER CANNOT EXCEED THE BUFFER CAPACITY!
 *
 * Parameters:
 * - buffer: pointer to memory block with frame data
 * - length_buffer: total number of bytes to send
 * - length_chunk: number of bytes to send as chunk
 *
 * Returns:
 *   status code indicating success or failure
 */
lcd_status_t lcd_framebuffer_send(
    const unsigned char * buffer,
    const    size_t length_buffer,
    const    size_t length_chunk
);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _LIBRARY_ST7735S_ */
