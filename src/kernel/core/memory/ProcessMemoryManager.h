#ifndef PROCESSMEMORYMANAGER_H
#define PROCESSMEMORYMANAGER_H

#include "SharedMemoryManager.h"

class VirtualMemory;

//Fachada de memoria por-proceso. Expone primitivas de shared memory
//via shared(); el dispatch de sysSharedMemory vive en handlers/memory.cc.
class ProcessMemoryManager {
public:
    ProcessMemoryManager(VirtualMemory* vm);
    void initialize();
    SharedMemoryManager* shared() { return sharedMem; }
private:
    VirtualMemory*       vm;
    SharedMemoryManager* sharedMem;
};

extern ProcessMemoryManager* processMemory;

#endif
