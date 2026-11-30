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

//Compat shim de la API antigua (cthread/kthread). Nuevo codigo debe usar
//pthread_create/pthread_detach directamente desde <pthread.h>. Los callers
//que quedan (windowserver: getMouseEvent/getKeyEvent/renderThread) siguen
//funcionando fire-and-forget porque cthread hace pthread_detach por defecto.

#include "../includes/thread.h"
#include "../includes/pthread.h"
#include "../includes/syscall.h"

//SYNC con src/kernel/core/syscall/abi/AdminProcessAbi.h — cmpKillThread ahora
//incluye notify de joiners con retval sentinel 0 (semantica pthread_cancel
//simplificada).
enum { cmpKillThread = 4 };

int cthread(void*(mainthread) (void*)) {
    pthread_t tid;
    if (pthread_create(&tid, 0, mainthread, 0) != 0) return -1;
    pthread_detach(tid);   //semantica original: fire-and-forget
    return tid;
}

int kthread(int tid) {
    return (int) sysCall_2(sysAdminProcess, cmpKillThread, tid);
}
