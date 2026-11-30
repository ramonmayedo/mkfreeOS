#ifndef X86_CPU_H
#define X86_CPU_H

#include "../IArchCPU.h"

//Impl consolidada de IArchCPU para x86.
//Absorbe lo que antes vivia disperso en X86Thread, CX86ContextSwitch,
//CX86ThreadFactory — todos eran singletons por arch, no valia la pena
//tenerlos como clases separadas.
class X86Cpu : public IArchCPU {
public:
    void idle() override;
    void setKernelStack(u64 stack) override;
    void switchContext(u64* oldStack, u64 newStack) override;
    IArchThreadContext* createUserContext(u64 entryPoint, u64 userStack) override;
    IArchThreadContext* createKernelContext(u64 entryPoint, u64 arg) override;
    void reset() override;
    void shutDown() override;
    void initialize() override;
    void initializeTimer() override;
    void initializeSMP() override;
    void initializeCPUs() override;
    const char* getVendor() override;
    ICpuDevice* getDevice() override;
    void startKernel() override;
    u32 backtrace(BacktraceFrame* out, u32 maxDepth) override;
    u32 currentCpuId() override;
    u32 cpuCount() override;
    void sendReschedIpi(u32 targetCpuId) override;
};

#endif
