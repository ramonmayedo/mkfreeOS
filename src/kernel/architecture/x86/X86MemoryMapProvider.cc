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

#include "X86MemoryMapProvider.h"

//Formato E820 nativo — 20 bytes por entry.
struct E820Entry {
    u64 base;
    u64 length;
    u32 type;   //1=Usable, 2=Reserved, 3=AcpiReclaimable, 4=AcpiNvs, 5=BadMemory
} __attribute__((packed));

//Buffer capturado por soloader.asm en real mode via INT 0x15 EAX=0xE820.
//Layout: [0x2000: u32 count] [0x2004: E820Entry[count]].
#define E820_BUFFER_ADDR   0x2000

bool X86MemoryMapProvider::getMemoryMap(PhysicalMemoryRegion* out, u32 maxEntries, u32* countOut) {
    u32 count = *(volatile u32*) E820_BUFFER_ADDR;
    //Sanity: count razonable. QEMU tipicamente entrega 5-10 entries.
    //>200 significa que el buffer fue sobrescrito o BIOS no llamo E820.
    if (count == 0 || count > 200) {
        if (countOut) *countOut = 0;
        return false;
    }

    E820Entry* entries = (E820Entry*) (E820_BUFFER_ADDR + 4);
    u32 n = count < maxEntries ? count : maxEntries;
    for (u32 i = 0; i < n; i++) {
        out[i].base   = entries[i].base;
        out[i].length = entries[i].length;
        switch (entries[i].type) {
            case 1: out[i].type = MemoryRegionType::Usable;          break;
            case 2: out[i].type = MemoryRegionType::Reserved;        break;
            case 3: out[i].type = MemoryRegionType::AcpiReclaimable; break;
            case 4: out[i].type = MemoryRegionType::AcpiNvs;         break;
            case 5: out[i].type = MemoryRegionType::BadMemory;       break;
            default: out[i].type = MemoryRegionType::Unknown;        break;
        }
    }
    if (countOut) *countOut = n;
    return true;
}
