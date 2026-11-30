// legacy — algoritmo migrado a BitmapPageAllocator + PhysicalMemoryAllocator
#ifndef MEMORYBITMAP_H
#define MEMORYBITMAP_H

#include "../../defines/types.h"
#include "IPhysicalMemory.h"

class MemoryBitmap : public IPhysicalMemory {
public:
    MemoryBitmap();
    MemoryBitmap(u8 *abitmap, u32 asize);

    // IPhysicalMemory
    void  initialize(u32 totalPages, u32 reservedPages, u8 *bitmapMem) override;
    void* allocatePage() override;
    void  freePage(void *addr) override;
    u32   totalPages() override;
    u32   usedPages()  override;

    // API existente
    void setBitmap(u8 *abitmap, u32 asize);
    u8*  getPageToBitmap();
    u8*  getPageToBitmap(u32 countPages);
    int  relasePageToBitmap(u8 *memoryAddress);
    int  relasePageToBitmap(u8 *memoryAddress, int countPages);
    int  initializedBitmap(u32 countPages);
    u32  getOcupped();
private:
    u8  *bitmap;
    u32  pageCount;
    u32  occuped;
    u8*  getBitmapContiguosMen8(u32 countPages);
    u8*  getBitmapContiguosMay8(u32 countPages);
};
#endif
