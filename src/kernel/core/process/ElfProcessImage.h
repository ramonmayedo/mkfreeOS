#ifndef ELFPROCESSIMAGE_H
#define ELFPROCESSIMAGE_H
#include "IProcessImage.h"

class ElfProcessImage : public IProcessImage {
public:
    ElfProcessImage(ProcessAddressSpace* as, u32 entry, u32 stackTop,
                     u32 heap, u32 threadPool);

    ProcessAddressSpace* addressSpace() override { return as; }
    u32                   entryPoint()  override { return entry; }
    u32                   userStackTop()override { return stackTop; }
    u32                   heapStart()   override { return heap; }
    u32                   threadStackPool() override { return threadPool; }

private:
    ProcessAddressSpace* as;
    u32 entry, stackTop, heap, threadPool;
};

#endif
