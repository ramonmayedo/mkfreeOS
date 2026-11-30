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

#ifndef VIRTUALMEMORYTYPES_H
#define VIRTUALMEMORYTYPES_H

#include "../../../defines/types.h"
#include "../../../core/memory/VmConstants.h"

//-----x86 PTE/PDE flags (hardware bits)----------------------
#define WM_PG_PRESENT          0x00000001
#define WM_PG_WRITE            0x00000002
#define WM_PG_USER             0x00000004
#define WM_PG_4MB              0x00000080
#define WM_PG_CACHE_DISABLED   0x00000010

#endif
