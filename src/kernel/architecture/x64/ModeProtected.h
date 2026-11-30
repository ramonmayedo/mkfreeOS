#ifndef MODEPROTECTED64_H
#define MODEPROTECTED64_H

#include "includes/CpuTypes.h"
#include "includes/LongModeTypes.h"

class ModeProtected {
public:
    ModeProtected();
    void initGdtDescriptor(u64 base, u32 limit, u8 access, u8 gran, GdtDescriptor64 *d);
    void initTssDescriptor(u64 base, TssDescriptor64 *d);
    void initIdtDescriptor(u16 selector, u64 offset, u8 typeAttr, IdtDescriptor64 *d);
    void initGdt(Cpus* cpu);
    void initIdt();
    //Cargar IDTR del BSP en el registro IDTR del CPU actual (para APs).
    void loadIdt();
    void initGDTCpus(Cpus* cpu);
private:
    IdtDescriptor64 kidt[MP64_IDTSIZE];
    Idtr64          kidtr;
};

#endif
