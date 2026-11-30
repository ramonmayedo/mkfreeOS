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

//POSIX unistd — proceso, heap, timers, sync de disco.
//Semaforos: semaphore.cc. IPC: ipc.cc. Shared memory: shm.cc.
//POSIX low-level I/O (open/read/write/close/lseek): unistd_io.cc.
#include "../includes/syscall.h"
#include "../includes/unistd.h"
#include "../includes/sys/types.h"
#include "../includes/stdio.h"

enum commandAdminProcess {
    cmpExecV   = 1, cmpExit   = 2, cmpSrbk = 5,
    cmpGetPid  = 8, cmpSleep  = 13,
    cmpWaitPid = 23
};

//SYNC WITH: kernel/core/syscall/abi/AdminProcessAbi.h::ExecOptions
struct ExecOptions {
    int stdinFd;
    int stdoutFd;
    int stderrFd;
};

//Sin entorno soportado por ahora. execve() ignora envp; environ queda NULL
//hasta que el kernel pase argc/argv/envp reales al proceso al arrancar.
char **environ = 0;

void* sbrk(intptr_t incSize) {
    return (void*) sysCall_2(sysAdminProcess, cmpSrbk, (uintptr_t) incSize);
}

void _exit(int astatus) {
    sysCall_2(sysAdminProcess, cmpExit, astatus);
    while (1);                                     //NOTREACHED — hint al compilador
}

void exit(int astatus) {
    fflush(0);                                     //flush all: no perder buffered writes
    _exit(astatus);
}

int execv(const char* fileName, char* const argv[]) {
    return sysCall_3(sysAdminProcess, cmpExecV,
                     (uintptr_t) fileName, (uintptr_t) argv);
}

int execve(const char* path, char* const argv[], char* const envp[]) {
    (void) envp;                                   //TODO: kernel no soporta envp aun
    return execv(path, argv);
}

//execv con redirect de stdin/stdout(=stderr) del hijo. Wrapper sobre el
//mismo cmpExecV — pasa un ExecOptions con los fds. Sin este wrapper, execv()
//hereda fd 0/1/2 del padre (comportamiento POSIX estandar).
int execv_io(const char* path, char* const argv[], int fdIn, int fdOut) {
    ExecOptions opts;
    opts.stdinFd  = fdIn;
    opts.stdoutFd = fdOut;
    opts.stderrFd = fdOut;    //stderr = stdout por convencion
    return sysCall_4(sysAdminProcess, cmpExecV,
                     (uintptr_t) path, (uintptr_t) argv, (uintptr_t) &opts);
}

pid_t getpid(void) {
    return (pid_t) sysCall_1(sysAdminProcess, cmpGetPid);
}

//Bloquea hasta que el proceso `pid` termine. MVP: status siempre 0, options
//ignoradas. El kernel bloquea el thread via WAIT_PROCESS_EXIT y despierta
//cuando el hijo hace exit.
pid_t waitpid(pid_t pid, int* status, int /*options*/) {
    if (status) *status = 0;
    sysCall_2(sysAdminProcess, cmpWaitPid, (u32) pid);
    return pid;
}

//Kernel sleep toma ms. Extension no-POSIX para compatibilidad interna.
void msleep(int ms) {
    sysCall_2(sysAdminProcess, cmpSleep, ms);
}

//POSIX: sleep en segundos. Retorna 0 si durmio todo el tiempo pedido,
//o segundos restantes si fue interrumpido por signal (no aplica hoy).
unsigned int sleep(unsigned int seconds) {
    msleep((int)(seconds * 1000));
    return 0;
}

//POSIX: usleep en microsegundos. Granularidad del kernel es ms — redondeo
//hacia arriba para evitar sleep(0) cuando us < 1000.
int usleep(useconds_t us) {
    int ms = (int)((us + 999) / 1000);
    if (ms == 0) ms = 1;
    msleep(ms);
    return 0;
}

void sync(void) {
    sysCall_1(sysFlushDisk, 0);
}
