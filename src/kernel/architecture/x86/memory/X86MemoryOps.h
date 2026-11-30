#ifndef X86MEMORYOPS_H
#define X86MEMORYOPS_H

#include "../../../defines/types.h"

namespace X86MemoryOps
{
    // Copia count palabras de 32 bits (rep movsl)
    inline void copy32(u32* dest, const u32* src, u32 count) {
        asm volatile("rep movsl"
            : : "S"(src), "D"(dest), "c"(count) : "memory");
    }

    // Copia count bytes (rep movsb)
    inline void copyBytes(u8* dest, const u8* src, u32 count) {
        asm volatile("rep movsb"
            : : "S"(src), "D"(dest), "c"(count) : "memory");
    }

    // Rellena count palabras de 32 bits con value (rep stosl)
    inline void fill32(u32* dest, u32 value, u32 count) {
        asm volatile("rep stosl"
            : : "D"(dest), "c"(count), "a"(value) : "memory");
    }
}

#endif
