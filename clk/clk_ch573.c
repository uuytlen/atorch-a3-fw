#include "ch5xxhw.h"
#include "clock.h"
#include "../utils/debug.h"

#include <sys/cdefs.h>
/* this should be defined in the main hardware header */
#define R16_SLP_CLK_OFF R8_SLP_CLK_OFF0

#define HCLK 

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

s32 clk_req_frequency(clk_id clk, u32 hz) {
    s32 diff = 0;

    switch (clk) {
case RB_CLK_OFF_AESCCM:
__unreachable();

    }
    if (hz < 16 * MHZ) {
        R16_CLK_SYS_CFG &= ~(3 << 6); // Set HCLK to 32Mhz external clock
    }

    return diff;
}
