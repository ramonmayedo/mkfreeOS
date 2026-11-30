#include "SysMemDeviceInfo.h"
#include "../../libs/json/JsonWriter.h"
#include "../../libs/string/kconversion.h"
#include "../memory/KernelMemoryManager.h"
#include "../memory/DeviceMemory.h"
#include "../memory/VmConstants.h"

extern KernelMemoryManager* kernelMemory;

SysMemDeviceInfo::~SysMemDeviceInfo() { delete[] json_; }

void SysMemDeviceInfo::generate() {
    int devCount = kernelMemory->deviceCount();
    int dmaCount = kernelMemory->dmaCount();
    u32 capacity = (u32)(devCount + dmaCount) * 128 + 16;
    if (capacity < 16) capacity = 16;
    json_ = new char[capacity];
    JsonWriter w(json_, capacity);
    KConversion conv;
    char val[16];

    w.beginArray();

    for (int i = 0; i < devCount; i++) {
        DeviceMemory* d = kernelMemory->deviceAt(i);
        w.beginObject();
        w.string("type", "mmio");
        w.string("name", d->name());
        conv.IntToHexChar((int) d->physicalAddress(), val, 0);
        w.string("phys", val);
        conv.IntToHexChar((int) d->virtualAddress(), val, 0);
        w.string("virt", val);
        conv.IntToStrChar((int) d->size(), val);
        w.string("size", val);
        conv.IntToStrChar((int)(d->size() / VM_PAGE_SIZE), val);
        w.string("pages", val);
        w.endObject();
    }

    for (int i = 0; i < dmaCount; i++) {
        const DmaRegion& r = kernelMemory->dmaAt(i);
        w.beginObject();
        w.string("type", "dma");
        w.string("name", r.name ? r.name : "");
        conv.IntToHexChar((int) r.phys, val, 0);
        w.string("phys", val);
        conv.IntToHexChar((int)(u32) r.virt, val, 0);
        w.string("virt", val);
        conv.IntToStrChar((int)(r.pages * VM_PAGE_SIZE), val);
        w.string("size", val);
        conv.IntToStrChar((int) r.pages, val);
        w.string("pages", val);
        w.endObject();
    }

    w.endArray();
    length_    = w.length();
    generated_ = true;
}

int SysMemDeviceInfo::read(void* buffer, u32 size) {
    if (!generated_) generate();
    u32 remain = length_ - offset_;
    if (!remain) return 0;
    u32 n = remain < size ? remain : size;
    char* dst = (char*) buffer;
    for (u32 i = 0; i < n; i++) dst[i] = json_[offset_ + i];
    offset_ += n;
    return (int) n;
}

int SysMemDeviceInfo::getSize() {
    if (!generated_) generate();
    return (int) length_;
}
