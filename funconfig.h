#ifndef _FUNCONFIG_H
#define _FUNCONFIG_H

#define FUNCONF_USE_DEBUGPRINTF     0 // can only have one printf
#define FUNCONF_USE_USBPRINTF       1
#define FUNCONF_USE_HSI             0 // CH5xx does not have HSI
#define CLK_SOURCE_CH5XX            CLK_SOURCE_PLL_60MHz // default so not really needed
#define FUNCONF_SYSTEM_CORE_CLOCK   60 * 1000 * 1000     // keep in line with CLK_SOURCE_CH5XX
#define FUNCONF_DEBUG_HARDFAULT     0
#define FUNCONF_USE_CLK_SEC         0


/* Custom project HW-config */
#define A3_USED_CLKS (\
     RB_SLP_CLK_UART0 | \
    ~RB_SLP_CLK_UART1 | \
    ~RB_SLP_CLK_UART2 | \
    ~RB_SLP_CLK_UART3 | \
    ~RB_SLP_CLK_TMR0  | \
    ~RB_SLP_CLK_TMR1  | \
    ~RB_SLP_CLK_TMR2  | \
    ~RB_SLP_CLK_TMR3  | \
    (                   \
    ~RB_SLP_CLK_BLE   | \
     RB_SLP_CLK_USB   | \
    ~RB_SLP_CLK_PWMX  | \
     RB_SLP_CLK_SPI0) << 8)

#endif

