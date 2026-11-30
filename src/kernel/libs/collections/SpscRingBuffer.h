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

#ifndef SPSCRINGBUFFER_H
#define SPSCRINGBUFFER_H

#include "../../defines/types.h"
#include "../../architecture/arch.h"

//`arch` es un singleton global definido en cada arch (x86: X86Components.cc).
//Los templates que llaman `arch.atomic->...` necesitan la declaración visible.
extern Arch arch;

//Single-Producer Single-Consumer ring buffer. Lock-free vía dos atomics
//(head para el producer, tail para el consumer). Uso típico:
//   - Mouse/keyboard IRQ handler → user-space reader thread
//   - IPC pipe (un writer, un reader por peer)
//   - Terminal input/output buffer
//   - Kernel event queue (un dispatcher lee, un source escribe)
//
//Capacity debe ser potencia de 2 (para máscara eficiente sin división).
//No overwrite: push() falla si está lleno. Consumer nunca ve datos parciales.
//
//Threading: seguro para 1 productor + 1 consumidor CONCURRENTES sin lock.
//NO safe para múltiples productores o múltiples consumidores (usar MpmcRingBuffer).
//
//El producer y el consumer pueden estar en distintos CPUs — la sincronización
//es via memory ordering acquire/release (Fase 1.2). En x86 (TSO) los ordering
//constraints son casi gratis; en ARM/RISC-V evita fences innecesarias.
template<class T, u32 Capacity>
class SpscRingBuffer {
    //Fuerza compile-time check: potencia de 2 para máscara sin división.
    //Truco C++03-compatible: template argumento default con static branch.
    typedef char _capacity_must_be_power_of_two[((Capacity & (Capacity - 1)) == 0) ? 1 : -1];

public:
    SpscRingBuffer() : _head(0), _tail(0) {}

    //Producer side: agrega `item` al ring. Retorna false si está lleno.
    bool push(const T &item) {
        u32 head = arch.atomic->load(&_head, moRelaxed);
        u32 tail = arch.atomic->load(&_tail, moAcquire);   //view up-to-date del consumer
        if (head - tail >= Capacity) return false;         //full
        _data[head & (Capacity - 1)] = item;
        arch.atomic->store(&_head, head + 1, moRelease);   //publica el item
        return true;
    }

    //Consumer side: extrae al `out`. Retorna false si vacío.
    bool pop(T &out) {
        u32 tail = arch.atomic->load(&_tail, moRelaxed);
        u32 head = arch.atomic->load(&_head, moAcquire);   //view up-to-date del producer
        if (head == tail) return false;                    //empty
        out = _data[tail & (Capacity - 1)];
        arch.atomic->store(&_tail, tail + 1, moRelease);   //libera el slot
        return true;
    }

    //Aproximaciones (racy en presencia de la otra parte) — útiles para logs
    //o back-pressure heuristics, NO para decisions de correctness.
    u32 size() const {
        u32 h = arch.atomic->load(&_head, moRelaxed);
        u32 t = arch.atomic->load(&_tail, moRelaxed);
        return h - t;
    }
    bool empty() const { return size() == 0; }
    bool full()  const { return size() >= Capacity; }

private:
    T _data[Capacity];
    //TODO: alignas(64) para evitar false sharing entre P/C cuando el toolchain
    //lo soporte. Por ahora aceptamos el potential cache-line ping-pong.
    volatile u32 _head;   //escrito por producer, leído por consumer
    volatile u32 _tail;   //escrito por consumer, leído por producer
};

#endif
