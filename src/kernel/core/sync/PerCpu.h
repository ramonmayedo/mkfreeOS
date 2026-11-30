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

#ifndef PERCPU_H
#define PERCPU_H

#include "../../defines/types.h"
#include "../../architecture/arch.h"

//`arch` es el singleton global definido en cada arch (x86: X86Components.cc).
//Los templates que llaman arch.cpu->currentCpuId() necesitan la declaracion
//visible en el punto de instanciacion.
extern Arch arch;

//Datos por-CPU. Cada CPU ve una instancia propia de T, indexada por
//arch.cpu->currentCpuId(). Elimina la necesidad de locks para estado que
//naturalmente no se comparte (runqueue local, allocator caches, temporal
//buffers, etc.).
//
//MAX_CPUS = 12 matchea el cap del Smp detector (kernel/architecture/x86/Smp.h).
//El array es "denso" por simplicidad — reserva pocos KB por variable per-CPU.
//
//Uso típico:
//    static PerCpu<int> myCounter;
//    myCounter.get()++;           //incrementa el contador de MI CPU
//    myCounter[3];                //acceso explícito al CPU 3 (para stats)
//
//Threading: get() en un CPU dado siempre accede al MISMO slot mientras ese
//CPU no cambie su LAPIC ID (nunca cambia post-boot). Si el thread migra
//entre CPUs, get() puede retornar slots distintos — la migración es lo
//que da la garantía de "no shared" si cada CPU sólo toca su slot.
template<typename T>
class PerCpu {
public:
    static const u32 MAX_CPUS = 12;

    T &get() {
        return _data[arch.cpu->currentCpuId()];
    }

    T &operator[](u32 cpuId) {
        return _data[cpuId];
    }

    const T &operator[](u32 cpuId) const {
        return _data[cpuId];
    }

    u32 size() const { return MAX_CPUS; }

private:
    T _data[MAX_CPUS];
};

#endif
