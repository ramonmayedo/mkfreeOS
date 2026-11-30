#include "SysMemInfo.h"
#include "../../libs/json/JsonWriter.h"
#include "../../libs/string/kconversion.h"
#include "../memory/VirtualMemory.h"
#include "../memory/KernelMemoryManager.h"
#include "../memory/KernelPagePool.h"
#include "../memory/VmConstants.h"
#include "../score.h"

extern KernelCore core;
extern VirtualMemory* virtualMemory;
extern KernelMemoryManager* kernelMemory;

SysMemInfo::~SysMemInfo() { delete[] json_; }

void SysMemInfo::generate() {
    json_ = new char[256];
    JsonWriter w(json_, 256);
    KConversion conv;
    char val[16];

    w.beginObject();

    IPhysicalMemory* phys = virtualMemory->getPhysicalMemory();
    conv.IntToStrChar((int)(phys->totalPages() * VM_PAGE_SIZE), val);
    w.string("physTotal", val);
    conv.IntToStrChar((int)(phys->usedPages() * VM_PAGE_SIZE), val);
    w.string("physUsed", val);

    conv.IntToStrChar((int) core.malloc.heapUsed(), val);
    w.string("heap", val);

    u32 pheapUsed = 0;
    for (int i = 0; i < kernelMemory->poolCount(); i++)
        pheapUsed += kernelMemory->poolAt(i)->usedPages();
    conv.IntToStrChar((int)(pheapUsed * VM_PAGE_SIZE), val);
    w.string("pheap", val);

    u32 deviceBytes = 0;
    for (int i = 0; i < kernelMemory->deviceCount(); i++)
        deviceBytes += kernelMemory->deviceAt(i)->size();
    for (int i = 0; i < kernelMemory->dmaCount(); i++)
        deviceBytes += kernelMemory->dmaAt(i).pages * VM_PAGE_SIZE;
    conv.IntToStrChar((int) deviceBytes, val);
    w.string("device", val);

    w.endObject();
    length_    = w.length();
    generated_ = true;
}

int SysMemInfo::read(void* buffer, u32 size) {
    if (!generated_) generate();
    u32 remain = length_ - offset_;
    if (!remain) return 0;
    u32 n = remain < size ? remain : size;
    char* dst = (char*) buffer;
    for (u32 i = 0; i < n; i++) dst[i] = json_[offset_ + i];
    offset_ += n;
    return (int) n;
}

int SysMemInfo::getSize() {
    if (!generated_) generate();
    return (int) length_;
}
