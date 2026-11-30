#ifndef VIRTUALMEMORYTYPES64_H
#define VIRTUALMEMORYTYPES64_H

#include "../../../defines/types.h"
#include "../../../core/memory/VmConstants.h"

//---- Flags de entrada de pagina x64 (hardware bits) --------------------------
#define PG64_PRESENT   (1ULL << 0)   //P — pagina presente
#define PG64_WRITE     (1ULL << 1)   //R/W — escritura permitida
#define PG64_USER      (1ULL << 2)   //U/S — acceso desde ring 3
#define PG64_2MB       (1ULL << 7)   //PS — hugepage 2MB (en PDE)
#define PG64_NX        (1ULL << 63)  //XD — no ejecutable (requiere EFER.NXE)

//---- Flags arch-neutral pasados a mapPage() ----------------------------------
#define WM_PG_CACHE_DISABLED   0x00000010  //PCD (bit 4) — deshabilita cache L1/L2

//Mascara de la direccion fisica en una entrada de pagina (bits 51:12).
#define PG64_ADDR_MASK 0x000FFFFFFFFFF000ULL

//---- Direcciones fisicas de las tablas de arranque del kernel -----------------
//PML4 del kernel en el topde la memoria accesible antes de la heap.
//Se colocan justo debajo de 4MB donde el linker deja espacio libre.
#define X64_PML4       0x003FF000ULL
#define X64_PDPT_BOOT  0x003FE000ULL
#define X64_PD_BOOT    0x003FD000ULL

//---- Indices de tablas de paginas a partir de una VA de 48-bit ---------------
#define PML4_IDX(va)  (((u64)(va) >> 39) & 0x1FF)
#define PDPT_IDX(va)  (((u64)(va) >> 30) & 0x1FF)
#define PD_IDX(va)    (((u64)(va) >> 21) & 0x1FF)
#define PT_IDX(va)    (((u64)(va) >> 12) & 0x1FF)

#endif
