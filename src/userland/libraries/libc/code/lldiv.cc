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

//lldiv en su propio TU para aislar la dependencia de libgcc int64 (__divdi3
///__moddi3). Como este .o no llama a nadie mas y nadie de la libc lo llama,
//el linker no lo trae desde library.lib salvo que un caller externo lo use.
//Si el kernel algun dia migra a x64 con libgcc disponible, ya no habra
//problema y puede volver a stdlib.cc.
#include "../includes/stdlib.h"

lldiv_t lldiv(long long numer, long long denom) {
    lldiv_t r;
    r.quot = numer / denom;
    r.rem  = numer % denom;
    return r;
}
