#ifndef MMIOPOOL_H
#define MMIOPOOL_H

#include "MemoryZone.h"
#include "../../architecture/IArchVirtualMemory.h"

class MmioPool {
public:
    MmioPool(const char* name, MemoryZone* zone, IArchVirtualMemory* arch);

    const char* getName() const;
    void        setArch(IArchVirtualMemory* aarch) { arch = aarch; }

    // Reserva espacio virtual y mapea una dirección física existente (MMIO).
    // Retorna la virt asignada (o nullptr si no hay hueco).
    void* mapDevice(void* physicalAddress, u32 pages);

    // Libera el mapping virtual y desmapea las páginas.
    bool  unmapDevice(void* virtualAddress, u32 pages);

private:
    const char*         name;
    MemoryZone*        zone;
    IArchVirtualMemory* arch;
};

#endif
