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

#ifndef MEMORY_MAP_PROVIDER_H
#define MEMORY_MAP_PROVIDER_H

#include "../IMemoryMapProvider.h"

//Impl Intel — lee la tabla E820 capturada por soloader.asm (INT 0x15 EAX=0xE820)
//en el buffer 0x2000 antes del switch a modo protegido.
//Layout: [0x2000: u32 count] [0x2004: E820Entry[]] cada entry 20 bytes.
//Válido para x86 y x64: el bootloader siempre deja el buffer en esa dirección física.
class MemoryMapProvider : public IMemoryMapProvider {
public:
    bool getMemoryMap(PhysicalMemoryRegion* out, u32 maxEntries, u32* countOut) override;
};

#endif
