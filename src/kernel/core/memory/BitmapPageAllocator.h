#ifndef BITMAPPAGEALLOCATOR_H
#define BITMAPPAGEALLOCATOR_H

#include "IPageAllocator.h"
#include "../sync/Spinlock.h"

class BitmapPageAllocator : public IPageAllocator {
public:
    BitmapPageAllocator();

    void initialize(u32 totalPages, u32 reservedPages, u8* memory) override;
    u32  allocatePages(u32 count) override;
    void freePages(u32 index, u32 count) override;
    u32  totalPages() override;
    u32  usedPages()  override;

private:
    u32  allocateUnlocked(u32 count);
    void freeUnlocked(u32 index, u32 count);

    u8*         bitmap;
    u32         pageCount;
    u32         used;
    //Cursor "next-fit": proximo scan empieza aqui, no desde 0. Con pools
    //grandes y bitmap fragmentado, el scan desde 0 era O(pageCount) → IRQs
    //off por ms bajo SpinlockIrq → keyboard buffer full en Bochs. Con hint,
    //scan tipico O(count).
    u32         hintBit;
    SpinlockIrq allocLock;
};

#endif
