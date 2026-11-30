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

#ifndef IARCHEVENTHANDLER_H
#define IARCHEVENTHANDLER_H

#include "../defines/types.h"

enum ExceptionType {
    EX_DIVIDE_ERROR,
    EX_DEBUG,
    EX_NMI,
    EX_BREAKPOINT,
    EX_INVALID_OPCODE,
    EX_GENERAL_PROTECTION,
    EX_STACK_FAULT,
    EX_PAGE_FAULT
};

class IArchEventHandler {
public:
    //Fase 9: agregado `eip` (userspace EIP donde ocurrio el fault). Permite
    //loggear la direccion del crash para decodificar con addr2line contra
    //el ELF del proceso muerto.
    virtual bool onPageFault(void* addr, u32 errorCode, u32 eip) = 0;
    virtual void onException(ExceptionType type, u32 errorCode) = 0;
    virtual void saveCurrentContext(void* frame) = 0;
    virtual u32  onSyscall(u32 cmd, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) = 0;
    virtual ~IArchEventHandler() {}
};

#endif
