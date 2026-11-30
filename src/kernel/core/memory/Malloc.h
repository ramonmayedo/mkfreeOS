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

#ifndef MALLOC_H
#define MALLOC_H
#include "../../defines/types.h"
#include "IMalloc.h"
#include "../sync/Spinlock.h"

class MemoryPool;

struct MallocHeader {
    u8 pgsize : 2;
    u8 used : 1;
    u8 option : 5;
    u32 size;
} __attribute__((packed));

//Two-mode allocator: dispatch por function pointer.
//
//Boot early: _mallocFn = &mallocEarly (sin lock, single-thread invariant
//garantizada por el flow secuencial de start()).
//
//Después de enableConcurrency(): _mallocFn = &mallocConcurrent (SpinlockIrq).
//
//Cero `if` en el hot path — un solo indirect call per malloc/free.
class Malloc : public IMalloc {
public:
    Malloc();
    void  initialize(MemoryPool* pool) override;
    void* malloc(u32 asize) override;    //dispatch via _mallocFn
    void  free(void* amemory) override;  //dispatch via _freeFn

    //Swap único: reemplaza los dispatchers early por los concurrent.
    //Debe llamarse ANTES de que el scheduler arranque múltiples threads
    //(en kernel.cc justo antes de kernel()).
    void enableConcurrency();

    u32 heapBase()  const { return heapStart; }
    u32 heapUsed()  const { return heapPtr   - heapStart; }
    u32 heapTotal() const { return heapEnd   - heapStart; }

private:
    //---- Engine (impl real, unlocked). Reusado por ambos dispatchers. -------
    void* allocateUnlocked(u32 size);
    void  freeUnlocked(void* ptr);
    void* bsrk(u32 anpages);
    void  integrityCheck(const char* tag);

    //---- Dispatchers estáticos — `self` param para acceder members ----------
    typedef void* (*MallocFn)(Malloc* self, u32 size);
    typedef void  (*FreeFn)  (Malloc* self, void* ptr);

    //Early: pasa directo a allocateUnlocked/freeUnlocked. Sin lock.
    //Usable durante boot single-thread cuando no hay concurrencia.
    static void* mallocEarly     (Malloc* self, u32 size);
    static void  freeEarly       (Malloc* self, void* ptr);
    //Concurrent: SpinlockIrq + allocateUnlocked/freeUnlocked.
    //Usable después de enableConcurrency() + IDT ready.
    static void* mallocConcurrent(Malloc* self, u32 size);
    static void  freeConcurrent  (Malloc* self, void* ptr);

    MallocFn _mallocFn;
    FreeFn   _freeFn;

    MemoryPool*  pool;
    u32          heapStart;
    u32          heapEnd;
    u32          heapPtr;
    //Nivel 10 en LOCK_HIERARCHY.md. Sólo tocado por los dispatchers concurrent.
    SpinlockIrq  heapLock;
};

#endif
