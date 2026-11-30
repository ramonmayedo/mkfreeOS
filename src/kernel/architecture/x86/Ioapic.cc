#include "Ioapic.h"
#include "X86Components.h"
#include "IrqVectors.h"
#include "../../core/memory/VirtualMemory.h"   //virtualMemory* global

extern X86Components x86;

Ioapic::Ioapic() {
}

void Ioapic::initialized(u32 address) {
    apicBase =  address;
    virtualMemory->map(nullptr, (u8*)apicBase, (u8*)apicBase, WM_PG_CACHE_DISABLED);
    ptrApicBase = (IoapicRegisters*)apicBase;
    int i, id, maxintr;
    maxintr = (read(IOAPIC_REG_VER) >> 16) & 0xFF;
    id = read(IOAPIC_REG_ID) >> 24;

    // Marcar todas las interrupciones activadas por el borde, activo alto, deshabilitado,
    // y no enrutado a ninguna CPU.
    for (i = 0; i < maxintr; i++) {
        write(IOAPIC_REG_TABLE + 2 * i, IOAPIC_INT_DISABLED | (0x20 + i));
        write(IOAPIC_REG_TABLE + 2 * i + 1, 0);
    }
    if (x86.log) x86.log->printf("IO APIC Inicializado.../n");
    //Timer del PIT deshabilitado: ahora usamos el LAPIC timer (vector 0x30)
    //enabledInterrupt(0, 0);   //Timer PIT (obsoleto tras migracion a LAPIC)
    enabledInterrupt(X86_IRQ_LINE_KEYBOARD, 0);    //Keyboard PS2
    enabledInterrupt(X86_IRQ_LINE_MOUSE,    0);    //Mouse PS2
    enabledInterrupt(X86_IRQ_LINE_DISK_0,   0);    //Primary IDE/SATA
    enabledInterrupt(X86_IRQ_LINE_DISK_1,   0);    //Secondary IDE/SATA
}

u32 Ioapic::read(u32 reg) {
    *(volatile u32*)&ptrApicBase->reg = reg;
    return *(volatile u32*)&ptrApicBase->value;
}

void Ioapic::write(u32 reg, u32 value) {
    *(volatile u32*)&ptrApicBase->reg = reg;
    *(volatile u32*)&ptrApicBase->value = value;
}

void Ioapic::enabledInterrupt(u32 idIrq, u32 cpu) {
    // Marcar interrupción activada por borde, activa alta,
    // habilitado y enrutado al cpunum dado,
    // que resulta ser la APIC ID de esa CPU.
    write(IOAPIC_REG_TABLE + 2 * idIrq, 0x20 + idIrq);
    write(IOAPIC_REG_TABLE + 2 * idIrq + 1, cpu << 24);
}
