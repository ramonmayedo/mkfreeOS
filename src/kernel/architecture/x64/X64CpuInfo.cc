#include "X64CpuInfo.h"
#include "X64Components.h"

extern X64Components x64;

X64CpuInfo::X64CpuInfo() {}

void X64CpuInfo::initialized() {
    getCPUId();
    cpus[0].initialized  = true;
    cpus[0].kstack       = 0x9FFF0;
    cpuDevice.owner      = this;
    cpuDevice.createBootstrapCore(&cpus[0], 0);   //BSP: LAPIC ID 0
    x64.modeProtected.initGdt(&cpus[0]);
    asm volatile("fninit");
    //Habilitar FPU: CR0.EM=0, CR0.MP=1 (bit2 clear, bit1 set)
    asm volatile(
        "movq %%cr0, %%rax\n"
        "andl $0xFFFFFFFB, %%eax\n"   //limpiar CR0.EM (bit 2); upper 32 bits CR0 son 0
        "orl  $0x02, %%eax\n"          //setear CR0.MP (bit 1)
        "movq %%rax, %%cr0\n"
        : : : "rax"
    );
    countCpus = 1;
}

void X64CpuInfo::getCPUId() {
    asm volatile("cpuid"
                : "=a"((u32*)cpuVendor[0]), "=b"((u32*)cpuVendor[0]),
                  "=d"((u32*)cpuVendor[1]), "=c"((u32*)cpuVendor[2])
                : "a"(0));
    cpuVendor[12] = 0x0;
    int a, b;
    asm volatile("cpuid"
                : "=a"(a), "=b"(b),
                  "=d"(cpuFeaturesEDX), "=c"(cpuFeaturesECX)
                : "a"(1));
}

u8* X64CpuInfo::getcpuVendor() {
    return (u8*)cpuVendor;
}

void X64CpuInfo::readMSR(u32 &low, u32 &high, u32 msr) {
    asm volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(msr));
}

void X64CpuInfo::writeMSR(u32 low, u32 high, u32 msr) {
    asm volatile("wrmsr" :: "a"(low), "d"(high), "c"(msr));
}

FeaturesECX X64CpuInfo::getcpuFeaturesECX() { return cpuFeaturesECX; }
FeaturesEDX X64CpuInfo::getcpuFeaturesEDX() { return cpuFeaturesEDX; }

Cpus* X64CpuInfo::operator[](int index) {
    if (index >= 10) return &cpus[9];
    return &cpus[index];
}

Cpus* X64CpuInfo::getCpu(int lapicId) {
    for (u32 i = 0; i < countCpus; i++)
        if (cpus[i].entryProcessor && cpus[i].entryProcessor->localApicId == lapicId)
            return &cpus[i];
    return 0;
}

void X64CpuInfo::initializedCpus() {
    int countPro = smp.getcountProcessador();
    if (countPro > 1) {
        for (int i = 1; i < countPro; i++) {
            cpus[countCpus].entryProcessor = smp.getProcessador(i);
            x64.modeProtected.initGDTCpus(&cpus[countCpus]);
            if (x64.intHandler.initializedCPUs(&cpus[countCpus])) {
                cpus[countCpus].initialized = true;
                cpuDevice.addCore(&cpus[countCpus], cpus[countCpus].entryProcessor->localApicId);
                countCpus++;
            }
        }
    }
    cpuDevice.markTopologyComplete();
}
