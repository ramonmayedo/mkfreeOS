#ifndef MEMORYTYPES_H
#define MEMORYTYPES_H
#include "../../../defines/types.h"
#include "../VmConstants.h"

//Bookkeeping del subsistema de memoria: bitmaps de páginas físicas y
//bitmaps de regiones virtuales del kernel. Interno del subsistema; solo
//lo consumen memoria y el agregador de estado del kernel (Maps).
struct MemoryPagination {
    u32 ramMaxSize;                                            //Maximo tamano que soporta la RAM
    u32 ramPhisic;                                             //Cantidad real de RAM disponible
    u8  bitMapPages[VM_RAM_MAX_PAGE/8];                        //Bitmap de paginas fisicas
    u8  bitMapKernelPagePool[VM_VIRTUAL_KERNEL_PAGE_POOL/8];   //Pool de paginas: PDEs, PTs, buffers
    u8  bitMapKernelHeap[VM_VIRTUAL_KERNEL_HEAP/8];            //Heap dinamico (malloc/bsrk)
    u8  bitMapKernelMmio[VM_VIRTUAL_KERNEL_MMIO/8];            //Rango MMIO (BARs de dispositivos)
    u8  bitMapKernelDma[VM_VIRTUAL_KERNEL_DMA/8];              //Rango DMA (PRDT + bounce buffers)
    u8  bitMapSharedMemory[VM_VIRTUAL_SHARED/8];               //Bitmap de paginas de memoria compartida
    u32 bitMapPageSize;
};

#endif
