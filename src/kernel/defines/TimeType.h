#ifndef TIMETYPE_H
#define TIMETYPE_H
#include "types.h"

//Datetime cross-cutting: producido por driver Clock (drivers/Clock.h) y
//consumido por el agregador de estado del kernel (core/KernelState.h::Maps).
//Público — potencialmente compartible con userspace en el futuro.
struct ClockMap {
    u32 weakUp;
    u32 hour;
    u32 minute;
    u32 second;
    u32 year;
    u32 month;
    u32 day;
    u32 weekDay;
};

#endif
