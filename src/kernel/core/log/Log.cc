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

#include "Log.h"
#include "../../architecture/arch.h"
#include "../../architecture/IArchDebug.h"
#include <stdarg.h>

extern Arch arch;

Log::Log() {}

//Envia un byte al puerto 0xE9 (Bochs port_e9_hack / QEMU -debugcon).
void Log::putC(char c) {
    arch.io->write8(0xE9, (u8) c);
}

void Log::printf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    _lock.lock();
    KPrintf::printk(fmt, args);
    _lock.unlock();
    va_end(args);
}

//Panic path: imprime mensaje + register dump capturado via IArchDebug y
//detiene la CPU con while(1). x86 no imprime — solo captura registros.
//Bajo _lock para que otros CPUs no interleaven el dump.
void Log::kernelStop(const char* msg) {
    _lock.lock();
    KPrintf::printf("*****************KERNEL STOP*****************/n");
    KPrintf::printf("%s", msg);
    if (arch.debug) {
        RegisterDump dump;
        arch.debug->captureRegisters(dump);
        KPrintf::printf("/n---- Register Dump ----/n");
        KPrintf::printf("IP    = %h/n",   (u32) dump.ip);
        KPrintf::printf("SP    = %h/n",   (u32) dump.sp);
        KPrintf::printf("FLAGS = %h/n",   (u32) dump.flags);
        for (int i = 0; i < 10; i++)
            KPrintf::printf("R%i    = %h/n", i, (u32) dump.registers[i]);
    }
    KPrintf::printf("*********************HALT********************/n");
    //No soltamos _lock — otros CPUs quedan bloqueados si intentan printf.
    //Es intencional: durante panic queremos silenciar el resto de la salida.
    while (1);
}
