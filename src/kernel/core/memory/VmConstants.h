#ifndef VMCONSTANTS_H
#define VMCONSTANTS_H

//Constantes del subsistema de memoria virtual — layout arch-neutral
//32-bit. Interno del kernel; el contrato con la arquitectura vive en
//architecture/IArchVirtualMemory.h.

//-------------------Tamano de pagina-------------------------------------------
#define VM_PAGE_SIZE             0x00001000   //4 KB — arch-neutral (x86, ARM32, RV32)

#define NOT_FLAGS                0x0

//-------------------Memory config----------------------------------------------
#define VM_RAM_MAX_SIZE          0x10000000   //256 MByte Maximo tamano de RAM
#define VM_RAM_MAX_PAGE          (VM_RAM_MAX_SIZE / VM_PAGE_SIZE)
#define VM_KERNEL_END            0x00800000   //Fin del espacio del kernel (8 MByte)

//Nota: el kernel physical layout (VM_KERNEL_PAGE_DIR, VM_KERNEL_PAGE1,
//VM_KERNEL_PAGE1_END) vive en `architecture/IArchVirtualMemory.h` — son
//el contrato entre el OS y cualquier arch que implemente esa interfaz.

//-------------------VMA layout (arch-neutral 32-bit)---------------------------
#define VM_KERNEL_PAGE_HEAP      0x00800000   //Memoria Virtual para reservar paginas del kernel
#define VM_KERNEL_PAGE_HEP_END   0x08000000   //Fin 128 MByte
#define VM_KERNEL_HEAP           0x08000000   //Memoria Virtual de malloc del kernel
#define VM_KERNEL_HEAP_END       0x40000000   //Termina en 1 GByte
#define VM_USER_PAGE             0x40000000   //Memoria de usuario (1 GByte)
#define VM_USER_STACK_END        0x80000000   //Fin de pila de usuario
#define VM_USER_STACK            0xA0000000   //0,5 GByte para la pila de usuario
#define VM_USER_PAGE_END         0xA0000000   //Termina en 0xA0000000
#define VM_USER_PAGE_SHARED      0xA0001000   //Memoria compartida para aplicaciones
#define VM_USER_PAGE_SHARED_END  0xC0000000   //Termina la memoria compartida
#define VM_KERNEL_MMIO_START     0xF0000000   //Rango virtual para mapeos MMIO (BARs de dispositivos)
#define VM_KERNEL_MMIO_END       0xFF000000   //Fin del rango MMIO
#define VM_KERNEL_DMA            0xC0000000   //Rango virtual para buffers DMA (PRDT + bounce)
#define VM_KERNEL_DMA_END        0xC1000000   //16 MB = 4096 paginas

#define VM_VIRTUAL_KERNEL_PAGE_POOL ((VM_KERNEL_PAGE_HEP_END - VM_KERNEL_PAGE_HEAP) / VM_PAGE_SIZE)
#define VM_VIRTUAL_KERNEL_HEAP      ((VM_KERNEL_HEAP_END - VM_KERNEL_HEAP) / VM_PAGE_SIZE)
#define VM_VIRTUAL_KERNEL_MMIO      ((VM_KERNEL_MMIO_END - VM_KERNEL_MMIO_START) / VM_PAGE_SIZE)
#define VM_VIRTUAL_KERNEL_DMA       ((VM_KERNEL_DMA_END - VM_KERNEL_DMA) / VM_PAGE_SIZE)
#define VM_VIRTUAL_SHARED           ((VM_USER_PAGE_SHARED_END - VM_USER_PAGE_SHARED) / VM_PAGE_SIZE)

#endif
