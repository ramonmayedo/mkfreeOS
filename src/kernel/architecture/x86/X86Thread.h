#pragma once
#include "../../contracts/devices/ICpuThread.h"
#include "includes/CpuTypes.h"

class ICpuCore;

class X86Thread : public ICpuThread {
public:
    X86Thread() : slot_(nullptr), lapicId_(0), isBsp_(false), current_(nullptr), parent_(nullptr) {}

    void init(Cpus* slot, u32 lapicId, bool isBsp, ICpuCore* parent) {
        slot_ = slot; lapicId_ = lapicId; isBsp_ = isBsp; parent_ = parent;
    }

    u32        logicalId()  override { return lapicId_; }
    ICpuCore*  parentCore() override { return parent_; }
    bool       online()     override { return slot_ && slot_->initialized; }
    bool       bootstrap()  override { return isBsp_; }
    void       setCurrent(void* t) override { current_ = t; }
    void*      current()    override { return current_; }
    void       halt()       override { asm volatile("hlt"); }
    void       sendInterrupt(u32 /*vector*/, ICpuThread* /*target*/) override {}  //TODO: LAPIC IPI

private:
    Cpus*    slot_;
    u32       lapicId_;
    bool      isBsp_;
    void*     current_;
    ICpuCore* parent_;
};
