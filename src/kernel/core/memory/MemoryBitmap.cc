#include "MemoryBitmap.h"
#include "VmConstants.h"

MemoryBitmap::MemoryBitmap() {
    bitmap    = nullptr;
    pageCount = 0;
    occuped   = 0;
}

MemoryBitmap::MemoryBitmap(u8* abitmap, u32 asize) {
    bitmap    = abitmap;
    pageCount = asize;
    occuped   = 0;
    for (u32 i = 0; i < pageCount / 8; i++)
        bitmap[i] = 0x0;
}

void MemoryBitmap::setBitmap(u8* abitmap, u32 asize) {
    bitmap    = abitmap;
    pageCount = asize;
    occuped   = 0;
    for (u32 i = 0; i < pageCount / 8; i++)
        bitmap[i] = 0x0;
}

u8* MemoryBitmap::getPageToBitmap() {
    for (u32 i = 0; i < pageCount / 8; i++) {
        if (bitmap[i] != 0xFF) {
            for (u32 j = 0; j < 8; j++) {
                if ((bitmap[i] & (1 << j)) == 0) {
                    u32 addr = ((8 * i) + j) * VM_PAGE_SIZE;
                    bitmap[i] |= (1 << j);
                    occuped++;
                    return (u8*) addr;
                }
            }
        }
    }
    return nullptr;
}

u8* MemoryBitmap::getPageToBitmap(u32 countPages) {
    if (countPages >= 8)
        return getBitmapContiguosMay8(countPages);
    if (countPages < 8)
        return getBitmapContiguosMen8(countPages);
    return 0;
}

int MemoryBitmap::relasePageToBitmap(u8* memoryAddress) {
    u32 indexBitmap = (u32) memoryAddress / VM_PAGE_SIZE;
    u32 indexBit = indexBitmap % 8;
    indexBitmap /= 8;
    bitmap[indexBitmap] &= ~(1 << indexBit);
    occuped--;
    return 0;
}

int MemoryBitmap::relasePageToBitmap(u8* memoryAddress, int countPages) {
    u32 indexBitmap = (u32) memoryAddress / VM_PAGE_SIZE;
    u32 indexBit = indexBitmap % 8;
    indexBitmap /= 8;
    u32 byteCount = countPages / 8, bitCount = countPages % 8;
    int i = indexBitmap;
    for (i; i < (indexBitmap + byteCount); i++)
        bitmap[i] = 0x0;
    if (byteCount) {
        i++;
        indexBit = 0;
    }
    for (int k = indexBit; k < bitCount; k++)
        bitmap[i] &= ~(1 << k);
    return 0;
}

int MemoryBitmap::initializedBitmap(u32 countPages) {
    u32 pagesComp = countPages / 8;
    u32 bitsComp = countPages % 8;
    for (u32 i = 0; i < pagesComp; i++)
        bitmap[i] = 0xFF;
    if (bitsComp) {
        for (u32 k = 0; k < bitsComp; k++)
            bitmap[pagesComp] |= (1 << k);
    }
    occuped = countPages;
    return 0;
}

u32 MemoryBitmap::getOcupped() {
    return occuped;
}

u8 * MemoryBitmap::getBitmapContiguosMay8(u32 countPages) {
    u32 byteCount = countPages / 8, bitCount = countPages % 8;
    if (bitCount > 0) byteCount++;
    u32 byteFind = 0, startMemory = 0;
    for (int i = 0; i < (int)(pageCount / 8); i++) {
        if (bitmap[i] == 0x0) {
            if (byteFind == 0) startMemory = i;
            byteFind++;
            if (byteFind == byteCount) {
                for (int k = startMemory; k < (int)(byteCount + startMemory); k++)
                    bitmap[k] = 0xFF;
                occuped += countPages;
                return (u8*) ((startMemory * 8) * VM_PAGE_SIZE);
            }
        } else byteFind = 0;
    }
    return nullptr;
}

u8 * MemoryBitmap::getBitmapContiguosMen8(u32 countPages) {
    u32 bitFind = 0, startMemory, bitCount = countPages % 8;
    for (u32 i = 0; i < pageCount / 8; i++) {
        if (bitmap[i] != 0xFF) {
            for (u32 j = 0; j < 8; j++) {
                if ((bitmap[i] & (1 << j)) == 0) {
                    if (bitFind == 0)
                        startMemory = j;
                    bitFind++;
                    if (bitFind == bitCount) {
                        for (int k = startMemory; k < (int)bitCount; k++)
                            bitmap[i] |= (1 << k);
                        occuped += countPages;
                        return (u8*) (((8 * i) + startMemory) * VM_PAGE_SIZE);
                    }
                } else
                    bitFind = 0;
            }
        }
    }
    return nullptr;
}

// ============================================================
// IPhysicalMemory
// ============================================================

void MemoryBitmap::initialize(u32 totalPages, u32 reservedPages, u8 *bitmapMem) {
    setBitmap(bitmapMem, totalPages);
    initializedBitmap(reservedPages);
}
void* MemoryBitmap::allocatePage()       { return getPageToBitmap(); }
void  MemoryBitmap::freePage(void *addr) { if (!addr) return; relasePageToBitmap((u8*) addr); }
u32   MemoryBitmap::totalPages()         { return pageCount; }
u32   MemoryBitmap::usedPages()          { return getOcupped(); }
