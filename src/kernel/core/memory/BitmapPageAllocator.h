#ifndef BITMAPPAGEALLOCATOR_H
#define BITMAPPAGEALLOCATOR_H

#include "IPageAllocator.h"
#include "../sync/Spinlock.h"

//Two-mode allocator (mismo patron que Malloc):
//- Boot early: allocEarly/freeEarly, sin lock. Multiples instancias globales
//  (VirtualMemory, KernelMemoryManager, SharedMemoryManager) se usan antes
//  de que arch.interrupt->initialize() monte la IDT. Un SpinlockIrq::unlock
//  en ese punto haria un `sti` que dispara IRQ pendiente sin handler →
//  triple fault (Fase 2.7.1 rompio Bochs asi).
//- Post enableConcurrency(): allocConcurrent/freeConcurrent con SpinlockIrq.
//Cero if en el hot path — un solo indirect call por allocate/free.
class BitmapPageAllocator : public IPageAllocator {
public:
    BitmapPageAllocator();

    void initialize(u32 totalPages, u32 reservedPages, u8* memory) override;
    u32  allocatePages(u32 count) override;
    void freePages(u32 index, u32 count) override;
    u32  totalPages() override;
    u32  usedPages()  override;

    //Swap unico: reemplaza dispatchers early por concurrent.
    //Debe llamarse DESPUES de arch.interrupt->initialize() (IDT lista).
    void enableConcurrency();

private:
    u32  allocateUnlocked(u32 count);
    void freeUnlocked(u32 index, u32 count);

    typedef u32  (*AllocFn)(BitmapPageAllocator* self, u32 count);
    typedef void (*FreeFn) (BitmapPageAllocator* self, u32 index, u32 count);
    static u32   allocEarly     (BitmapPageAllocator* self, u32 count);
    static void  freeEarly      (BitmapPageAllocator* self, u32 index, u32 count);
    static u32   allocConcurrent(BitmapPageAllocator* self, u32 count);
    static void  freeConcurrent (BitmapPageAllocator* self, u32 index, u32 count);

    AllocFn     _allocFn;
    FreeFn      _freeFn;

    u8*         bitmap;
    u32         pageCount;
    u32         used;
    //Cursor "next-fit": proximo scan empieza aqui, no desde 0. Con pools
    //grandes y bitmap fragmentado, el scan desde 0 era O(pageCount) → IRQs
    //off por ms bajo SpinlockIrq → keyboard buffer full en Bochs. Con hint,
    //scan tipico O(count).
    u32         hintBit;
    //Solo tocado por los dispatchers concurrent (post enableConcurrency).
    SpinlockIrq allocLock;
};

#endif
