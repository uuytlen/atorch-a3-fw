#include "ch32fun.h"
#include <stdbool.h>
#include <stdio.h>
#include "ch5xxhw.h"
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
		Delay_Ms(33);
		funDigitalWrite( PIN_LED, FUN_HIGH ); // Turn off LED
		if(i) Delay_Ms(33);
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
                    R8_SAFE_ACCESS_SIG = 0x57;
                    R8_SAFE_ACCESS_SIG = 0xA8;
                    printf("SLP_CLK: 0x%x, 0x%x", R8_SLP_CLK_OFF0, R8_SLP_CLK_OFF1);
                    R8_SLP_CLK_OFF1 |= RB_SLP_CLK_USB;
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

	funPinMode( PIN_LED,    GPIO_ModeOut_PP_20mA ); // Set PIN_LED to output
	funPinMode( PIN_RST,    GPIO_ModeOut_PP_20mA );
	funPinMode( PIN_RS,    GPIO_ModeOut_PP_20mA );
	funPinMode( PIN_BUTTON, GPIO_CFGLR_IN_PUPD ); // Set PIN_BUTTON to input
	funPinMode( PIN_MOSI, GPIO_ModeOut_PP_20mA );
	funPinMode( PIN_SCK, GPIO_ModeOut_PP_20mA );
	funPinMode( PIN_CS, GPIO_CFGLR_OUT_2Mhz_PP );
	funDigitalWrite( PIN_CS, FUN_LOW );

    USBFSSetup();
    blink(1);
    while(1) {
        Delay_Ms(333);
        if (BUTTON_PRESSED) break;
    }
    printf("DMA CNT: %d\r\n", R16_SPI0_TOTAL_CNT);
    printf("reset CS!\r\n");
    funDigitalWrite(PIN_CS, 1);
    Delay_Ms(100);
    funDigitalWrite(PIN_CS, 0);
    printf("apply clk!\n\r");
    apply_clks();
    printf("CLK_SYS_CFG: 0x%04x\n\r", R16_CLK_SYS_CFG);

    funDigitalWrite( PIN_LED, FUN_LOW ); // Turn on LED
    /* printf("Screen init...\r\n");
    if (!lcd_hardwareReset())
        printf(" Done!\r\n");
    else
        printf("Fail!1\r\n");

    const unsigned char cmd_buf[] = {0x29, 0};
    lcd_writeCommand(cmd_buf, 1);

    printf("Fill screen\r\n");
    lcd_clearScreen(0, 0xff, 0);

    printf("Drawing rect...\r\n");
    if (!lcd_drawFilledRectangle(20, 20, 100, 100, 21, 0xf2, 0xa3))
        printf(" Done!\r\n");
    else
        printf("Fail!1\r\n"); */

	while(1) {
		poll_input(); // check if there is input from the tty

		Delay_Ms(100);
	}
}
