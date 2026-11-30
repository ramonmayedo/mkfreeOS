#include "BitmapPageAllocator.h"
#include "../sync/LockGuard.h"

BitmapPageAllocator::BitmapPageAllocator()
    : _allocFn(&allocEarly), _freeFn(&freeEarly),
      bitmap(nullptr), pageCount(0), used(0), hintBit(0) {}

void BitmapPageAllocator::initialize(u32 atotalPages, u32 reservedPages, u8* memory) {
    //Boot single-thread — sin lock aqui. Cero cambio del bitmap setup.
    bitmap    = memory;
    pageCount = atotalPages;
    used      = 0;
    for (u32 i = 0; i < pageCount / 8; i++)
        bitmap[i] = 0x0;
    u32 pagesComp = reservedPages / 8;
    u32 bitsComp  = reservedPages % 8;
    for (u32 i = 0; i < pagesComp; i++)
        bitmap[i] = 0xFF;
    if (bitsComp) {
        for (u32 k = 0; k < bitsComp; k++)
            bitmap[pagesComp] |= (1 << k);
    }
    used    = reservedPages;
    hintBit = reservedPages;   //arrancar el scan justo despues del area reservada
}

//---- Engine (impl real, unlocked). Reusado por ambos dispatchers. ----------
//
//Scan next-fit: empieza en hintBit (ultima posicion alocada) para saltear
//el area ya consumida. Al terminar el bitmap sin encontrar hueco, hace UN
//wrap y busca desde 0 hasta hintBit. Cierra la brecha "primer alloc post-
//free en zona baja" sin degradar los bursts de alloc contiguos.
//
//Fast-path por bytes: si `bitmap[byte] == 0xFF`, skip 8 bits de un tiron.
//Reduce O(pageCount) → O(count) en el caso comun, cortando el tiempo bajo
//SpinlockIrq (era ms en Bochs → keyboard IRQs se perdian).
u32 BitmapPageAllocator::allocateUnlocked(u32 count) {
    if (count == 0) return INVALID_PAGE_INDEX;

    //Dos pasadas: (1) desde hintBit hasta pageCount, (2) desde 0 hasta hintBit.
    for (int pass = 0; pass < 2; pass++) {
        u32 startBit = (pass == 0) ? hintBit : 0;
        u32 endBit   = (pass == 0) ? pageCount : (hintBit < pageCount ? hintBit : pageCount);
        u32 run   = 0;
        u32 start = 0;
        u32 bit   = startBit;
        while (bit < endBit) {
            u32 byte = bit >> 3;
            //Skip byte completo si estamos alineado y el byte esta lleno.
            if ((bit & 7) == 0 && bitmap[byte] == 0xFF) {
                run = 0;
                bit += 8;
                continue;
            }
            u8 mask = (u8)(1u << (bit & 7));
            if ((bitmap[byte] & mask) == 0) {
                if (run == 0) start = bit;
                if (++run == count) {
                    for (u32 b = start; b < start + count; b++)
                        bitmap[b >> 3] |= (u8)(1u << (b & 7));
                    used   += count;
                    hintBit = start + count;   //siguiente scan arranca aqui
                    if (hintBit >= pageCount) hintBit = 0;
                    return start;
                }
            } else {
                run = 0;
            }
            bit++;
        }
    }
    return INVALID_PAGE_INDEX;
}

void BitmapPageAllocator::freeUnlocked(u32 index, u32 count) {
    for (u32 b = index; b < index + count; b++)
        bitmap[b >> 3] &= (u8) ~(1u << (b & 7));
    used -= count;
    //Reset del hint hacia atras si el bloque liberado es mas bajo — asi el
    //proximo alloc reutiliza huecos frescos sin escanear todo el bitmap.
    if (index < hintBit) hintBit = index;
}

//---- Dispatchers estaticos (`self` params) ---------------------------------
u32  BitmapPageAllocator::allocEarly(BitmapPageAllocator* self, u32 count) {
    return self->allocateUnlocked(count);
}
void BitmapPageAllocator::freeEarly(BitmapPageAllocator* self, u32 index, u32 count) {
    self->freeUnlocked(index, count);
}
u32  BitmapPageAllocator::allocConcurrent(BitmapPageAllocator* self, u32 count) {
    LockGuard<SpinlockIrq> g(&self->allocLock);
    return self->allocateUnlocked(count);
}
void BitmapPageAllocator::freeConcurrent(BitmapPageAllocator* self, u32 index, u32 count) {
    LockGuard<SpinlockIrq> g(&self->allocLock);
    self->freeUnlocked(index, count);
}

//---- API publica: solo indireccion --------------------------------------
u32 BitmapPageAllocator::allocatePages(u32 count) { return _allocFn(this, count); }
void BitmapPageAllocator::freePages(u32 index, u32 count) { _freeFn(this, index, count); }

void BitmapPageAllocator::enableConcurrency() {
    _allocFn = &allocConcurrent;
    _freeFn  = &freeConcurrent;
}

u32 BitmapPageAllocator::totalPages() { return pageCount; }
u32 BitmapPageAllocator::usedPages()  { return used; }   //lectura atomica u32 aligned
