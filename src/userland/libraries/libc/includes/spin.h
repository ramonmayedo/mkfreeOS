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

#ifndef SPIN_H
#define SPIN_H

//---- Hint al CPU en un spin loop (cpu_relax-style de Linux kernel) --------
//
//Reduce contención SMT (dos threads compartiendo core comparten el port
//load-store) y ahorra energía. En arquitecturas sin equivalente, deja un
//compiler barrier vacío — la corrección del spinlock nunca depende del hint,
//solo el rendimiento bajo contención.
//
//Motivación: mantener el inline asm específico de plataforma encapsulado en
//UN solo header. Callers (malloc, GUI, futuros primitives) usan
//`spin_hint()` sin acoplarse a compilador ni arch.
static inline void spin_hint() {
#if defined(__i386__) || defined(__x86_64__)
    __builtin_ia32_pause();
#elif defined(__arm__) || defined(__aarch64__)
    __asm__ __volatile__("yield" ::: "memory");
#else
    __asm__ __volatile__("" ::: "memory");
#endif
}

//---- Spinlock TTAS con memory ordering explícito -------------------------
//
//Patrón de Rigtorp ("Correctly Implementing a Spinlock in C++"):
//  - Test-and-Test-and-Set: el spin loop hace LOAD relaxed (barato); sólo
//    reintenta el exchange cuando ve libre. Evita el cache-line ping-pong
//    que provoca RMW en loop bajo contención.
//  - Memory ordering: acquire en lock, release en unlock, relaxed en el
//    spin. Sequential-consistency es overkill (compilador emite fences
//    innecesarios).
//  - `try_lock`: pre-check con LOAD relaxed antes del exchange — evita el
//    cache miss + RMW cuando el lock ya está tomado.
//
//Freestanding: usamos `__atomic_*` builtins de GCC (C11-style con ordering
//explícito) en lugar de `std::atomic` (no hay stdlib en userland aquí).
//Semánticamente equivalente.
class Spinlock {
public:
    Spinlock() : _flag(0) {}

    void lock() {
        for (;;) {
            //Fast path: intento exchange con ordering acquire.
            if (!__atomic_exchange_n(&_flag, 1, __ATOMIC_ACQUIRE)) return;
            //Slow path: spin con LOAD relaxed hasta observar libre.
            while (__atomic_load_n(&_flag, __ATOMIC_RELAXED)) spin_hint();
        }
    }

    bool try_lock() {
        //Pre-check LOAD relaxed: si está tomado, evitamos el RMW+cache-miss.
        return !__atomic_load_n(&_flag, __ATOMIC_RELAXED) &&
               !__atomic_exchange_n(&_flag, 1, __ATOMIC_ACQUIRE);
    }

    void unlock() {
        __atomic_store_n(&_flag, 0, __ATOMIC_RELEASE);
    }

    //Prohibido copiar/mover — un lock no tiene semántica de valor. Dos
    //copias serían dos locks físicamente distintos con estado divergente.
    Spinlock(const Spinlock&)            = delete;
    Spinlock& operator=(const Spinlock&) = delete;
    Spinlock(Spinlock&&)                 = delete;
    Spinlock& operator=(Spinlock&&)      = delete;

private:
    volatile unsigned int _flag;
};

//---- RAII guard ----------------------------------------------------------
//
//Uso: `LockGuard<Spinlock> g(&mylock);` toma el lock en ctor y lo libera
//en dtor. Simetría exception-safe (no aplica aquí — freestanding sin
//exceptions — pero garantiza release en early-return / múltiples paths).
template<class L>
class LockGuard {
public:
    explicit LockGuard(L* l) : _l(l) { _l->lock(); }
    ~LockGuard() { _l->unlock(); }
    LockGuard(const LockGuard&)            = delete;
    LockGuard& operator=(const LockGuard&) = delete;
private:
    L* _l;
};

#endif
