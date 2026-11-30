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

#ifndef CONSOLE_H
#define CONSOLE_H
#include "../../sync/Mutex.h"
//#include "../../KPrintf.h"   // → mismo directorio
#include "KPrintf.h"

class IVideoDevice;

#define CAR_JMPLINE       0x0A
#define CAR_RETCURSOR     0x0D
#define CAR_ATTRIBUTE     0x07
#define CAR_BACKSPACE     0x08

//Console del sistema — antes Cpioscreen (paso intermedio CTerminal renombrado).
//Serializa escrituras a pantalla via Mutex propio. append(data,size) es el
//punto unico de salida hacia el framebuffer para stdout de userspace (via
//StdOutputStream).
//
//Naming: "Console" = physical I/O device (Linux /dev/console). "Terminal" queda
//libre para cuando exista una capa real de PTY/session/line-discipline.
//
//command() se mantiene enganchado a sysConsole para preservar la semantica
//de blockDisplay/unblockDisplay (via cmcLock/cmcUnlock). Los aux Color/GotoXY/
//WhereX/Y ya viven en Cgraphics (Fase 4b) pero se mantienen aqui como
//fachada por si algun caller antiguo aparece.
class Console : public KPrintf {
public:
    Console();
    void initialize();

    //Serializacion — reserva la console para el thread llamador.
    void lock();
    void unlock();

    //Escribe size bytes al framebuffer. Adquiere y libera el mutex interno —
    //safe para llamar sin lock previo (la console gestiona su propia serializacion).
    void append(const char* data, u32 size);

    //Fachada legacy — dispatch de sysConsole. Delega a lock/unlock y a graphics.
    int  command(int acommand, int parameter1, int parameter2);

protected:
    void putC(char c) override;

private:
    Mutex        mutex;
    IVideoDevice* video;   //cacheado en initialize() — desacopla append() del video manager
};

#endif
