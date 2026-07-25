#ifndef CH57x_CLK_H
#define CH57x_CLK_H

#include "clock.h"

/* HACK: Using a reserved bit for nongatable HCLK */
#define CLK_HCLK (1 << 1)
#define CLK_UART0 RB_SLP_CLK_UART0
#define CLK_UART1 RB_SLP_CLK_UART1
#define CLK_UART2 RB_SLP_CLK_UART2
#define CLK_UART3 RB_SLP_CLK_UART3
#define CLK_PWMX  RB_SLP_CLK_PWMX
#define CLK_SPI0  RB_SLP_CLK_SPI0
#define CLK_ADC   (1 << 3)

#define CLK_PLL_HZ (480 * MHZ)

#endif
