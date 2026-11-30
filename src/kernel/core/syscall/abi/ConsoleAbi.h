#ifndef CONSOLEABI_H
#define CONSOLEABI_H

//SYNC WITH: src/library/code/conio.cc — los valores CONSOLE_* se duplican
//en userspace porque este header es privado del kernel.
//Subcomandos ioctl del dispositivo console (por-handle, POSIX-style).
enum commandConsole {
    CONSOLE_LOCK       = 1,
    CONSOLE_UNLOCK     = 2,
    CONSOLE_COLOR      = 10,   //arg = fg (int)
    CONSOLE_BGCOLOR    = 11,   //arg = bg (int)
    CONSOLE_TEXTATTR   = 12,   //arg = attr byte: fg = arg & 0xF, bg = (arg >> 4) & 0xF
    CONSOLE_GOTOXY     = 20,   //arg = (x << 16) | y   (relativo a la ventana activa)
    CONSOLE_WHEREX     = 21,   //arg ignorado, retorna x relativo a ventana
    CONSOLE_WHEREY     = 22,
    CONSOLE_CLEAR      = 30,
    CONSOLE_CLREOL     = 31,
    CONSOLE_DELLINE    = 32,
    CONSOLE_INSLINE    = 33,
    CONSOLE_CURSORTYPE = 40,   //arg = 0 (oculto) | 1 (normal) | 2 (bloque)
    CONSOLE_WINDOW     = 50,   //arg = puntero a SwindowRect
};

//Rectangulo de ventana activa (coord absolutas 0-based, inclusivas).
struct SwindowRect {
    unsigned int left;
    unsigned int top;
    unsigned int right;
    unsigned int bottom;
};

#endif
