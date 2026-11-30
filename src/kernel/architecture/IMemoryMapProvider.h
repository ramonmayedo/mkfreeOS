/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

#ifndef IMEMORYMAPPROVIDER_H
#define IMEMORYMAPPROVIDER_H

#include "../defines/types.h"

//Clasificacion arch-neutral de regiones fisicas. Cada arquitectura traduce
//su formato nativo (E820 en x86, Device Tree en ARM, UEFI memory map, etc.)
//a estos tipos comunes. Consumidores del core (PhysicalMemoryMap, allocator)
//solo ven este enum — nunca formatos nativos.
enum class MemoryRegionType {
    Usable,           //RAM libre — se incorpora al allocator
    Reserved,         //BIOS/firmware/hardware, no tocar
    AcpiReclaimable,  //ACPI tables — reclamable como Usable tras parsearlas
    AcpiNvs,          //ACPI NVS — no reclamable
    Mmio,             //Memory-mapped IO (framebuffer, PCI BARs, LAPIC/IOAPIC)
    BadMemory,        //RAM defectuosa reportada por firmware
    Unknown           //Tipo nativo no traducido (defensivo)
};

//Nota: NO usar `MemoryRegion` — colisiona con core/memory/MemoryRegion.h
//(regiones VIRTUALES de proceso). Este struct describe una region FISICA.
struct PhysicalMemoryRegion {
    u64 base;
    u64 length;
    MemoryRegionType type;
};

//Proveedor de memory map — implementacion arch-especifica. En x86 lee la
//tabla E820 capturada por el bootloader (soloader.asm). En otras arquitecturas
//leera Device Tree, UEFI memory services, etc.
class IMemoryMapProvider {
public:
    virtual ~IMemoryMapProvider() {}
    //Rellena `out[0..min(count, maxEntries)-1]` y escribe el count real en
    //*countOut. Retorna false si no hay memory map disponible (bootloader
    //no lo capturo, hipervisor sin soporte, etc.).
    virtual bool getMemoryMap(PhysicalMemoryRegion* out, u32 maxEntries, u32* countOut) = 0;
};

#endif
