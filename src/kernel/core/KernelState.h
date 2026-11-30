#ifndef KERNELSTATE_H
#define KERNELSTATE_H

#include "../defines/types.h"
#include "memory/includes/MemoryTypes.h"           // MemoryPagination

//Agregador de estado global del kernel: paginación + contadores de ticks +
//memoria usada. Distinto de KernelCore (que agrega servicios como stdInput,
//deviceManager, etc.). Este es puramente "estado leído".
//
//El reloj RTC vive dentro del driver Clock (drivers/Clock.h::_cache); ya no
//se replica aquí — drivers no conocen Maps del core.
struct Maps {
    MemoryPagination memoryPagination; //Info de la paginacion
    //ticks/totalTicks: Clock (core/time/) owns tick counter
    //ticksKernelDelay: Lapic usa x86KernelDelay (arch), CdIde usa IClock::expired
};

#endif
