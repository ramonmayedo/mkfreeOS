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

//Superficie DOS-style (Turbo C conio). Ruta general: ioctl(1, CONSOLE_*, arg)
//sobre stdout hacia el device console del kernel. La entrada de teclado va por
///dev/input/keyboard0 (mismo path que ya usa el windowserver).

#include "../includes/conio.h"
#include "../includes/syscall.h"
#include "../includes/sys/ioctl.h"
#include "../includes/sys/types.h"
#include "../includes/unistd.h"
#include "../includes/fcntl.h"
#include "../includes/stdio.h"

//SYNC con src/kernel/core/syscall/abi/ConsoleAbi.h. Este header es privado del
//kernel; duplicamos los valores aqui para no exponer el ABI interno al userspace.
enum commandConsole {
    CONSOLE_LOCK       = 1,
    CONSOLE_UNLOCK     = 2,
    CONSOLE_COLOR      = 10,
    CONSOLE_BGCOLOR    = 11,
    CONSOLE_TEXTATTR   = 12,
    CONSOLE_GOTOXY     = 20,
    CONSOLE_WHEREX     = 21,
    CONSOLE_WHEREY     = 22,
    CONSOLE_CLEAR      = 30,
    CONSOLE_CLREOL     = 31,
    CONSOLE_DELLINE    = 32,
    CONSOLE_INSLINE    = 33,
    CONSOLE_CURSORTYPE = 40,
    CONSOLE_WINDOW     = 50
};

//Layout identico a SwindowRect del kernel.
struct SwindowRect { unsigned int left, top, right, bottom; };

//stdout — fd 1 es garantia del runtime (cprogram.h: stdout = fdopen(1,"w")).
static const int CONSOLE_FD = 1;

//---- Cursor -------------------------------------------------------------
void gotoxy(int x, int y) {
    unsigned int packed = ((unsigned int) x << 16) | ((unsigned int) y & 0xFFFF);
    ioctl(CONSOLE_FD, CONSOLE_GOTOXY, (void*) (uintptr_t) packed);
}

int wherex() { return ioctl(CONSOLE_FD, CONSOLE_WHEREX, 0); }
int wherey() { return ioctl(CONSOLE_FD, CONSOLE_WHEREY, 0); }

//---- Pantalla -----------------------------------------------------------
void clrscr () { ioctl(CONSOLE_FD, CONSOLE_CLEAR,   0); }
void clreol () { ioctl(CONSOLE_FD, CONSOLE_CLREOL,  0); }
void delline() { ioctl(CONSOLE_FD, CONSOLE_DELLINE, 0); }
void insline() { ioctl(CONSOLE_FD, CONSOLE_INSLINE, 0); }

//---- Colores ------------------------------------------------------------
void textcolor     (int color) { ioctl(CONSOLE_FD, CONSOLE_COLOR,    (void*) (uintptr_t) color); }
void textbackground(int color) { ioctl(CONSOLE_FD, CONSOLE_BGCOLOR,  (void*) (uintptr_t) color); }
void textattr      (int attr)  { ioctl(CONSOLE_FD, CONSOLE_TEXTATTR, (void*) (uintptr_t) attr);  }

//---- Cursor visible -----------------------------------------------------
void _setcursortype(int type) {
    ioctl(CONSOLE_FD, CONSOLE_CURSORTYPE, (void*) (uintptr_t) type);
}

//---- Ventana de texto ---------------------------------------------------
void window(int left, int top, int right, int bottom) {
    SwindowRect r = { (unsigned int) left, (unsigned int) top,
                      (unsigned int) right, (unsigned int) bottom };
    ioctl(CONSOLE_FD, CONSOLE_WINDOW, &r);
}

//---- Entrada ------------------------------------------------------------
//Dos fds: uno bloqueante (getch), uno no-bloqueante (kbhit). Comparten cola
//interna en el kernel (InputManager filtra por deviceId), por lo que un byte
//consumido por kbhit no lo verá getch — usamos el buffer peek para pasarlo.
static int  kbdFdBlock = -1;   //O_RDONLY
static int  kbdFdNB    = -1;   //O_RDONLY | O_NONBLOCK
static int  kbdPeekVal = 0;
static int  kbdPeekHas = 0;

static void ensureKbdFds() {
    if (kbdFdBlock < 0) kbdFdBlock = open("dev/input/keyboard0", O_RDONLY);
    if (kbdFdNB    < 0) kbdFdNB    = open("dev/input/keyboard0", O_RDONLY | O_NONBLOCK);
}

int getch(void) {
    ensureKbdFds();
    if (kbdPeekHas) { kbdPeekHas = 0; return kbdPeekVal; }
    unsigned char c = 0;
    while (read(kbdFdBlock, &c, 1) != 1) { /*retry — read solo devuelve <1 en error transitorio*/ }
    return (int) c;
}

int getche(void) {
    int c = getch();
    putchar(c);
    return c;
}

int kbhit(void) {
    ensureKbdFds();
    if (kbdPeekHas) return 1;
    unsigned char c = 0;
    if (read(kbdFdNB, &c, 1) == 1) {
        kbdPeekVal = (int) c;
        kbdPeekHas = 1;
        return 1;
    }
    return 0;
}

//---- Diagnostico (mkfree-specific) --------------------------------------
void klog(const char *msg, int val) {
    sysCall_2(sysLog, (unsigned int) msg, (unsigned int) val);
}
