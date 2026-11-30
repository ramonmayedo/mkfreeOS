/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
 */

#include "Malloc.h"
#include "MemoryPool.h"
#include "MemoryZone.h"
#include "VmConstants.h"
#include "../../core/score.h"
#include "../../architecture/arch.h"
#include "../sync/LockGuard.h"

extern KernelCore core;
extern Arch arch;

Malloc::Malloc()
    : _mallocFn(&Malloc::mallocEarly),
      _freeFn(&Malloc::freeEarly),
      pool(nullptr), heapStart(0), heapEnd(0), heapPtr(0) {}

//---- Entry points públicos: 1 indirect call, cero branch ------------------

void *Malloc::malloc(u32 asize)  { return _mallocFn(this, asize); }
void  Malloc::free  (void *ptr)  { _freeFn(this, ptr); }

void Malloc::enableConcurrency() {
    //Single-thread aún en el momento del swap (invariante mantenida por el
    //flow secuencial de kernel.cc::start). No hace falta atomic — el context
    //switch subsiguiente actúa como full memory barrier para threads futuros.
    _mallocFn = &Malloc::mallocConcurrent;
    _freeFn   = &Malloc::freeConcurrent;
}

//---- Dispatchers estáticos ------------------------------------------------

void *Malloc::mallocEarly(Malloc *self, u32 size) {
    return self->allocateUnlocked(size);
}

void Malloc::freeEarly(Malloc *self, void *ptr) {
    self->freeUnlocked(ptr);
}

void *Malloc::mallocConcurrent(Malloc *self, u32 size) {
    LockGuard<SpinlockIrq> guard(&self->heapLock);
    return self->allocateUnlocked(size);
}

void Malloc::freeConcurrent(Malloc *self, void *ptr) {
    LockGuard<SpinlockIrq> guard(&self->heapLock);
    self->freeUnlocked(ptr);
}

void Malloc::initialize(MemoryPool *apool)
{
    pool = apool;
    heapStart = pool->getZone()->getStart();
    heapEnd = pool->getZone()->getEnd();
    heapPtr = heapStart;
    bsrk(1); // primera pagina del heap: siembra el bloque libre inicial
}

// DEBUG: verifica integridad del heap desde heapStart hasta heapPtr.
void Malloc::integrityCheck(const char *tag)
{
    MallocHeader *w = (MallocHeader *)heapStart;
    MallocHeader *heapEndPtr = (MallocHeader *)heapPtr;
    while (w < heapEndPtr)
    {
        if (w->size == 0 || w->size > heapEnd - heapStart)
        {
            core.log.printf("[%s] INTEGRITY FAIL at %h size=%i used=%i /n",
                            tag, (u32)w, (int)w->size, (int)w->used);
            u8 *bytes = (u8 *)w;
            core.log.printf("[%s] bytes: %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h /n",
                            tag,
                            (int)bytes[0], (int)bytes[1], (int)bytes[2], (int)bytes[3],
                            (int)bytes[4], (int)bytes[5], (int)bytes[6], (int)bytes[7],
                            (int)bytes[8], (int)bytes[9], (int)bytes[10], (int)bytes[11],
                            (int)bytes[12], (int)bytes[13], (int)bytes[14], (int)bytes[15]);
            core.log.kernelStop("KERNEL <MALLOC> integrity check FAIL /n");
        }
        w = (MallocHeader *)((u8 *)w + w->size);
    }
}

