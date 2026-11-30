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

#ifndef IO_H
#define IO_H
#include "../../defines/types.h"
#include "../IArchIO.h"
class Io : public IArchIO {
public:
    Io();
    //Legacy API (call-sites existentes) — sin tocar hasta que todos migren
    void outb(u32 addr,u8 value);
    void outw(u32 addr,u16 value);
    void outl(u32 addr,u32 value);
    u8 inb(u32 addr);
    u16 inw(u32 addr);
    u32 inl(u32 addr);
    //IArchIO — nombres arch-neutrales que delegan al legacy
    void write8 (u32 addr, u8  value) override;
    void write16(u32 addr, u16 value) override;
    void write32(u32 addr, u32 value) override;
    u8   read8  (u32 addr) override;
    u16  read16 (u32 addr) override;
    u32  read32 (u32 addr) override;
    void readWords (u32 port, u16* buf,       u32 count) override;
    void writeWords(u32 port, const u16* buf, u32 count) override;
private:

};

#endif

