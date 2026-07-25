#include "lcd/st7735s.h"
#include "spi/spi.h"
#include <limits.h>

#include "ch32fun.h"
#include <stdbool.h>
#include <stdio.h>
#include "ch5xxhw.h"
#include "clk/clk_ch5xx.h"
#include "clk/clock.h"
#include "fsusb.h"

#include "funconfig.h"


#define PIN_LED        PA8 //PA10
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
		Delay_Ms(20);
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

__attribute__ ((naked, noreturn))
int main()
{
	SystemInit();

    funPinMode( PIN_BUTTON, GPIO_ModeIN_PU ); // Set PIN_BUTTON to input
	funPinMode( PIN_LED,    GPIO_ModeOut_PP_5mA ); // Set PIN_LED to output
	funPinMode( PIN_RST,    GPIO_ModeOut_PP_5mA );
	funPinMode( PIN_RS,    GPIO_ModeOut_PP_5mA );
	funPinMode( PIN_MOSI, GPIO_ModeOut_PP_5mA );
	funPinMode( PIN_SCK, GPIO_ModeOut_PP_5mA );
	funPinMode( PIN_CS,  GPIO_ModeOut_PP_5mA );

    USBFSSetup();
    spi_init_def();
    blink(1);
    Delay_Ms(10);
    funDigitalWrite( PIN_CS, 0 );
    funDigitalWrite( PIN_RS, 0 );
    funDigitalWrite(PIN_RST, 1);

    while(1) {
        if (BUTTON_PRESSED) break;
    }

    printf("lcd init\n");
    funDigitalWrite(PIN_LED, 0);
    init_lcd();
    puts("1");
    Delay_Ms(10);
    setWindow(0x10, 0x10, 0x50, 0x50);
    puts("2");
    spi_fifo_enqueue(RAMWR);
    puts("3");
	funDigitalWrite(PIN_RS, 1);


    // Delay_Ms(2000);
    puts("4");

    spi_enque_transfer((void*)LCD_565_GREEN, 2, 4095);
    spi_flush();

    /* int dlen = 4095;
    while (R16_SPI0_TOTAL_CNT); // wait for SPI to finish
    R16_SPI0_TOTAL_CNT = dlen;
    funDigitalWrite(PIN_RS, 1);
    R8_SPI0_CTRL_MOD &= ~RB_SPI_FIFO_DIR; // set FIFO out
    for (int i = 0; i < dlen / 2; i++) {
        if (R8_SPI0_FIFO_COUNT == 8) {
            while (R8_SPI0_FIFO_COUNT); // wait for SPI to finish
        }
        R8_SPI0_FIFO = LCD_565_GREEN >> 8;
        R8_SPI0_FIFO = LCD_565_GREEN & 0xff;
    }
    printf("filled\r\n"); */

    /* printf("apply clk!\n\r");
    apply_clks(); */
    printf("CLK_SYS_CFG: 0x%04x\n\r", R16_CLK_SYS_CFG);

	while(1) {
		poll_input(); // check if there is input from the tty

        if (BUTTON_PRESSED) {
            spi_flush();
        }
		// Delay_Ms(100);
	}
}
