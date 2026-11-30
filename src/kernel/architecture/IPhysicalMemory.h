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

#ifndef IPHYSICALMEMORY_H
#define IPHYSICALMEMORY_H

#include "../defines/types.h"

class IPhysicalMemory {
public:
    virtual void  initialize(u32 totalPages, u32 reservedPages, u8 *bitmap) = 0;
    virtual void* allocatePage() = 0;
    virtual void  freePage(void *addr) = 0;
    virtual u32   totalPages() = 0;
    virtual u32   usedPages()  = 0;
    virtual ~IPhysicalMemory() {}
};

#endif
