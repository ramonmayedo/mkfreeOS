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

#ifndef LOCKGUARD_H
#define LOCKGUARD_H

//RAII wrapper genérico: adquiere el lock en el ctor, lo libera en el dtor.
//Cubre todos los early-return paths de un critical section SIN unlock manual
//repetido. Compatible con Spinlock, SpinlockIrq, Mutex (cualquier tipo que
//exponga lock()/unlock()).
//
//Uso típico:
//    void malloc(...) {
//        LockGuard<SpinlockIrq> guard(&heapLock);
//        //...critical section, multiple returns OK...
//        return ptr;   //dtor libera automáticamente
//    }
//
//NOT copyable/movable: RAII estricto — el ownership del lock no se transfiere.
template<typename L>
class LockGuard {
public:
    explicit LockGuard(L *lock) : _lock(lock) { _lock->lock(); }
    ~LockGuard() { _lock->unlock(); }

    LockGuard(const LockGuard &)            = delete;
    LockGuard &operator=(const LockGuard &) = delete;

private:
    L *_lock;
};

#endif
