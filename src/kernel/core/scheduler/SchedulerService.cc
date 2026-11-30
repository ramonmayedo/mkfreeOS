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

#include "SchedulerService.h"
#include "../process/Thread.h"
#include "../process/ThreadManager.h"
#include "../process/Process.h"
#include "../memory/VirtualMemory.h"
#include "../../architecture/arch.h"

extern Arch arch;

void SchedulerService::initialize(IScheduler* asched, ThreadManager* atm) {
    scheduler = asched;
    threads   = atm;
}

//Orquesta las 3 primitivas del scheduler. El idle loop vive aqui (kernel-level).
//Fase 3a-2b v2: runqueues per-CPU en el impl de IScheduler → cada CPU sólo
//manipula su propio runqueue. Sin lock global aquí.
void SchedulerService::schedule() {
    Thread* prev = scheduler->current();
    scheduler->deactivateCurrent();   //prev -> ready local del CPU o blocked global
    Thread* next = scheduler->pickNext();
    while (!next) {
        arch.cpu->idle();
        next = scheduler->pickNext();
    }
    scheduler->activate(next);        //curr=next, thread->onActivate, policy->onActivate
    if (prev == next) return;
    contextSwitch1(prev, next);
}

Thread* SchedulerService::current() {
    return scheduler->current();
}

bool SchedulerService::hasRunnable() {
    return scheduler->hasRunnable();
}

void SchedulerService::contextSwitch1(Thread* prev, Thread* next) {
    arch.cpu->setKernelStack(next->kernelStackTop);

    //CR3 por-thread: preserva AS temporales activados por
    //ProcessAddressSpace::initialize (ej. ElfImageBuilder::build).
    //Sin esto, si `prev` tenía un AS temp activo y `next` es del MISMO proceso,
    //el CR3 quedaba "cruzado" (el chequeo `prev->process != next->process`
    //skipeaba el reload) y las escrituras del thread entrante iban a memoria
    //física del proceso equivocado. Ahora cada thread guarda su CR3 al salir
    //y lo restaura al resumir.
    if (prev) prev->savedCr3 = virtualMemory->getCurrentAddressSpace();

    void* nextCr3 = next->savedCr3;
    if (!nextCr3 && next->process->addressSpace)
        nextCr3 = next->process->addressSpace->nativeHandle();

    if (nextCr3)
        virtualMemory->activateAddressSpace(nextCr3);
    else
        //Kernel task: activar AS del kernel explicitamente. Si heredamos
        //el CR3 del user anterior y este murio (AS destruido), corromperiamos
        //page tables al primer acceso -> triple fault.
        virtualMemory->activateKernelAddressSpace();

    u64 *prev_kesp_ptr = (prev != 0) ? &prev->kesp : (u64*) 0;
    arch.cpu->switchContext(prev_kesp_ptr, next->kesp);
    //Cuando esta linea se ejecuta, ya estamos en la stack del thread que
    //acaba de resumir (switch_context cambio el SP). NUNCA estamos en la
    //stack de un thread encolado como zombie -> ~Thread es seguro.
    //Solo reap zombies cuyo deathCpu == este CPU: bajo SMP otros CPUs
    //pueden tener TLB stale de la stack del zombie hasta su próximo TLB
    //flush (mov cr3 en su contextSwitch1). Reap remoto → triple fault.
    threads->reapZombies((int) arch.cpu->currentCpuId());
}
