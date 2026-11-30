#include "SysMemDmaInfo.h"
#include "../../libs/json/JsonWriter.h"
#include "../../libs/string/kconversion.h"
#include "../memory/KernelMemoryManager.h"

extern KernelMemoryManager* kernelMemory;

SysMemDmaInfo::~SysMemDmaInfo() { delete[] json_; }

void SysMemDmaInfo::generate() {
    int cnt = kernelMemory->dmaCount();
    u32 capacity = 16 + (u32) cnt * 96;
    if (capacity < 16) capacity = 16;
    json_ = new char[capacity];
    JsonWriter w(json_, capacity);
    KConversion conv;
    char val[16];

    w.beginArray();
    for (int i = 0; i < cnt; i++) {
        const DmaRegion& r = kernelMemory->dmaAt(i);
        w.beginObject();
        w.string("name", r.name ? r.name : "");
        conv.IntToHexChar((int) r.phys, val, 0);
        w.string("phys", val);
        conv.IntToHexChar((int)(u32) r.virt, val, 0);
        w.string("virt", val);
        conv.IntToStrChar((int) r.pages, val);
        w.string("pages", val);
        w.endObject();
    }
    w.endArray();

    length_    = w.length();
    generated_ = true;
}

int SysMemDmaInfo::read(void* buffer, u32 size) {
    if (!generated_) generate();
    u32 remain = length_ - offset_;
    if (!remain) return 0;
    u32 n = remain < size ? remain : size;
    char* dst = (char*) buffer;
    for (u32 i = 0; i < n; i++) dst[i] = json_[offset_ + i];
    offset_ += n;
    return (int) n;
}

int SysMemDmaInfo::getSize() {
    if (!generated_) generate();
    return (int) length_;
}
