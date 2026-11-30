#include "SysMemHeapInfo.h"
#include "../../libs/json/JsonWriter.h"
#include "../../libs/string/kconversion.h"
#include "../score.h"

extern KernelCore core;

SysMemHeapInfo::~SysMemHeapInfo() { delete[] json_; }

void SysMemHeapInfo::generate() {
    json_ = new char[128];
    JsonWriter w(json_, 128);
    KConversion conv;
    char val[16];

    w.beginObject();

    conv.IntToHexChar((int) core.malloc.heapBase(), val, 0);
    w.string("start", val);

    conv.IntToStrChar((int) core.malloc.heapUsed(), val);
    w.string("used", val);

    conv.IntToStrChar((int) core.malloc.heapTotal(), val);
    w.string("total", val);

    w.endObject();
    length_    = w.length();
    generated_ = true;
}

int SysMemHeapInfo::read(void* buffer, u32 size) {
    if (!generated_) generate();
    u32 remain = length_ - offset_;
    if (!remain) return 0;
    u32 n = remain < size ? remain : size;
    char* dst = (char*) buffer;
    for (u32 i = 0; i < n; i++) dst[i] = json_[offset_ + i];
    offset_ += n;
    return (int) n;
}

int SysMemHeapInfo::getSize() {
    if (!generated_) generate();
    return (int) length_;
}
