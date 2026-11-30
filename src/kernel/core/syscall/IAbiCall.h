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

#ifndef IABICALL_H
#define IABICALL_H

#include "SyscallContext.h"

//Frontera syscall ABI usuario-kernel. Todo subsistema accesible desde
//userspace implementa esta interfaz; SystemCall despacha a traves de ella.
class IAbiCall {
public:
    virtual ~IAbiCall() = default;
    virtual int call(SyscallContext *ctx, int acommand, int p1, int p2, int p3, int p4) = 0;
};

#endif
