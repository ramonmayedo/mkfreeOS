#pragma once
#include "../../contracts/devices/ICpuCore.h"
#include "X86Thread.h"
#include "includes/CpuTypes.h"

class X86Core : public ICpuCore {
public:
    X86Core() : slot_(nullptr), id_(0) {}

    void init(Cpus* slot, u32 id, u32 lapicId, bool isBsp) {
        slot_ = slot; id_ = id;
        thread_.init(slot, lapicId, isBsp, this);
    }

    u32         id()          override { return id_; }
    CpuCoreType type()        override { return CPU_CORE_PERFORMANCE; }
    u64         frequencyHz() override { return 0; }
    u32         threadCount() override { return 1; }
    ICpuThread* getThread(u32 index) override { return index == 0 ? &thread_ : nullptr; }
    bool        online()      override { return slot_ && slot_->initialized; }
    u32         l1CacheSize() override { return 0; }
    u32         l2CacheSize() override { return 0; }
    u32         l3CacheSize() override { return 0; }

private:
    Cpus*     slot_;
    u32        id_;
    X86Thread thread_;
};
