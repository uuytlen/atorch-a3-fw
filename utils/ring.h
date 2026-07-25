#ifndef LIB_RING_H
#define LIB_RING_H

#include "ch32fun.h"

/* HACK: uses u16 to fit into a pointer union */
typedef struct {
    u16 offset;
    u16 capacity;
} ring_info;


#endif
