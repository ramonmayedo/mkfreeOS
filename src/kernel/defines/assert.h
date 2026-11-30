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

#ifndef KERNEL_ASSERT_H
#define KERNEL_ASSERT_H

//KASSERT — validación de invariantes kernel-side. Falla → kernelStop con
//log del file/line/expresión. Fundamental para detectar races e inconsistencias
//bajo la concurrencia real que traerá el kernel preemptible + SMP.
//
//Uso:
//    KASSERT(ptr != 0);
//    KASSERT(index < arraySize);
//    KASSERT_MSG(state == VALID, "corrupt state after unlock");
//
//En debug builds, ejecuta el chequeo. En release builds (KERNEL_ASSERTS_OFF
//definido), compila a no-op — cero coste runtime en producción.
//
//Diseño intencional: KASSERT NO usa el sistema de exceptions (no hay en el
//kernel freestanding). Delega a `kernelAssertFail()` (definido en assert.cc)
//para no arrastrar score.h/KernelCore desde este header — importante porque
//KASSERT se usa desde templates (IntrusiveList, ...), y los nombres no-
//dependientes del template body deben resolverse en el punto de definición.

//Handler de fallo. `msg` puede ser 0 (KASSERT sin mensaje).
void kernelAssertFail(const char* file, int line, const char* expr, const char* msg);

#ifdef KERNEL_ASSERTS_OFF
    #define KASSERT(cond)             ((void) 0)
    #define KASSERT_MSG(cond, msg)    ((void) 0)
#else
    #define KASSERT(cond) do {                                            \
        if (!(cond)) ::kernelAssertFail(__FILE__, __LINE__, #cond, 0);    \
    } while (0)

    #define KASSERT_MSG(cond, msg) do {                                   \
        if (!(cond)) ::kernelAssertFail(__FILE__, __LINE__, #cond, msg);  \
    } while (0)
#endif

#endif
