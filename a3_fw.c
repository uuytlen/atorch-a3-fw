#include "ST7735S/st7735s_compat.h"
#include "spi/spi.h"
#include <limits.h>
#define NDEBUG

#include "ch32fun.h"
#include <stdbool.h>
#include <stdio.h>
#include "ch5xxhw.h"
#include "clk/clk_ch5xx.h"
#include "clk/clock.h"
#include "fsusb.h"
// #include "lcd/st7735s.h"

#include "funconfig.h"


#define PIN_LED        PA10
#define PIN_BUTTON     PB22
#define PIN_MOSI PA14
#define PIN_SCK PA13
#define PIN_CS PA12
#define PIN_RS PA15
#define PIN_RST PB23
#define BUTTON_PRESSED !funDigitalRead( PIN_BUTTON )

#define FLASH_SIZE 0x7ffff

uint8_t run = 0; // print stuff or not
bool prompt_active = 0;
char rline[64] = {0};
u8 rlen = 0;

void blink(int n) {
	for(int i = n-1; i >= 0; i--) {
		funDigitalWrite( PIN_LED, FUN_LOW ); // Turn on LED
		Delay_Ms(20);
		funDigitalWrite( PIN_LED, FUN_HIGH ); // Turn off LED
		if(i) Delay_Ms(20);
	}
}

void handle_prompt(const u8 inchar) {
    printf("%c", inchar);
    switch(inchar) {
        case '\04':
            prompt_active = 0;
            puts("");
        return;
        case '\r':
            puts("");
            rline[rlen] = 0;
            rlen = 0;
        break;
        case '\b':
            if (rlen) {
                rlen -= 1;
                printf("\b \b"); // replace last character with space
            }
        break;
        case 0: // ignore NULL
        break;

        default:
            rline[rlen++] = inchar;
        break;
    }
    if (rlen == 0) {
        printf("$ ");
    }
}

// this callback is mandatory when FUNCONF_USE_USBPRINTF is defined,
// can be empty though
void handle_usbfs_input(int numbytes, uint8_t *data) {
    u16 plls[UCHAR_MAX];
    u8 pll_cfg;
    u16 tmp = 0;
    if(numbytes == 1) {
        if (prompt_active) {
            handle_prompt(data[0]);
        } else {
            switch(data[0]) {
                case '1':
                    blink(1);
                    break;
                case '2':
                    blink(2);
                    break;
                case '3':
                    blink(3);
                    break;
                case 'b':
                    blink(5);
                    USBFSReset();
                    jump_isprom();
                    break;
                case 't':
                    // printf("freq diff: %d\r\n", clk_req_frequency(CLK_HCLK, 240 * MHZ));
                    SYS_SAFE_ACCESS(R16_CLK_SYS_CFG = 0b01001000;); // apply new configuration
                    tmp = R16_RTC_CNT_32K;
                    while ((u16)(R16_RTC_CNT_32K - tmp) < 6400); // aprox 200ms from RTC
                    pll_cfg = R8_PLL_CONFIG;
                    SYS_SAFE_ACCESS(R8_PLL_CONFIG = 0;);
                    // SYS_SAFE_ACCESS(R8_OSC_CAL_CTRL = 1;);
                    printf("PLL_DATA: 0x%x\r\n", pll_cfg);
                    printf("RTC: 0x%x; RTC cal: %d\r\n", R16_RTC_CNT_32K, R16_OSC_CAL_CNT);
                    for (int i = 0; i < UCHAR_MAX; i++) {
                        printf("%d\r", i);
                        SYS_SAFE_ACCESS(R8_PLL_CONFIG = i;);
                        tmp = R16_RTC_CNT_32K;
                        while ((u16)(R16_RTC_CNT_32K - tmp) < 6400); // aprox 200ms from RTC
                        blink(1);
                        tmp = R16_RTC_CNT_32K;
                        Delay_Tiny(2000000);
                        // printf("PLL_DATA: 0x%x; Delta: %d; RTC cal: %d\r\n", R8_PLL_CONFIG, R16_RTC_CNT_32K - tmp, R16_OSC_CAL_CNT);
                        // SYS_SAFE_ACCESS(R8_PLL_CONFIG = pll_cfg;);
                        // Delay_Ms(100);
                        plls[i] = R16_RTC_CNT_32K - tmp;
                        // printf("i = %d; PLL_DATA: 0x%x\r\n", i, R8_PLL_CONFIG);
                    }
                    SYS_SAFE_ACCESS(R8_PLL_CONFIG = pll_cfg;);
                    tmp = R16_RTC_CNT_32K;
                    while ((u16)(R16_RTC_CNT_32K - tmp) < 6400); // aprox 200ms from RTC
                    Delay_Ms(500);

                    for (int i = 0; i < UCHAR_MAX; i++)
                        printf("PLL 0x%x RTC: %d\r\n", i, plls[i]);
                    printf("1\r\n");
                    break;
                case 's':
                    prompt_active = 1;
                    handle_prompt('\0');
                    break;
                case 'c':
                    run = 1;
                    break;
                case 'p':
                    run = 0;
                    break;
                default:
                    printf("0x%x\r\n", data[0]);
                    break;
            }
        }
    }
    else {
        printf("Morwbytea!");
    }
}

