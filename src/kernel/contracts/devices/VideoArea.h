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

#ifndef VIDEOAREA_H
#define VIDEOAREA_H

//Area de video para copiar/leer bloques entre memoria de usuario y framebuffer.
struct VideoArea {
    int *area;
    int left;
    int top;
    int height;
    int width;
    int trueLeft, trueTop, trueHeight, trueWidth;
};

#endif
