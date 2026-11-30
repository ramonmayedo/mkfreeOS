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

#include "Thread.h"
#include "AdminProcess.h"
#include "../../core/memory/VirtualMemory.h"
#include "../memory/VmConstants.h"
#include "../sync/SyncService.h"   //cancelWait — orquestador de cleanup al terminar
//TODO: extraer struct KernelCore a kernel/core/score.h y quitar este include.
//El codebase entero (30+ .cc) sigue este patron; migrar todos juntos.
#include "../score.h"
extern KernelCore core;

Thread::Thread(IArchThreadContext* ctx, Process *parent, bool ismainThread) {
    context    = ctx;
    process    = parent;
    state      = 0;
    waitSignal = 0;
    wakeupTick = 0;
    mainThread = ismainThread;
    exitValue  = 0;
    detached   = false;
    //Cero-init: la policy (via AdminProcess::addThread) llena estos campos.
    //Deja el objeto en estado consistente por si algun path lee antes.
    controlTime.filter             = 0;
    controlTime.plannedTime        = 0;
    controlTime.standarTime        = 0;
    controlTime.beforeConsumedTime = 0;
    controlTime.timeConsumed       = 0;
    //Kernel stack per-thread: KERNEL_STACK_PAGES paginas contiguas.
    kernelStack = virtualMemory->getKernelPagePool()->allocateZeroPages(KERNEL_STACK_PAGES);
    if (!kernelStack) {
        core.log.printf("[Thread] FATAL: allocateZeroPages(%i) retorno null/n", KERNEL_STACK_PAGES);
        asm volatile("cli; hlt");
    }
    kernelStackTop = (u64)(uptr) kernelStack + KERNEL_STACK_SIZE;
    //Delega la construccion del frame inicial al context arch-especifico.
    //El context sabe como armar su propio frame de arranque en la pila.
    kesp = context->initializeKernelStack(kernelStack, kernelStackTop);
    //Primer schedule cargará CR3 desde process->addressSpace via fallback.
    savedCr3 = 0;
    //Wait state: node se default-construye (next=prev=0 → unlinked).
    //reason/object en 0 hasta el primer registerWait.
    waitReason = 0;
    waitObject = 0;
    //Fase 3a-2b v2: BSP default. Scheduler::add() reasigna con round-robin.
    cpuId = 0;
    deathCpu = -1;
    waitTarget = nullptr;
}

void Thread::setmainThread() {
    mainThread = true;
}

bool Thread::getmainThred() {
    return mainThread;
}

//Transición interna de estado. NO coordina con Scheduler/WaitManager/
//Process — eso es responsabilidad de AdminProcess::terminateThread /
//deactivateThread (single point of truth para cleanup completo del
//lifecycle del thread). Thread no debe saber cómo se administra su muerte.
void Thread::terminate() {
    state = THREAD_ZOMBIE;
    waitSignal = 0;   //no espera nada; no debe ser despertado
}

//Simetrico al ctor: libera lo que el ctor allocó. Seguro porque el reap
//del scheduler nos invoca cuando el SP ya esta en otro thread.
Thread::~Thread() {
    if (kernelStack) {
        virtualMemory->getKernelPagePool()->freePages(kernelStack, KERNEL_STACK_PAGES);
    }
    delete context;
}

int Thread::gettid() {
    return tid;
}

void Thread::settid(int atid) {
    tid = atid;
}

//Primitiva pura: marca BLOCK + guarda el filtro para el accounting del
//scheduler. No re-planifica; el caller decide cuando invocar a schelude()
//(via AdminProcess::sendState en el flujo actual "block y ceder ya").
void Thread::block(u32 filtro) {
    state = THREAD_BLOCK;
    controlTime.filter = filtro;
}

void Thread::onActivate() {
    state = THREAD_RUN;   //solo transicion de estado; policy recomputa quantum aparte
}