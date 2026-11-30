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

#ifndef INTRUSIVELIST_H
#define INTRUSIVELIST_H

#include "../../defines/types.h"
#include "../../defines/assert.h"
#include "../../core/sync/Spinlock.h"
#include "../../core/sync/LockGuard.h"

//Node embebido en el payload — cero allocaciones por inserción. Uso:
//   struct MyThing {
//       int data;
//       IntrusiveNode<MyThing> node;   //el link
//   };
//   IntrusiveList<MyThing> list(&MyThing::node);
//   MyThing t; list.pushBack(&t);
//
//Ownership: la lista NO owna los elementos. El caller garantiza que el T*
//vive mientras esté enlazado. No thread-safe por defecto — ver LockedIntrusiveList.
//
//Múltiples listas sobre el mismo T: agregar N nodes distintos y N listas
//(cada una con su own NodeMember). Ejemplo: un Thread en scheduler queue
//Y en wait queue simultáneamente.
template<class T>
struct IntrusiveNode {
    T *next;
    T *prev;
    //Flag explícito. Necesario porque un nodo único de una lista tiene next=0
    //Y prev=0 (no hay vecinos) — chequear "next!=0 || prev!=0" daría falso
    //negativo. Con `_linked`, `pushX` setea true y `remove/popX` setea false.
    bool _linked;
    IntrusiveNode() : next(0), prev(0), _linked(false) {}
    bool linked() const { return _linked; }
};

template<class T>
class IntrusiveList {
public:
    //Miembro-puntero: qué field de T es el node. Se pasa como
    //&MyThing::node al ctor de IntrusiveList.
    typedef IntrusiveNode<T> T::*NodeMember;

    explicit IntrusiveList(NodeMember member)
        : _member(member), _head(0), _tail(0), _count(0) {}

    //Semantica de valor no aplica: dos listas apuntando a los mismos nodos
    //corromperian la estructura en el primer popFront/remove. Prohibido.
    IntrusiveList(const IntrusiveList&)            = delete;
    IntrusiveList& operator=(const IntrusiveList&) = delete;
    IntrusiveList(IntrusiveList&&)                 = delete;
    IntrusiveList& operator=(IntrusiveList&&)      = delete;

    bool empty() const { return _head == 0; }
    u32  count() const { return _count; }
    T*   front() const { return _head; }
    T*   back()  const { return _tail; }

    void pushBack(T *item) {
        IntrusiveNode<T> &n = item->*_member;
        KASSERT(!n._linked);   //precond: no puede estar ya enlazado (aqui o en otra lista con este mismo node)
        n.prev = _tail;
        n.next = 0;
        n._linked = true;
        if (_tail) (_tail->*_member).next = item;
        else       _head = item;
        _tail = item;
        _count++;
    }

    void pushFront(T *item) {
        IntrusiveNode<T> &n = item->*_member;
        KASSERT(!n._linked);
        n.next = _head;
        n.prev = 0;
        n._linked = true;
        if (_head) (_head->*_member).prev = item;
        else       _tail = item;
        _head = item;
        _count++;
    }

    T *popFront() {
        if (!_head) return 0;
        T *out = _head;
        IntrusiveNode<T> &n = out->*_member;
        _head = n.next;
        if (_head) (_head->*_member).prev = 0;
        else       _tail = 0;
        n.next = n.prev = 0;
        n._linked = false;
        _count--;
        return out;
    }

    T *popBack() {
        if (!_tail) return 0;
        T *out = _tail;
        IntrusiveNode<T> &n = out->*_member;
        _tail = n.prev;
        if (_tail) (_tail->*_member).next = 0;
        else       _head = 0;
        n.next = n.prev = 0;
        n._linked = false;
        _count--;
        return out;
    }

    //Precond: item DEBE estar en ESTA lista. `_linked` solo indica enlazado
    //en alguna lista — la validacion completa (`en esta lista`) es
    //responsabilidad del caller. El KASSERT interno atrapa el caso trivial
    //de remove sobre nodo no enlazado.
    void remove(T *item) {
        IntrusiveNode<T> &n = item->*_member;
        KASSERT(n._linked);
        if (n.prev) (n.prev->*_member).next = n.next;
        else        _head = n.next;
        if (n.next) (n.next->*_member).prev = n.prev;
        else        _tail = n.prev;
        n.next = n.prev = 0;
        n._linked = false;
        _count--;
    }

    //Iteración externa: for (T *it = list.front(); it; it = list.next(it)) {...}
    T *next(T *item) const { return (item->*_member).next; }
    T *prev(T *item) const { return (item->*_member).prev; }

private:
    NodeMember _member;
    T *_head;
    T *_tail;
    u32 _count;
};

//Versión thread-safe: wrap de IntrusiveList con SpinlockIrq. Uso idéntico
//salvo por el lock manual necesario para iteración externa.
//
//Callers deben adquirir lock() antes de usar iteradores (front + next).
//Los métodos "atómicos" (pushBack/popFront/remove) hacen su propio locking.
template<class T>
class LockedIntrusiveList {
public:
    typedef typename IntrusiveList<T>::NodeMember NodeMember;

    explicit LockedIntrusiveList(NodeMember member) : _inner(member) {}

    bool empty() {
        LockGuard<SpinlockIrq> g(&_lock);
        return _inner.empty();
    }

    u32 count() {
        LockGuard<SpinlockIrq> g(&_lock);
        return _inner.count();
    }

    void pushBack(T *item) {
        LockGuard<SpinlockIrq> g(&_lock);
        _inner.pushBack(item);
    }

    void pushFront(T *item) {
        LockGuard<SpinlockIrq> g(&_lock);
        _inner.pushFront(item);
    }

    T *popFront() {
        LockGuard<SpinlockIrq> g(&_lock);
        return _inner.popFront();
    }

    T *popBack() {
        LockGuard<SpinlockIrq> g(&_lock);
        return _inner.popBack();
    }

    void remove(T *item) {
        LockGuard<SpinlockIrq> g(&_lock);
        _inner.remove(item);
    }

    //Lock manual para iteración externa. WARNING: no ejecutar operaciones
    //bloqueantes / largas dentro del critical section — es un SpinlockIrq
    //(IRQs off en el CPU local mientras esté tomado).
    void lock()   { _lock.lock(); }
    void unlock() { _lock.unlock(); }
    IntrusiveList<T> &unlocked() { return _inner; }   //callable sólo bajo lock()

private:
    SpinlockIrq       _lock;
    IntrusiveList<T>  _inner;
};

#endif
