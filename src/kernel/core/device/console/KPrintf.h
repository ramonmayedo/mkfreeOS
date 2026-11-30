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

#ifndef KPRINTF_H
#define KPRINTF_H
#include "../../../defines/types.h"
#include <stdarg.h>

//Base comun para Log y Console — printf/printk implementados una sola vez.
//Las subclases implementan putC() para dirigir la salida a su destino.
class KPrintf {
public:
    void printf(const char *string, ...);
protected:
    void printk(const char *string, va_list args);
    virtual void putC(char c) = 0;
};

#endif
