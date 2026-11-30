#include "SysMemCacheInfo.h"
#include "../../libs/json/JsonWriter.h"
#include "../../libs/string/kconversion.h"
#include "../device/block/BlockManager.h"
#include "../device/block/cache/BlockCache.h"
#include "../score.h"

extern KernelCore core;

SysMemCacheInfo::~SysMemCacheInfo() { delete[] json_; }

void SysMemCacheInfo::generate() {
    json_ = new char[64];
    JsonWriter w(json_, 64);
    KConversion conv;
    char val[16];

    LabStats s = core.blockManager.cacheStats();

    w.beginObject();
    conv.IntToStrChar(MAX_BLOCK_CACHE, val);
    w.string("entries", val);
    conv.IntToStrChar((int) s.slotsUsed, val);
    w.string("used", val);
    conv.IntToStrChar((int) s.pagesReserved, val);
    w.string("pages", val);
    w.endObject();

    length_    = w.length();
    generated_ = true;
}

int SysMemCacheInfo::read(void* buffer, u32 size) {
    if (!generated_) generate();
    u32 remain = length_ - offset_;
    if (!remain) return 0;
    u32 n = remain < size ? remain : size;
    char* dst = (char*) buffer;
    for (u32 i = 0; i < n; i++) dst[i] = json_[offset_ + i];
    offset_ += n;
    return (int) n;
}

int SysMemCacheInfo::getSize() {
    if (!generated_) generate();
    return (int) length_;
}
