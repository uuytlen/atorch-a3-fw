#include "clk_ch5xx.h"
#include "ch5xxhw.h"
#include "../utils/debug.h"
#include <stdio.h>
#include <sys/cdefs.h>

/* this should be defined in the main hardware header */
#define R16_SLP_CLK_OFF R8_SLP_CLK_OFF0

u32 curr_hclk = (32 * MHZ) / 2; /* should be a value on power on */

void clk_configure(clk_id clk, clk_op op) {
    switch (op) {
        case enable:
            R16_SLP_CLK_OFF &= ~clk;
            break;
        case disable:
            R16_SLP_CLK_OFF |= clk;
            break;
        default:
#ifndef NDEBUG
        report("invalid clk op!");
#endif
        break;
    }
}

s32 clk_set_hclk(u32 hz) {
    u32 base    = -1;
    u8  divisor = 0;
    u8  tmp     = 0;

    // assert(hz < 480 * MHZ / 2); /* Maximum supported HCLK configuration */

    tmp = R16_CLK_SYS_CFG;
    if (hz > 16 * MHZ) {
        base = CLK_PLL_HZ;
        tmp &= ~(3 << 6);
        tmp |= (1 << 6); // mux HCLK to 480Mhz PLL
    } 
#ifdef USE_HCLK_LSI /* dont include rarely used functionality by default */
    else if (hz <= 16 * KHZ) {
        base = CLK_LSI_HZ;
        tmp |= 3 << 6; // mux HCLK to 32Khz clk
    }
#endif
    else {
        base = CLK_HSE_HZ;
        tmp &= ~(3 << 6); // mux HCLK to 32Mhz HSE
    }
#ifdef USE_INT_ROUNDING
    divisor = uint_rdiv(base, hz);
#else
    divisor = base / hz;
#endif
    tmp &= ~((1 << 5) - 1); // zero out the divisor
    tmp |= divisor & ((1 << 5) - 1); // set new divisor
    SYS_SAFE_ACCESS(R16_CLK_SYS_CFG = tmp;); // apply new configuration

    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wformat"
    curr_hclk = (base / divisor);
    printf("hclk: %u, div: %d, base: %u\r\n", curr_hclk, divisor, base);
    #pragma GCC diagnostic pop
    return curr_hclk - hz;
}

s32 clk_req_frequency(clk_id clk, u32 hz) {
    s32 diff    = 0;
    u8  divisor = curr_hclk / hz;
    u8  tmp     = 0;
    
    /* stoping the clock is not supported here, use clk_configure */
    /* NOTE: maybe just combine those functions based on this special case? */
    // assert(hz != 0);

    switch (clk) {
        case CLK_HCLK:
            diff = clk_set_hclk(hz);
        break;
        case CLK_SPI0:
            if (divisor < 2) 
                divisor = 2;
            R8_SPI0_CLOCK_DIV = divisor;
        break;
        /* Actualy clocked straight from HSE 32M crystal */
        case CLK_ADC:
            tmp = R8_ADC_CFG & ~(3 << 6);
            divisor = (32 * MHZ) / hz;
            if (divisor < 5) {
                tmp |= 1 << 6;
                divisor = 4;
            }
            else if (divisor < 7) {
                tmp |= 2 << 6;
                divisor = 6;
            }
            else if (divisor < 9) {
                tmp |= 3 << 6;
                divisor = 8;
            }
            else {
                divisor = 10;
            }
            R8_ADC_CFG = tmp;
            return (32 * MHZ / divisor) - hz;
        break;
        case CLK_PWMX:
            if (divisor == 0)
                divisor = 1;
            R16_PWM_CLOCK_DIV = divisor - 1; /* idk, it appears that 0 is a valid value? */
        break;
        default:
#ifndef NDEBUG
            report("requested change of frequency on constant clk!");
#endif
        break;
    }

    diff = (curr_hclk / divisor) - hz;
    return diff;
}
