#include "ch32fun.h"
#include <stdio.h>
#include "ch5xxhw.h"
#include "fsusb.h"

#ifdef CH570_CH572
#define PIN_LED        PA9
#define BUTTON_PRESSED 0
#else
#define PIN_LED        PA8
#define PIN_BUTTON     PB22
#define BUTTON_PRESSED !funDigitalRead( PIN_BUTTON )
#endif

#define FLASH_SIZE 0x7ffff

uint8_t run = 0; // print stuff or not

void blink(int n) {
	for(int i = n-1; i >= 0; i--) {
		funDigitalWrite( PIN_LED, FUN_LOW ); // Turn on LED
		Delay_Ms(33);
		funDigitalWrite( PIN_LED, FUN_HIGH ); // Turn off LED
		if(i) Delay_Ms(33);
	}
}

// this callback is mandatory when FUNCONF_USE_USBPRINTF is defined,
// can be empty though
void handle_usbfs_input(int numbytes, uint8_t *data) {
	if(numbytes == 1) {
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
            puts("toast\r\n");
			break;
		case 'd':
            // run_demo();
			break;
		case 'c':
			run = 1;
			break;
		case 'p':
			run = 0;
			break;
		}
	}
	else {
		// _write(0, (const char*)data, numbytes);
	}
}

__attribute__ ((naked, noreturn))
int main()
{
	SystemInit();

	// funPinMode( PIN_LED,    GPIO_CFGLR_OUT_10Mhz_PP ); // Set PIN_LED to output
	funPinMode( PIN_BUTTON, GPIO_CFGLR_IN_PUPD ); // Set PIN_BUTTON to input

	USBFSSetup();
	// blink(1);

	u32 addr = FLASH_SIZE;
	while(1) {
		poll_input(); // check if there is input from the tty

		if( BUTTON_PRESSED ) {
            addr = 0;
		}

		if(addr < FLASH_SIZE) {
            if (addr == 0) {
                puts("------------ DUMP started! -----------\r\n");
                blink(8);
            }
            printf("%08x%08x%08x%08x%08x%08x%08x%08x", *(u32*)addr, ((u32*)addr)[1], ((u32*)addr)[2], ((u32*)addr)[3], ((u32*)addr)[4], ((u32*)addr)[5], ((u32*)addr)[6], ((u32*)addr)[7]);
            addr+=4*8;
            blink(1);
            // ch5xx_flash_cmd_read(addr, buf, sizeof(buf));
			// printf("%d: %x%x%x%x\r", addr, *(u32*)buf, *(u32*)buf[4], *(u32*)buf[8], *(u32*)buf[12]);
            // addr += sizeof(buf);

            if (addr >= FLASH_SIZE) {
                puts("------------ DUMP done! -----------\r\n");
                blink(8);
                addr = 0;
            }
		}

		// Delay_Ms(100);
	}
}
