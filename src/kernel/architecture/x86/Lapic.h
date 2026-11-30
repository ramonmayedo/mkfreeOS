#ifndef LAPIC_H
#define LAPIC_H
#include "../../defines/types.h"
#include "../intel/includes/ApicTypes.h"
#include "includes/CpuTypes.h"

struct PtrBootCpusData {
    Gdtr kgdt;
    u32 stackCpu;
    u32 directoryPages;
    u32 bootCpusCode;
    u16 bootCPUmagicNumber;
} __attribute__((packed));

class Lapic {
public:
    Lapic();
    int initialized();
    //Fase 3a-2b: init per-CPU del LAPIC local del AP. NO mapea MMIO ni
    //registra handler spurious (BSP ya lo hizo global). SI enable local,
    //LINT masks, TPR y arranca timer local. Cada AP debe llamarlo desde
    //c_bootCpus antes de entrar al scheduler para poder recibir IRQs.
    void initializeAp();
    u32 getapicMemoryBase();
    void setapicMemoryBase(u32 base);
    u32 readApic(u32 index);
    void writeApic(u32 index, u32 value);
    int getLapicId();
    void eoi();
    //Envia un IPI Fixed a targetLapicId con el vector indicado. Blocking hasta
    //que DELIVS=0 (delivery status limpio, spec Intel Vol.3 10.6.1).
    void sendIpi(u32 targetLapicId, u8 vector);
    bool initializedCPUs(Cpus *cpu);
private:
    void delayus(u32 delay);
    void initTimer(u32 hz);   //Calibra y arranca el LAPIC timer en modo periodico a hz Hz
    volatile u8 *apicMemoryBase;
    volatile PtrIoApic *ptrIoApic;
};

#endif

