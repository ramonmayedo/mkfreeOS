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

//POSIX semaphores — wrappers finos sobre sysExclusion.
//sem_t es un fd int; el kernel lo trata como handle per-proceso.
#include "../includes/semaphore.h"
#include "../includes/syscall.h"
#include "../includes/sys/types.h"

//SYNC WITH: kernel/core/syscall/abi/SemaphoreAbi.h
//Valores 1..4 son ABI de binarios existentes — no reordenar.
enum commandSemaphore {
    cmeNewSemaphore      = 1, cmeDelSemaphore      = 2,
    cmeWaitSemaphore     = 3, cmeSignalSemaphore   = 4,
    cmeTryWaitSemaphore  = 5, cmeGetValueSemaphore = 6
};

int sem_init(sem_t *sem, int pshared, unsigned int value) {
    (void) pshared;                                    //ignorado — kernel decide
    if (sem == 0) return -1;
    *sem = sysCall_2(sysExclusion, cmeNewSemaphore, (int) value);
    return (*sem >= 0) ? 0 : -1;
}

//Guard `*sem < 0` atrapa sem_init fallido y use-after-destroy (destroy pone
//*sem = -1). Ops que reciben error del kernel tambien marcan *sem = -1 para
//que futuras llamadas fallen sin syscall. sem_trywait es la excepcion: su -1
//significa "no adquirido" (POSIX EAGAIN), no error de fd, y NO invalida.
int sem_wait(sem_t *sem) {
    if (sem == 0 || *sem < 0) return -1;
    int r = sysCall_2(sysExclusion, cmeWaitSemaphore, *sem);
    if (r < 0) *sem = -1;
    return r;
}

int sem_trywait(sem_t *sem) {
    if (sem == 0 || *sem < 0) return -1;
    return sysCall_2(sysExclusion, cmeTryWaitSemaphore, *sem);
}

int sem_post(sem_t *sem) {
    if (sem == 0 || *sem < 0) return -1;
    int r = sysCall_2(sysExclusion, cmeSignalSemaphore, *sem);
    if (r < 0) *sem = -1;
    return r;
}

int sem_destroy(sem_t *sem) {
    if (sem == 0 || *sem < 0) return -1;
    int r = sysCall_2(sysExclusion, cmeDelSemaphore, *sem);
    if (r >= 0) *sem = -1;
    return r;
}

int sem_getvalue(sem_t *sem, int *value) {
    if (sem == 0 || *sem < 0 || value == 0) return -1;
    int r = sysCall_3(sysExclusion, cmeGetValueSemaphore,
                      *sem, (uintptr_t) value);
    if (r < 0) *sem = -1;
    return r;
}
