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

#include "Process.h"
#include "IProcessImage.h"
#include "../ipc/KernelPageIpcBuffer.h"
#include "../object/ProcessHandleTable.h"
#include "../object/IProcessHandleTable.h"
#include "../score.h"
#include "../../core/memory/VirtualMemory.h"
#include "../../architecture/arch.h"

//extern Maps maps;  // migrado — no se usa en este archivo
extern KernelCore core;
extern Arch  arch;

Process::Process(IProcessImage* img, int apid, int apriority) {
    pid      = apid;
    priority = apriority;
    cpuTicks = 0;
    exitCode = 0;      //default hasta que se llame exit(status)
    state        = PROCESS_RUNNING;
    aliveThreads = 0;   //addThread abajo lo incrementa

    //Ownership del address space transferido desde la imagen — dtor lo destruira.
    addressSpace = img->addressSpace();

    //Estado post-materializacion que Process necesita:
    image.heap.begin = (u8*) img->heapStart();
    image.heap.end   = image.heap.begin;
    image.stackThread = img->threadStackPool();

    //Buffer minimo para el intercambio de informacion entre procesos
    ipcBuffer = new KernelPageIpcBuffer(virtualMemory->getKernelPagePool());

    //Tabla de handles (files, sockets, pipes futuros...). IDs desde HANDLE_FIRST_USER.
    //Slots 0/1/2 (stdin/stdout/stderr) nacen VACIOS — el kernel no impone politica.
    //Es responsabilidad del padre (terminal, shell, launcher) asignar los fds del
    //hijo via execv_io + ExecOptions. Sin fds asignados, printf() es no-op y
    //getchar() devuelve EOF (fputc/fgetc guardan write/read con error).
    handles = new ProcessHandleTable();
    handles->initialize();

    //Contexto inicial del thread principal — arch-especifico opaco
    IArchThreadContext* ctx = arch.cpu->createUserContext(
        img->entryPoint(), img->userStackTop());
    //Incrementa aliveThreads ANTES de addThread — evita ventana donde el
    //nuevo thread termina rápido y hace threadTerminated con contador aún 0.
    arch.atomic->fetchAddOrdered(&aliveThreads, 1, moAcqRel);
    core.threadService.addThread(new Thread(ctx, this, true));
}

//Kernel process — sin imagen, sin thread interno. addressSpace=nullptr:
//los kernel threads heredan el AS activo (kernel esta mapeado en todos los AS).
//Handles + ipcBuffer se crean minimal para IPC futuro (hotplug, rescan).
Process::Process(int apid, int apriority) {
    pid          = apid;
    priority     = apriority;
    cpuTicks     = 0;
    exitCode     = 0;
    state        = PROCESS_RUNNING;
    aliveThreads = 0;   //kernel tasks incrementan si se registran como threads propios
    addressSpace = nullptr;
    image.heap.begin  = 0;
    image.heap.end    = 0;
    image.stackThread = 0;
    ipcBuffer  = new KernelPageIpcBuffer(virtualMemory->getKernelPagePool());
    handles    = new ProcessHandleTable();
    handles->initialize();
    //Sin stdio — kernel process no lo necesita.
    //Sin Thread interno — createKernelTask lo crea aparte.
}

int Process::getpid() {
    return pid;
}

void Process::setStdio(IProcessHandleObject* in, IProcessHandleObject* out, IProcessHandleObject* err) {
    //Cada slot es independiente: si es null, deja el default del ctor. Si es
    //no-null, cierra el default (release() → destroy el StdInputStreamObject/
    //StdOutputStreamObject) e instala el handle nuevo (que el caller retuvo).
    if (in)  { handles->close(HANDLE_STDIN);  handles->addAt(HANDLE_STDIN,  in);  }
    if (out) { handles->close(HANDLE_STDOUT); handles->addAt(HANDLE_STDOUT, out); }
    if (err) { handles->close(HANDLE_STDERR); handles->addAt(HANDLE_STDERR, err); }
}

