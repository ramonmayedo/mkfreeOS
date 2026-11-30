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

#ifndef IWAITTARGET_H
#define IWAITTARGET_H

class Thread;

//Contrato para primitives con cola privada de waiters (Semaphore, Mutex,
//futuros). Al morir un thread, SyncService::cancelWait invoca cancelWait
//sobre el waitTarget del thread para desregistrarlo de la cola privada.
//
//Contrato del impl:
//  - Idempotente: si `t` no está encolado, no-op.
//  - Debe hacer unlink de su cola privada + limpiar t->waitTarget = nullptr
//    ATOMICAMENTE bajo su propio lock. Cerrar t->waitTarget fuera del lock
//    abre ventana de race con otro terminate() concurrente.
//  - Compensa cualquier contador interno (p.ej. Semaphore incrementa `value`
//    para deshacer el `value--` que se hizo en wait()).
class IWaitTarget {
public:
    virtual ~IWaitTarget() {}
    virtual void cancelWait(Thread* t) = 0;
};

#endif
