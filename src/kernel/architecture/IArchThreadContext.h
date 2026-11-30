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

#ifndef IARCHTHREADCONTEXT_H
#define IARCHTHREADCONTEXT_H

#include "../defines/types.h"

class IArchThreadContext {
public:
    virtual ~IArchThreadContext() {}

    // Arma el frame de arranque del thread en la kernel stack recibida.
    // Retorna el valor inicial de kesp que switch_context cargara en el
    // primer activation (apunta al tope del frame recien escrito).
    virtual u64 initializeKernelStack(u8* stackBase, u64 stackTop) = 0;

    // Captura el estado del thread desde el frame de IRQ/syscall.
    // frameBase es opaco desde el kernel neutral; cada arch lo interpreta
    // segun su ABI (x86: ebp-relative u32*; ARM64: struct pt_regs*).
    virtual void saveInterruptFrame(void* frameBase) = 0;
};

#endif
