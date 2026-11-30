#ifndef ICONSOLE_H
#define ICONSOLE_H
#include "../../../defines/types.h"

//Contrato del dispositivo console de texto. Publicado en el bus con
//IID_CONSOLE_TEXT (ver deviceids.h). Un IDevice que implementa IConsole
//puede ser abierto por path "a/console" y devuelve un ConsoleObject.
class IConsole {
public:
    virtual ~IConsole() {}
    //Escribe size bytes a la console. La impl serializa concurrencia interna.
    //Retorna bytes escritos (== size) o <0 en error.
    virtual int write  (const char* data, u32 size)         = 0;
    //ioctl surface. cmd es uno de commandConsole (CONSOLE_*).
    virtual int command(int cmd, int p1, int p2)            = 0;
};

#endif
