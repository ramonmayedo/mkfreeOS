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

#ifndef LOG_H
#define LOG_H
#include "../../defines/types.h"
#include "../device/console/KPrintf.h"
#include "../../architecture/IArchLog.h"
#include "../sync/Spinlock.h"   //SpinlockIrq — serializa debugcon writes cross-CPU

//Canal de log al puerto 0xE9 (Bochs port_e9_hack / QEMU -debugcon).
//Cada byte sale directo al log del emulador — bajo overhead, no toca video.
//Bajo SMP, dos CPUs escribiendo a la vez interleaven a nivel de byte
//(observado: "[BF] pre storageMana...LAPIC calib" entremezclados).
//_lock envuelve la impresion completa (printf/kernelStop) — putC individual
//sigue sin lock porque se llama bajo el critical section del printf.
class Log : public KPrintf, public IArchLog {
public:
    Log();
    void printf(const char* fmt, ...) override;
    void kernelStop(const char* msg) override;
protected:
    void putC(char c) override;
private:
    SpinlockIrq _lock;
};

#endif
