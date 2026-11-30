#ifndef LAPIC64_H
#define LAPIC64_H
#include "../../defines/types.h"
#include "../intel/includes/ApicTypes.h"
#include "includes/CpuTypes.h"

//Datos que el trampolin AP (bootCPUs.asm x64) espera en 0x1000+492.
//Layout exacto (packed) debe coincidir con el data area del ASM:
//  KGDT64: DW limit, DD base (6 bytes, formato lgdt32-compatible)
//  DW pad
//  DQ stackCpu
//  DD pml4Phys, DD pad2
//  DQ bootCpusCode
//  DW magic
struct PtrBootCpusData64 {
    u16 gdtrLimit;    //limite del GDT (6 bytes = lgdt32 lo)
    u32 gdtrBase;     //base del GDT (32-bit — kernel < 4GB)
    u16 pad;
    u64 stackCpu;     //pila kernel de este AP
    u32 pml4Phys;     //direccion fisica del PML4
    u32 pad2;
    u64 bootCpusCode; //puntero a c_bootCpus
    u16 magic;        //AP escribe 0x0507 al terminar
} __attribute__((packed));

class Lapic {
public:
    Lapic();
    int  initialized();
    void initializeAp();
    u32  getapicMemoryBase();
    void setapicMemoryBase(u32 base);
    u32  readApic(u32 index);
    void writeApic(u32 index, u32 value);
    int  getLapicId();
    void eoi();
    void sendIpi(u32 targetLapicId, u8 vector);
    bool initializedCPUs(Cpus *cpu);
private:
    void delayus(u32 delay);
    void initTimer(u32 hz);
    volatile u8        *apicMemoryBase;
    volatile PtrIoApic *ptrIoApic;
};

#endif