//Engine real — asume atomicidad externa (garantizada por el dispatcher
//correspondiente: single-thread en early boot, SpinlockIrq en runtime).
//NO tomar heapLock aquí — los dispatchers lo hacen si corresponde.
void *Malloc::allocateUnlocked(u32 asize)
{
    u32 realSize;
    MallocHeader *blockMemory;
    if (asize == 0)
        return 0;

    // integrityCheck("MALLOC_IN");

    realSize = sizeof(MallocHeader) + asize;
    if (realSize < 16)
        realSize = 16;
    blockMemory = (MallocHeader *)heapStart;

    while (blockMemory->used || realSize > blockMemory->size)
    {

        if (blockMemory->size == 0)
        {
            core.log.printf("[MALLOC] corrupt size=0 at %h asize=%i realSize=%i /n",
                            (u32)blockMemory, (int)asize, (int)realSize);
            u8 *bytes = (u8 *)blockMemory;
            core.log.printf("[MALLOC] corrupt bytes: %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h /n",
                            (int)bytes[0], (int)bytes[1], (int)bytes[2], (int)bytes[3],
                            (int)bytes[4], (int)bytes[5], (int)bytes[6], (int)bytes[7],
                            (int)bytes[8], (int)bytes[9], (int)bytes[10], (int)bytes[11],
                            (int)bytes[12], (int)bytes[13], (int)bytes[14], (int)bytes[15]);
            MallocHeader *walker = (MallocHeader *)heapStart;
            MallocHeader *prev = 0;
            MallocHeader *pprev = 0;
            while (walker < blockMemory)
            {
                if (walker->size == 0)
                    break;
                pprev = prev;
                prev = walker;
                walker = (MallocHeader *)((u8 *)walker + walker->size);
            }
            if (pprev)
                core.log.printf("[MALLOC] pprev at %h size=%i used=%i /n",
                                (u32)pprev, (int)pprev->size, (int)pprev->used);
            if (prev)
            {
                core.log.printf("[MALLOC] prev  at %h size=%i used=%i /n",
                                (u32)prev, (int)prev->size, (int)prev->used);
                u8 *tail = (u8 *)prev + prev->size - 16;
                core.log.printf("[MALLOC] prev tail: %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h /n",
                                (int)tail[0], (int)tail[1], (int)tail[2], (int)tail[3],
                                (int)tail[4], (int)tail[5], (int)tail[6], (int)tail[7],
                                (int)tail[8], (int)tail[9], (int)tail[10], (int)tail[11],
                                (int)tail[12], (int)tail[13], (int)tail[14], (int)tail[15]);
            }
            core.log.printf("[MALLOC] heapPtr=%h heapEnd=%h /n", heapPtr, heapEnd);
            core.log.kernelStop("KERNEL <MALLOC> Error, corrupt Virtual Memory size=0 /n");
        }

        blockMemory = (MallocHeader *)((u8 *)blockMemory + blockMemory->size);

        if (blockMemory == (MallocHeader *)heapPtr)
        {
            u32 sizeRes = (realSize + VM_PAGE_SIZE - 1) / VM_PAGE_SIZE;
            bsrk(sizeRes);
        }
        else if (blockMemory > (MallocHeader *)heapEnd)
            core.log.kernelStop("KERNEL <MALLOC> Error, Kernel memory limit exceeded /n");
    }
    u32 restSize = blockMemory->size - realSize;
    if (restSize < 16)
        blockMemory->used = 1;
    else
    {
        MallocHeader *partBlockMemory = (MallocHeader *)((u8 *)blockMemory + realSize);
        partBlockMemory->size = restSize;
        partBlockMemory->used = 0;
        blockMemory->size = realSize;
        blockMemory->used = 1;
    }
    return ((u8 *)blockMemory + sizeof(MallocHeader));
}

void *Malloc::bsrk(u32 anpages)
{
    u32 newTop = heapPtr + anpages * VM_PAGE_SIZE;

    if (newTop > heapEnd)
        core.log.kernelStop("KERNEL <KBSRK> Error, virtual memory for Kernel exceeded /n");

    MallocHeader *blockMemory = (MallocHeader *)heapPtr;

    u8 *virt = pool->allocatePages(anpages);
    if (!virt)
        core.log.kernelStop("KERNEL <KBSRK> Error, there are no pages available to assign to the Kernel /n");

    heapPtr += anpages * VM_PAGE_SIZE;
    blockMemory->size = anpages * VM_PAGE_SIZE;
    blockMemory->used = 0x0;
    return blockMemory;
}

//Engine real — ver allocateUnlocked arriba.
void Malloc::freeUnlocked(void *amemory)
{
    u8 *memoryPtr = (u8 *)amemory;
    if (memoryPtr == 0)
        return;

    if (((u32)memoryPtr - sizeof(MallocHeader)) < heapStart)
        core.log.kernelStop("KERNEL <FREE> Error, this element is below the Kernel Heap /n");

    if ((u32)memoryPtr > heapEnd)
        core.log.kernelStop("KERNEL <FREE> Error, this element is above the Kernel Heap /n");

    integrityCheck("FREE_IN");

    MallocHeader *blockMemory = (MallocHeader *)(memoryPtr - sizeof(MallocHeader));

    if (blockMemory->size == 0)
        core.log.kernelStop("KERNEL <FREE> Error, corrupt Virtual Memory size=0 /n");

    if (blockMemory->used == 0)
    {
        core.log.printf("[FREE] DOUBLE FREE at %h size=%i /n",
                        (u32)blockMemory, (int)blockMemory->size);

        u8 *bytes = (u8 *)memoryPtr;
        core.log.printf("[FREE] payload: %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h %h /n",
                        (int)bytes[0], (int)bytes[1], (int)bytes[2], (int)bytes[3],
                        (int)bytes[4], (int)bytes[5], (int)bytes[6], (int)bytes[7],
                        (int)bytes[8], (int)bytes[9], (int)bytes[10], (int)bytes[11],
                        (int)bytes[12], (int)bytes[13], (int)bytes[14], (int)bytes[15]);

        core.log.printf("[FREE] backtrace: /n");
        BacktraceFrame frames[10];
        u32 n = arch.cpu->backtrace(frames, 10);
        for (u32 i = 0; i < n; i++)
            core.log.printf("[FREE]   #%i EIP=%h EBP=%h /n", (int) i, frames[i].eip, frames[i].ebp);

        core.log.kernelStop("KERNEL <FREE> Error, double free detected /n");
    }

    blockMemory->used = 0;

    MallocHeader *partBlockMemory;
    partBlockMemory = (MallocHeader *)((u8 *)blockMemory + blockMemory->size);
    while (partBlockMemory < (MallocHeader *)heapPtr && partBlockMemory->used == 0)
    {
        if (partBlockMemory->size == 0)
            break;
        blockMemory->size += partBlockMemory->size;
        partBlockMemory = (MallocHeader *)((u8 *)blockMemory + blockMemory->size);
    }
    return;
}
