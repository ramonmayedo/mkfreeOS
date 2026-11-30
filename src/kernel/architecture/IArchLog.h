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

#ifndef IARCHLOG_H
#define IARCHLOG_H

//Interfaz de log para modulos de arquitectura. Definida aqui (capa neutral)
//para que core/ no dependa de architecture/x86/. El kernel inyecta la
//implementacion concreta (Log) en X86Components::log durante el arranque.
class IArchLog {
public:
    virtual void printf(const char* fmt, ...) = 0;
    virtual void kernelStop(const char* msg) = 0;
    virtual ~IArchLog() {}
};
#endif
