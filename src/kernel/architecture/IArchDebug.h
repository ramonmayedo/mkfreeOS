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

#ifndef I_ARCH_DEBUG_H
#define I_ARCH_DEBUG_H

#include "../defines/types.h"

//Snapshot arch-neutral de registros de CPU. Los slots de `registers[]` son
//arch-especificos (x86: EAX/EBX/ECX/EDX/ESI/EDI/EBP/CR0/CR2/CR3 en indices 0-9).
struct RegisterDump {
    u64 ip;
    u64 sp;
    u64 flags;
    u64 registers[16];
};

//Interface arch-especifica para introspeccion de estado CPU. Usada por el
//panic path en core (Log::kernelStop) para hacer register dump sin necesidad
//de conocer detalles arch. Otras herramientas de debug pueden reutilizar.
class IArchDebug {
public:
    virtual ~IArchDebug() {}

    //Captura el estado actual de registros de la CPU llamante en `dump`.
    //Los slots no usados por la arch se rellenan con 0.
    virtual void captureRegisters(RegisterDump& dump) = 0;
};

#endif
