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

#include "KPrintf.h"
#include "../../score.h"

extern KernelCore core;

void KPrintf::printf(const char *string, ...) {
    va_list args;
    va_start(args, string);
    printk(string, args);
    va_end(args);
}

void KPrintf::printk(const char *string, va_list args) {
    if (string == 0x0) return;
    const char *ptrCar = string;
    char buffer[14];
    char car = *(ptrCar++);

    while (car != 0x0) {
        switch (car) {
            case '/':
            {
                if (*ptrCar == 'n' || *ptrCar == 'N') {
                    ptrCar++;
                    putC(0x0A);
                    break;
                }
                putC('/');
                break;
            }
            case '%':
            {
                car = *(ptrCar++);
                if (car == 'i' || car == 's' || car == 'c' || car == 'h') {
                    if (car == 'i') {
                        core.conversion.IntToStrChar(va_arg(args, int), buffer);
                        printf(buffer);
                    } else if (car == 'h') {
                        core.conversion.IntToHexChar(va_arg(args, int), buffer, 8);
                        printf(buffer);
                    } else if (car == 's')
                        printf((char*) va_arg(args, int));
                    else if (car == 'c')
                        putC((char) va_arg(args, int));
                    break;
                }
                putC('%');
                break;
            }
            default:
            {
                putC(car);
                break;
            }
        }
        car = *(ptrCar++);
    }
}
