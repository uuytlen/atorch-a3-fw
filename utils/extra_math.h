#ifndef EXTRA_MATH_H
#define EXTRA_MATH_H

#include "ch32fun.h"
#define uint_rdiv(n, d) (((n) + (d)/2)/(d))

inline s32 extend24(s32 val) {
    return (val << 8) >> 8;
}

#endif
