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

#include "Console.h"
#include "../../syscall/abi/ConsoleAbi.h"
#include "../../score.h"

extern KernelCore core;
extern u8         lucidaConsoleFont;   //drivers/video/fonts/lucidaconsole.asm

Console::Console() : video(0) {}

void Console::initialize() {
    mutex.initialize();
    //Cachear el video primario aqui — kernel.cc invoca esta initialize()
    //despues de que los devices de video hayan llegado por el bus (via
    //enumerateVideoDevices/enumerateProbes), asi que getPrimary() ya
    //devuelve un device valido. Cero re-lookup en cada append().
    video = core.videoManager.getPrimary();
    core.textConsoleRenderer.setFont(&lucidaConsoleFont);
}

void Console::lock()   { mutex.lock(); }
void Console::unlock() { mutex.unlock(); }

void Console::append(const char* data, u32 size) {
    mutex.lock();
    TextConsoleRenderer& r = core.textConsoleRenderer;
    for (u32 i = 0; i < size; i++)
        r.putc(video, data[i], r.getFg(), r.getBg());
    mutex.unlock();
}

void Console::putC(char c) {
    if (!video) return;
    TextConsoleRenderer& r = core.textConsoleRenderer;
    r.putc(video, c, r.getFg(), r.getBg());
}

int Console::command(int acommand, int parameter1, int parameter2) {
    (void) parameter2;   //ConsoleObject::ioctl solo pasa un arg; p2 no se usa.
    TextConsoleRenderer& r = core.textConsoleRenderer;
    switch (acommand) {
        case CONSOLE_LOCK:      lock();   return 0;
        case CONSOLE_UNLOCK:    unlock(); return 0;

        case CONSOLE_COLOR:     r.setFg((u32) parameter1); return 0;
        case CONSOLE_BGCOLOR:   r.setBg((u32) parameter1); return 0;
        case CONSOLE_TEXTATTR:  r.setColor((u32) (parameter1 & 0xF),
                                           (u32) ((parameter1 >> 4) & 0xF));
                                return 0;

        case CONSOLE_GOTOXY:    r.gotoXY((u32) ((parameter1 >> 16) & 0xFFFF),
                                         (u32) (parameter1 & 0xFFFF));
                                return 0;
        case CONSOLE_WHEREX:    return (int) r.getX();
        case CONSOLE_WHEREY:    return (int) r.getY();

        case CONSOLE_CLEAR:     r.clearWindow(video); return 0;
        case CONSOLE_CLREOL:    r.clearEOL   (video); return 0;
        case CONSOLE_DELLINE:   r.delLine    (video); return 0;
        case CONSOLE_INSLINE:   r.insLine    (video); return 0;

        case CONSOLE_CURSORTYPE: r.setCursorType((u8) parameter1); return 0;

        case CONSOLE_WINDOW: {
            SwindowRect* rect = (SwindowRect*) (unsigned int) parameter1;
            if (!rect) return -1;
            r.setWindow(video, rect->left, rect->top, rect->right, rect->bottom);
            return 0;
        }

        default: return 0;
    }
}
