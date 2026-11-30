#include "ProcGlobalInfo.h"
#include "../../libs/json/JsonWriter.h"
#include "../../libs/string/kconversion.h"
#include "../score.h"

extern KernelCore core;

ProcGlobalInfo::~ProcGlobalInfo() { delete[] json_; }

void ProcGlobalInfo::generate() {
    json_ = new char[128];
    JsonWriter w(json_, 128);
    KConversion conv;
    char val[16];

    w.beginObject();
    conv.IntToStrChar(core.adminProcess.processTable()->count(), val);
    w.string("processes", val);
    conv.IntToStrChar(core.adminProcess.getThreadManager()->count(), val);
    w.string("threads", val);
    conv.IntToStrChar((int)(u32) core.adminProcess.totalTicks(), val);
    w.string("ticks", val);
    w.endObject();

    length_    = w.length();
    generated_ = true;
}

int ProcGlobalInfo::read(void* buffer, u32 size) {
    if (!generated_) generate();
    u32 remain = length_ - offset_;
    if (!remain) return 0;
    u32 n = remain < size ? remain : size;
    char* dst = (char*) buffer;
    for (u32 i = 0; i < n; i++) dst[i] = json_[offset_ + i];
    offset_ += n;
    return (int) n;
}

int ProcGlobalInfo::getSize() {
    if (!generated_) generate();
    return (int) length_;
}
