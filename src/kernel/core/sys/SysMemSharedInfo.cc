#include "SysMemSharedInfo.h"
#include "../../libs/json/JsonWriter.h"
#include "../../libs/string/kconversion.h"
#include "../memory/SharedMemoryManager.h"
#include "../memory/SharedMemoryRegion.h"
#include "../memory/ProcessMemoryManager.h"

extern ProcessMemoryManager* processMemory;

SysMemSharedInfo::~SysMemSharedInfo() { delete[] json_; }

void SysMemSharedInfo::generate() {
    SharedMemoryManager* sm  = processMemory->shared();
    int                  cnt = sm->regionCount();

    u32 capacity = (u32) cnt * 96 + 16;
    if (capacity < 16) capacity = 16;
    json_ = new char[capacity];
    JsonWriter w(json_, capacity);
    KConversion conv;
    char val[16];

    w.beginArray();
    for (int i = 0; i < cnt; i++) {
        SharedMemoryRegion* r = sm->regionAt(i);
        if (r->isZombie()) continue;
        w.beginObject();
        conv.IntToStrChar((int) r->id(), val);
        w.string("id", val);
        conv.IntToStrChar(r->key(), val);
        w.string("key", val);
        conv.IntToHexChar((int) r->vStart(), val, 0);
        w.string("virt", val);
        conv.IntToStrChar((int) r->sizePages(), val);
        w.string("pages", val);
        conv.IntToStrChar(r->refCount(), val);
        w.string("refs", val);
        w.endObject();
    }
    w.endArray();

    length_    = w.length();
    generated_ = true;
}

int SysMemSharedInfo::read(void* buffer, u32 size) {
    if (!generated_) generate();
    u32 remain = length_ - offset_;
    if (!remain) return 0;
    u32 n = remain < size ? remain : size;
    char* dst = (char*) buffer;
    for (u32 i = 0; i < n; i++) dst[i] = json_[offset_ + i];
    offset_ += n;
    return (int) n;
}

int SysMemSharedInfo::getSize() {
    if (!generated_) generate();
    return (int) length_;
}