Process::~Process() {
    handles->closeAll();
    delete handles;
    delete ipcBuffer;
    //Kernel process no tiene AS propio — no destruir.
    if (addressSpace) {
        addressSpace->destroy();
        delete addressSpace;
    }
}

void Process::setParent(Process *aparent) {
    processParent = aparent;
}

Process *Process::getParent() {
    return processParent;
}

int Process::addProcessChild(Process *achild) {
    return processChild.add(achild);
}

int Process::deleteProcessChild(Process *achild) {
    return processChild.remove(achild);
}

int Process::deleteAllProcessChild() {
    Process *child;
    while (processChild.count()) {
        child = processChild.getFirst();
        core.threadService.deleteThread(child->getpid());
    }
    if (processParent != 0) processParent->deleteProcessChild(this);
    processChild.clear();
    return 0;
}

int Process::addThread(u32 eip, u32 arg0, u32 arg1) {
    image.stackThread -= VM_PAGE_SIZE * 32;
    u32 esp = image.stackThread - 16;
    addressSpace->mapPage((u8*) esp);
    //Coloca (arg0, arg1) en la pila del nuevo thread segun cdecl. Cuando el
    //trampoline arranque, su prologo leera [ebp+8] = arg0 y [ebp+12] = arg1.
    u32* stack = (u32*) esp;
    stack[0] = 0;      //return address dummy — el trampoline no retorna
    stack[1] = arg0;   //[esp+4]
    stack[2] = arg1;   //[esp+8]
    IArchThreadContext* ctx = arch.cpu->createUserContext(eip, esp);
    arch.atomic->fetchAddOrdered(&aliveThreads, 1, moAcqRel);
    return core.threadService.addThread(new Thread(ctx, this, false));
}

bool Process::tryStartDying() {
    u32 expected = PROCESS_RUNNING;
    return arch.atomic->cmpxchg(&state, &expected, PROCESS_DYING,
                                moAcqRel, moAcquire);
}

//Llamado por Thread::terminate. Decrementa aliveThreads y, si soy el
//último thread, chequea si el proceso está en DYING para transicionar
//a ZOMBIE.
//
//IMPORTANTE — orden de operaciones:
//  fetchSub PRIMERO → determina si soy el último decrementador.
//  load(state) DESPUÉS → si prev==1, refleja cualquier tryStartDying
//    que haya ganado antes o durante.
//
//El orden inverso (load antes de fetchSub) introduce un race: si un
//killCurrentProcess concurrente hace tryStartDying (RUNNING→DYING)
//entre nuestro load y nuestro fetchSub, leemos state=RUNNING pero
//somos el último → skip becomeZombie → proceso queda DYING con
//aliveThreads=0 orphan (nadie llamará becomeZombie después).
void Process::threadTerminated(Thread* t) {
    (void) t;
    u32 prev = arch.atomic->fetchSubOrdered(&aliveThreads, 1, moAcqRel);
    if (prev != 1) return;
    if (arch.atomic->load(&state, moAcquire) == PROCESS_DYING) becomeZombie();
}

void Process::becomeZombie() {
    //CAS DYING → ZOMBIE. Único caller esperado (último threadTerminated),
    //pero CAS defensivo previene doble encolamiento si algo raro pasa.
    u32 expected = PROCESS_DYING;
    if (!arch.atomic->cmpxchg(&state, &expected, PROCESS_ZOMBIE,
                              moAcqRel, moAcquire)) return;
    //Encola para reap por ProcessManager. NO delete this — liberación
    //diferida en ProcessManager::reapZombies() desde tick, fuera del
    //path de Thread::terminate.
    core.adminProcess.processTable()->enqueueZombie(this);
    //Futuro (waitpid): core.syncService.notify(WAIT_PROCESS_EXIT, pid);
}

void* Process::sbrk(int increment) {
    return addressSpace->sbrk(increment);
}

