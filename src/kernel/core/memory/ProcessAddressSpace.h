#ifndef PROCESSADDRESSSPACE_H
#define PROCESSADDRESSSPACE_H

#include "../../defines/types.h"
#include "../../libs/collections/List.h"
#include "../../libs/collections/LockedList.h"

class VirtualMemory;
class UserMemoryPool;
class SharedMemoryMapping;

class ProcessAddressSpace {
public:
    ProcessAddressSpace(VirtualMemory* vm);
    ~ProcessAddressSpace();

    void initialize();
    bool mapPage(void* virtualAddress, void* physicalAddress = nullptr);
    //Desmapa sin liberar la fisica — usado por SHM (la pagina fisica
    //pertenece al sharedPool y otros procesos pueden tenerla mapeada tambien).
    bool unmapPage(void* virtualAddress);
    bool mapFaultPage(void* virtualAddress);
    void destroy();
    void restorePrevious();   // restaura el CR3 activo previo a initialize()

    //---- Heap / brk ---------------------------------------------------------
    void  setBrk(u32 start, u32 limit);
    void* sbrk(int increment);
    u32   brkBase()    const { return brkStart;   }
    u32   brkAddress() const { return brkCurrent; }

    void* nativeHandle();
    u32* pageDirectory();
    u32* pageDirectoryVirtual();
    UserMemoryPool* getPool();

    //Fix SMP (Fase 4d): LockedList — findSharedMappingByAddr itera
    //mientras memory.cc syscall handler puede hacer add/remove desde
    //otro CPU (shmat/shmdt en threads distintos).
    LockedList<SharedMemoryMapping*>*  sharedMappings;
    SharedMemoryMapping*               findSharedMappingByAddr(void* addr);

private:
    VirtualMemory* vm;
    u32*  _pageDirectory;
    u32*  _pageDirectoryVirtual;
    void* _nativeHandle;
    void* _previousHandle;
    UserMemoryPool* userPool;

    u32 brkStart;
    u32 brkCurrent;
    u32 brkLimit;
};

#endif
