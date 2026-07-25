#ifndef A3_INTRINSICS_H
#define A3_INTRINSICS_H

#include "ch32fun.h"

/* If my math is atleast somewhat correct, 
 * this representation should allow up to 35sec of delay at 60Mhz
 */
#define DELAY_US_HCLK_TIME ((FUNCONF_SYSTEM_CORE_CLOCK)/1000000)
#define DELAY_MS_HCLK_TIME ((FUNCONF_SYSTEM_CORE_CLOCK)/1000)
                                                /* op | sel.div.match | op | rs1 | imm/rs2 */
#define delay_cycles(cycles) asm volatile(".insn r 0xb, 0b00110, 0x1, zero, cycles" :: "ri" (cycles) )

#define Delay_Ms(n) delay_cycles( (n) * DELAY_MS_TIME )

void tetst(){
    Delay_Ms(5);
}

#endif
