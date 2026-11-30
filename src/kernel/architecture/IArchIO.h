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

#ifndef IARCHIO_H
#define IARCHIO_H

#include "../defines/types.h"

class IArchIO {
public:
    virtual void write8 (u32 addr, u8  value) = 0;
    virtual void write16(u32 addr, u16 value) = 0;
    virtual void write32(u32 addr, u32 value) = 0;
    virtual u8   read8  (u32 addr) = 0;
    virtual u16  read16 (u32 addr) = 0;
    virtual u32  read32 (u32 addr) = 0;
    virtual void readWords (u32 port, u16* buf,       u32 count) = 0;
    virtual void writeWords(u32 port, const u16* buf, u32 count) = 0;
    virtual ~IArchIO() {}
};

#endif
