#ifndef IMEMORYMANAGERPUBLIC_H
#define IMEMORYMANAGERPUBLIC_H
#include "../../defines/types.h"

//API "hacia fuera" del kernel memory manager — lo que un driver puede invocar.
//La concreta (KernelMemoryManager) implementa esta interfaz. Aparte, retiene
//metodos internos (createPool, initialize, createDeviceMemory con handle) que
//solo consume el core.
class IMemoryManagerPublic {
public:
    virtual ~IMemoryManagerPublic() {}
    //Mapea un rango fisico MMIO (BAR, framebuffer, etc.) al espacio virtual del
    //kernel. Devuelve la direccion virtual, o 0 si falla.
    virtual u8* mapDeviceMemory(u32 phys, u32 size, const char* name = nullptr) = 0;
    //Alloca `pages` paginas fisicamente contiguas para DMA. Devuelve puntero
    //virtual; escribe la direccion fisica en `physOut`.
    virtual u8* allocateDma(const char* name, u32 pages, u32* physOut)  = 0;
};

#endif
