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

#ifndef LOCKEDLIST_H
#define LOCKEDLIST_H

#include "List.h"
#include "../../core/sync/Spinlock.h"
#include "../../core/sync/LockGuard.h"

//Wrapper thin sobre List<T> + SpinlockIrq. Cover el caso "queremos listas
//existentes protegidas sin migrar a IntrusiveList" — útil cuando T es un
//tipo externo (interfaz de contract) al que no podemos agregar node embedded.
//
//Para nuevos usos, preferir `LockedIntrusiveList<T>` (cero alloc por-nodo).
//Para retrofit non-invasivo de List<T> existentes, LockedList.
//
//Threading: SpinlockIrq → safe llamable desde IRQ context. IRQs se
//deshabilitan localmente durante cada operación.
template<class T>
class LockedList {
public:
    LockedList() { _inner.initialize(); }

    int add(T item) {
        LockGuard<SpinlockIrq> g(&_lock);
        return _inner.add(item);
    }

    int remove(T item) {
        LockGuard<SpinlockIrq> g(&_lock);
        return _inner.remove(item);
    }

    int count() {
        LockGuard<SpinlockIrq> g(&_lock);
        return _inner.count();
    }

    T getItem(int i) {
        LockGuard<SpinlockIrq> g(&_lock);
        return _inner.getItem(i);
    }

    //Alias legible para "está vacía?" — evita el typo `isEmty` del List.
    bool empty() {
        LockGuard<SpinlockIrq> g(&_lock);
        return _inner.isEmty();
    }

    //Alias compatible con la API vieja de List<T>::isEmty (typo histórico).
    //Callers migrados desde List<T> siguen andando sin cambio.
    bool isEmty() { return empty(); }

    //Extrae el primer elemento y lo retorna. Retorna default-T si vacía.
    //Atómico bajo lock — safe para múltiples consumidores.
    T removeFirst() {
        LockGuard<SpinlockIrq> g(&_lock);
        return _inner.removeFirst();
    }

    T removeLast() {
        LockGuard<SpinlockIrq> g(&_lock);
        return _inner.removeLast();
    }

    //Lock manual para iteración batch — evita tomar/soltar por cada getItem.
    //Uso típico:
    //   list.lock();
    //   List<T> &snap = list.unlocked();
    //   for (int i = 0; i < snap.count(); i++) { ... snap.getItem(i) ... }
    //   list.unlock();
    //
    //WARNING: dentro del critical section evitar operaciones bloqueantes
    //(SpinlockIrq mantiene IRQs off en el CPU local mientras esté tomado).
    void lock()   { _lock.lock(); }
    void unlock() { _lock.unlock(); }
    List<T> &unlocked() { return _inner; }   //callable sólo bajo lock()

private:
    SpinlockIrq _lock;
    List<T>     _inner;
};

#endif
