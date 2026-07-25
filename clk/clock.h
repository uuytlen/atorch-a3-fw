#ifndef CLOCK_H
#define CLOCK_H

#include "ch32fun.h"

#define KHZ 1000
#define MHZ KHZ * KHZ

#define CLK_LSI_HZ 32 * KHZ
#define CLK_HSE_HZ 32 * MHZ

/* NOTE: clock gating register is 16-bit wide on ch573 (ch573DS1.pdf p26)
 * this might need changing for other chips! */
/* It might be useful to reconsider introducing some separate id */
typedef u16 clk_id;

typedef enum {
    disable = 0,
    enable  = 1,
} clk_op;

/* Basic clock congiguration
 *
 * clk_id: clok to configure (corresponds to the bit in R16_SLP_CLK_OFF register)
 * op: operation to perform on clock
 */
void clk_configure(clk_id clk, clk_op op);

/* Request a frequency for a specified clock
 *
 * clk_id: clok to configure
 * hz: requested frequency
 *
 * Return: a difference between applied and requested frequency
 */
s32 clk_req_frequency(clk_id clk, u32 hz);

/* TODO: timers might go there */

#endif
