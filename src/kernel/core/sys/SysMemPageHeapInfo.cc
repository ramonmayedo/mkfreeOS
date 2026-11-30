#include "SysMemPageHeapInfo.h"
#include "../../libs/json/JsonWriter.h"
#include "../../libs/string/kconversion.h"
#include "../memory/KernelMemoryManager.h"
#include "../memory/KernelPagePool.h"

extern KernelMemoryManager* kernelMemory;

SysMemPageHeapInfo::~SysMemPageHeapInfo() { delete[] json_; }

void SysMemPageHeapInfo::generate() {
    json_ = new char[64];
    JsonWriter w(json_, 64);
    KConversion conv;
    char val[16];

    u32 used  = 0;
    u32 total = 0;
    for (int i = 0; i < kernelMemory->poolCount(); i++) {
        KernelPagePool* p = kernelMemory->poolAt(i);
        used  += p->usedPages();
        total += p->totalPages();
    }

    w.beginObject();
    conv.IntToStrChar((int) used, val);
    w.string("used", val);
    conv.IntToStrChar((int) total, val);
    w.string("total", val);
    w.endObject();

    length_    = w.length();
    generated_ = true;
}

int SysMemPageHeapInfo::read(void* buffer, u32 size) {
    if (!generated_) generate();
    u32 remain = length_ - offset_;
    if (!remain) return 0;
    u32 n = remain < size ? remain : size;
    char* dst = (char*) buffer;
    for (u32 i = 0; i < n; i++) dst[i] = json_[offset_ + i];
    offset_ += n;
    return (int) n;
}

int SysMemPageHeapInfo::getSize() {
    if (!generated_) generate();
    return (int) length_;
}
