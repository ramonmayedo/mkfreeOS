#ifndef VIRTUAL_MEMORY_H
#define VIRTUAL_MEMORY_H

#include "../../architecture/IArchVirtualMemory.h"
#include "IPhysicalMemory.h"
#include "MemoryZone.h"
#include "MemoryPool.h"
#include "PoolRegistry.h"

// Layer 2 — frames fisicos, page tables (via arch), kernel heap temporal.
// Procesos, regiones y shared memory viven en ProcessMemoryManager (Layer 3).
class VirtualMemory {
public:
    VirtualMemory(IArchVirtualMemory *aarch, IPhysicalMemory *aphysical);

    void  initialize();

    // Physical page allocator (thin wrapper sobre IPhysicalMemory).
    u8*   allocatePage();

    // Mapping unificado: space=nullptr -> kernel; space=handle -> user.
    bool  map(void *space, void *virtualAddress, void *phisicalAddress, u32 flags);

    // Pool de paginas del kernel (PDEs, PTs, buffers) — getter conveniencia
    MemoryPool* getKernelPagePool() { return kernelPagePool; }
    // Pool del heap dinamico del kernel (malloc/bsrk)
    MemoryPool* getKernelHeapPool() { return kernelHeapPool; }

    // Crea/destruye espacios de direcciones (delega a arch).
    u32*  createAddressSpace(u32 *phisicalAddress);

    // Activa el espacio de direcciones de un proceso (carga CR3 en x86)
    void  activateAddressSpace(void* handle);
    // Activa el address space del kernel (defensivo antes de destruir un proceso)
    void  activateKernelAddressSpace();
    // Lee el handle nativo activo (para guardar/restaurar el space activo)
    void* getCurrentAddressSpace() { return arch->readActiveAddressSpace(); }

    // Pools de memoria (kernel-heap, shared, ...) — cada consumidor construye su pool
    // (con storage propio) y lo registra aqui.
    void         registerPool(MemoryPool* pool);
    MemoryPool* getPool(const char* name);

    // Getters para el bootstrap: consumidores que construyen pools en storage estatico
    // necesitan setArch/setPhys en su pool durante initialize().
    IArchVirtualMemory* getArch()          { return arch; }
    IPhysicalMemory*    getPhysicalMemory(){ return phisicalMemory; }

    //Activa el modo concurrente en los BitmapPageAllocator globales de este
    //modulo (g_physBitmapAlloc, g_kernelPagePoolAlloc, g_kernelHeapAlloc).
    //Debe llamarse DESPUES de arch.interrupt->initialize() (IDT lista) para
    //que el sti que hace SpinlockIrq::unlock no dispare IRQ sin handler.
    void enableConcurrency();

private:
    void  releasePage(u8 *aphisicalAddress);

    IArchVirtualMemory *arch;
    IPhysicalMemory    *phisicalMemory;
    MemoryPool        *kernelPagePool;
    MemoryPool        *kernelHeapPool;
    PoolRegistry       pools;
};

extern VirtualMemory *virtualMemory;

#endif