void apply_clks() {
    SYS_SAFE_ACCESS(R8_SLP_CLK_OFF0 = ~A3_USED_CLKS;
                    R8_SLP_CLK_OFF1 = ~A3_USED_CLKS >> 8;);
}


#include "ST7735S/st7735s.h"
#include "ST7735S/fonts.h"
#include "ST7735S/gfx.h"

void SPI_recieve(uint16_t len, uint8_t *data) {
    while (R16_SPI0_TOTAL_CNT); // wait for SPI to finish
    R8_SPI0_CTRL_MOD |= RB_SPI_FIFO_DIR; // set FIFO in
    R16_SPI0_TOTAL_CNT = len;
    for (int i = 0; i < len; i++) {
        while (R8_SPI0_FIFO_COUNT == 0); // wait for SPI to finish
        u8 tmp = R8_SPI0_FIFO;
        printf(" 0x%x", tmp);
        data[i] = tmp;
    }
}

void example(void)   {

    /* ST7735S_Init(); */

    setOrientation(R180);


    uint8_t f = 0;

    while (1) {

        f = 1 - f;
        if (f) {
            setColor(0,255,0);
            fillScreen();
        } else  {

            uint8_t r = 0, g = 0, b = 0;
            for (int y = 0; y < HEIGHT; y++)
                for(int x = 0; x < WIDTH; x++) {
                    setColor(r,g,b);
                    setPixel(x,y);
                    r = x % 32;
                    g = (x+y) % 64;
                    b = y % 32;
                }
        }

        for (int i = 0; i < 32; i++) {
            setColor(i,i,i);
            drawLine(0,i,WIDTH-1,i);
        }
        /* setColor(31,63,31);
        setbgColor(0,0,255);
        setFont(ter_u24b);
        drawText(4,33, "Hi World!"); */
        for (int i = 0; i < 64; i++) {
            setColor(i/2,63-i,i/2);
            drawLine(WIDTH-1-i,0,WIDTH-1-i,HEIGHT-1);
        }
        for (int i = 0; i < 64; i++) {
            setColor(i/2,i,i/2);
            drawLine(0,HEIGHT-1-i,WIDTH-1,HEIGHT-1-i);
        }

        setColor(10,20,30);
        drawCircle(80, 50, 30);

        setColor(30,10,30);
        drawCircle(40, 10, 90);

        setColor(30,0,30);
        drawLine(0,0,WIDTH-1,HEIGHT-1);

        flushBuffer();
        Delay_Ms(2000);

    }
}



__attribute__ ((naked, noreturn))
int main()
{
    u8 tmp[16];
	SystemInit();

    funPinMode( PIN_BUTTON, GPIO_CFGLR_IN_PUPD ); // Set PIN_BUTTON to input
	funPinMode( PIN_LED,    GPIO_ModeOut_PP_20mA ); // Set PIN_LED to output
	funPinMode( PIN_RST,    GPIO_ModeOut_PP_20mA );
	funPinMode( PIN_RS,    GPIO_ModeOut_PP_20mA );
	funPinMode( PIN_MOSI, GPIO_ModeOut_PP_20mA );
	funPinMode( PIN_SCK, GPIO_ModeOut_PP_20mA );
	funPinMode( PIN_CS, GPIO_CFGLR_OUT_2Mhz_PP );
	funDigitalWrite( PIN_CS, 1 );
	funDigitalWrite( PIN_RS, FUN_LOW );
    funDigitalWrite(PIN_RST, 1);

    USBFSSetup();
    SPI_Init();
    blink(1);
    Delay_Ms(10);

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

    funDigitalWrite(PIN_LED, 0);

    Delay_Ms(2000);

    int dlen = 4095;
    while (R16_SPI0_TOTAL_CNT); // wait for SPI to finish
    R16_SPI0_TOTAL_CNT = dlen;
    funDigitalWrite(PIN_RS, 1);
    R8_SPI0_CTRL_MOD &= ~(RB_SPI_FIFO_DIR | RB_SPI_DMA_ENABLE); // set FIFO out
    for (int i = 0; i < dlen / 2; i++) {
        if (R8_SPI0_FIFO_COUNT == 8) {
            while (R8_SPI0_FIFO_COUNT); // wait for SPI to finish
        }
        R8_SPI0_FIFO = ST77XX_GREEN >> 8;
        R8_SPI0_FIFO = ST77XX_GREEN & 0xff;
    }
    printf("filled\r\n");


    while(1) {
        Delay_Ms(333);
        if (BUTTON_PRESSED) break;
    }
    printf("apply clk!\n\r");
    apply_clks();
    printf("CLK_SYS_CFG: 0x%04x\n\r", R16_CLK_SYS_CFG);

    /* *tmp = 4; // RDDID
    Delay_Ms(20);
    SPI_TransmitCmd(1, tmp);
    Delay_Ms(1);
    sw_spi_recieve_2w(tmp, 3);
    printf(" RDDID\n\r");
    Delay_Ms(200); */
    

	while(1) {
		poll_input(); // check if there is input from the tty

		Delay_Ms(100);
	}
}
