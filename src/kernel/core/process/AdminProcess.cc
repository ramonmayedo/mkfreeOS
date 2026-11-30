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

#include "AdminProcess.h"
#include "IProcessImage.h"
#include "IProcessImageBuilder.h"
#include "WaitManager.h"
#include "../../defines/assert.h"   //KASSERT — sleep self-block invariant
#include "SleepManager.h"
#include "../KernelState.h"                   //Maps
#include "../../architecture/arch.h"
#include "../../architecture/IrqLines.h" //IRQ_PIT_TIMER, IRQ_APIC_TIMER
#include "../score.h"
#include "../../core/memory/VirtualMemory.h"
#include "../scheduler/RoundRobinPolicy.h"
#include "../scheduler/Scheduler.h"
#include "../scheduler/SchedulerService.h"
#include "../sync/SyncService.h"
#include "ThreadService.h"
#include "../ipc/IpcService.h"
#include "../socket/SocketManager.h"

extern KernelCore core;
extern Arch       arch;
extern Maps       maps;

AdminProcess::AdminProcess() : kernelProcess(nullptr) {
}

//Fallback si un kernel task hace return — nunca deberia pasar. Sale limpio.
extern "C" void kernel_thread_exit() {
    core.threadService.exitCurrentThread(nullptr);
    while (true) core.threadService.yield();   //dead code por si acaso
}

//Callback registrado en los vectores del timer (PIT 0x20, LAPIC 0x40).
//x86.intHandler.dispatch(vector) invoca a esta funcion post-eoi. Incrementa
//el counter de Clock (owner del tick counter) + decrementa el delay counter
//legacy usado por CdIde, y notifica al scheduler via tick().
//Fase 3a-2b: solo el BSP avanza el wall clock. Si cada AP incrementara el
//counter, `getTicks()` correria a N×velocidad y los sleepers despertarian
//demasiado pronto. `tick()` si corre en cada CPU: opera sobre curr per-CPU
//y RoundRobinPolicy::onTick toca solo controlTime del propio thread → safe.
static void AdminProcess_timer_irq(void* ctx, IrqLine /*irq*/) {
    //Fase 3a-2b: solo el BSP avanza el wall clock. Si cada AP incrementara el
    //counter, `getTicks()` correria a N×velocidad y los sleepers despertarian
    //demasiado pronto. `tick()` si corre en cada CPU: opera sobre curr per-CPU
    //y RoundRobinPolicy::onTick toca solo controlTime del propio thread → safe.
    if (arch.cpu->currentCpuId() == 0) core.clock.onTick();
    ((AdminProcess*) ctx)->tick();
}

void AdminProcess::initialize() {
    threads.initialize();
    processes.initialize();
    ipc.initialize();
    waitManager = new WaitManager();
    waitManager->initialize();
    sleepManager = new SleepManager();
    sleepManager->initialize();
    policy    = new RoundRobinPolicy();
    scheduler = new Scheduler(policy);
    scheduler->initialize();

    //Wire de los 4 servicios extraidos. Todo caller externo va por ellos, no
    //por AdminProcess (excepto process lifecycle, timer, y arch event handler).
    core.schedulerService.initialize(scheduler, &threads);
    core.syncService.initialize(waitManager, scheduler, &core.schedulerService, &threads);
    core.threadService.initialize(&threads, scheduler, waitManager, sleepManager,
                                  &core.schedulerService, &core.syncService);
    core.ipcService.initialize(&ipc, &processes, &core.syncService, &core.schedulerService);
    core.socketManager.initialize(&processes, &core.syncService, &core.schedulerService);

    //Suscribirse a los vectores del timer arch (patron registerHandler como IdeController).
    core.interruptManager.registerHandler(IRQ_PIT_TIMER,   AdminProcess_timer_irq, this);
    core.interruptManager.registerHandler(IRQ_APIC_TIMER,  AdminProcess_timer_irq, this);

    //Kernel process singleton: dueno de todos los kernel tasks. pid=0 reservado.
    //ProcessManager::create incrementa pid antes de crear, asi que el primer
    //user process sera pid=1. Aqui no pasamos por create — es un singleton fuera
    //de la tabla.
    kernelProcess = new Process(0, priorityNormal);
}

//Crea un kernel task residente. `fn(arg)` corre en anillo 0 con el kernelProcess
//como owner. `arg` viaja via cdecl (pusheado en el kernel stack).
int AdminProcess::createKernelTask(void (*fn)(void*), void* arg, int priority) {
    (void) priority;   //TODO: usar priority — hoy Thread hereda del process
    IArchThreadContext* ctx = arch.cpu->createKernelContext((u64)(uptr) fn, (u64)(uptr) arg);
    Thread* t = new Thread(ctx, kernelProcess, /*mainThread=*/false);
    return core.threadService.addThread(t);
}

//----- Process lifecycle ------------------------------------------------------

int AdminProcess::createProcess(IProcessImageBuilder* builder, int priority) {
    IProcessImage* image = builder->build();
    if (!image) return 0;
    Process* p = processes.create(image, priority);
    delete image;                //el AS ya vive en Process; la imagen es carrier
    return p ? p->getpid() : 0;
}

Process* AdminProcess::getProcess(int pid) {
    return processes.getByPid(pid);
}

ProcessManager* AdminProcess::processTable() {
    return &processes;
}

u64 AdminProcess::totalTicks() {
    return core.clock.getTicks();
}

//Fase 4d: cleanup lógico de un thread sin desregistrar ni encolar. Deja
//el thread como ZOMBIE, visible en allThreads — usado por el path joinable
//(exitCurrentThread joinable) y cancelThread remoto, donde el thread queda
//accesible para el joiner que hace el reap posterior.
//Orden importa:
//  - cancelWait + sleep + scheduler->remove ANTES de markZombie: los
//    remove() chequean state (BLOCK/READY) — deben ver el state real.
//  - markZombie (Thread::terminate) ANTES de Process::threadTerminated:
//    el proceso puede querer leer state al recibir la notificación.
void AdminProcess::deactivateThread(Thread* t) {
    core.syncService.cancelWait(t);      //wait targets + WaitManager + Scheduler::blocked
    sleepManager->removeThread(t);        //sleep timers
    scheduler->remove(t);                 //curr/ready (blocked ya via cancelWait)
    t->terminate();                       //markZombie: state=ZOMBIE + waitSignal=0
    if (t->process) t->process->threadTerminated(t);
}

//Fase 4d: cleanup completo — deactivate + unregister + encolar para reap.
//Camino fire-and-forget: killCurrentProcess, deleteProcess, killCurrentThread,
//deleteThread, exitCurrentThread (detached path).
void AdminProcess::terminateThread(Thread* t) {
    deactivateThread(t);
    threads.unregisterThread(t);
    threads.enqueueZombie(t);
}

//Kill del proceso propietario del thread actual. Cubre tanto crash fatal
//(page fault, exception) como exit-main-thread. Con SMP, dos threads del
//MISMO proceso pueden entrar aquí concurrentes desde CPUs distintos —
//serializado via CAS RUNNING→DYING sobre `Process::state`.
//
//Contract:
//  - Ganador CAS: único responsable de marcar zombie a los demás threads
//    del proceso (via deleteProcess). NO hace `delete p` — el reap real
//    del Process lo dispara el último threadTerminated → becomeZombie →
//    ProcessManager::reapZombies desde tick.
//  - Perdedor CAS: solo self-exit del thread actual. NO toca `p`.
void AdminProcess::killCurrentProcess() {
    Thread* dying = scheduler->current();
    Process* p    = dying->process;

    bool iAmDestructor = p->tryStartDying();

    scheduler->disablePreemption();
    virtualMemory->activateKernelAddressSpace();

    if (iAmDestructor) {
        //Único caller: marca zombie a los threads externos del proceso.
        //`dying` (yo) no aparece porque el filtro `t != run` lo excluye.
        deleteProcess(p);
    }
    terminateThread(dying);
    scheduler->enablePreemption();
    core.schedulerService.schedule();   //nunca retorna
}

//----- Arch event handler -----------------------------------------------------

void AdminProcess::onException(ExceptionType type, u32 errorCode) {
    Thread* t = core.schedulerService.current();
    if (!t || !t->process || !core.schedulerService.hasRunnable())
        core.log.kernelStop("[EXCEPTION] fallo en kernel o sin proceso /n");
    core.log.printf("[EX type=%i err=%h pid=%i tid=%i]/n",
        (int)type, errorCode, ((Process*)t->process)->getpid(), t->gettid());
    killCurrentProcess();
}

bool AdminProcess::onPageFault(void* addr, u32 errorCode, u32 eip) {
    Thread* t = core.schedulerService.current();
    Process* p = (Process*)(t ? t->process : nullptr);
    if (!p || !core.schedulerService.hasRunnable())
        core.log.kernelStop("!!!PAGE FAULT!!! kernel o sin proceso /n");
    //Kernel task (addressSpace=nullptr) sin fault handler propio — un PF aqui
    //es un bug real, paramos el sistema.
    if (!p->addressSpace) {
        core.log.printf("/n#PF en kernel task addr=%h err=%h eip=%h tid=%i/n",
            (u32)addr, errorCode, eip, t->gettid());
        core.log.kernelStop("!!!PAGE FAULT en kernel task /n");
    }
    if (p->addressSpace->mapFaultPage(addr))
        return true;
    //Fase 9: incluir eip en el log — permite decodificar con addr2line
    //contra el ELF del proceso muerto para localizar la linea exacta.
    //Ejemplo: `x86_64-elf-addr2line -e src/root/bin/server.elf -f -C <eip>`.
    core.log.printf("/n#PF-KILL addr=%h err=%h eip=%h pid=%i tid=%i/n",
        (u32)addr, errorCode, eip, p->getpid(), t->gettid());
    killCurrentProcess();
    return false;
}

void AdminProcess::saveCurrentContext(void* frame) {
    Thread* t = core.schedulerService.current();
    if (t) t->context->saveInterruptFrame((u32*)frame);
}

u32 AdminProcess::onSyscall(u32 cmd, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) {
    return core.systemCall.systemCall(cmd, p1, p2, p3, p4, p5);
}

//----- Timer ------------------------------------------------------------------

void AdminProcess::tick() {
    //Heartbeat: si tras un freeze sigue apareciendo → kernel scheduler vivo,
    //bug en un path especifico. Si tambien silencia → kernel completo stuck.
    //Rate 1/1000 (~1/s a 1000 tick/s). Cada CPU tickea por su cuenta, veremos
    //dos flujos entremezclados marcados por tid del current de cada CPU.
    //Los strings %u no los soporta el kprintf → usamos %i.
   /* static u32 tickCount = 0;
    if ((++tickCount % 1000) == 0)
        core.log.printf("[ktick] cnt=%i tid=%i/n", (int) tickCount,
                        core.schedulerService.current()
                            ? core.schedulerService.current()->gettid() : -1);
    */
    Thread* cur = core.schedulerService.current();
    if (cur && cur->process)
        ((Process*) cur->process)->cpuTicks++;

    //Sleep timers: despierta TODOS los expirados. sleepManager solo saca de
    //la cola; wake real aqui via scheduler.
    Thread* t;
    while (sleepManager->dequeueExpired((u32) core.clock.getTicks(), &t)) {
        if (t->state != THREAD_ZOMBIE)   //no despertar threads ya muertos por deleteProcess
            core.syncService.wakeThread(t, ADP_PRIORITY_LOW);
    }

    //Reap diferido de Process zombies — corre en timer, fuera de destructores.
    //Evita el ciclo parent-destroyed-by-child que ocurriría si `delete p`
    //estuviera en Thread::~Thread. Solo BSP hace reap para evitar contención
    //(la lista es global pero es innecesario que ambos CPUs la drenen).
    if (arch.cpu->currentCpuId() == 0) processes.reapZombies();

    if (scheduler->isPreemptionDisabled()) return;   //killCurrentProcess en curso: no context switch

    if (scheduler->tick())
        core.schedulerService.schedule();
}

//Orquesta: registra sleeper + bloquea + cede CPU. El thread solo reanuda
//cuando tick() detecta que wakeupTick expiro y lo saca de la cola.
//
//Fix SMP (Fase 3): orden Path A — block + pushBlocked ANTES de addSleeper.
//Antes se hacia addSleeper -> block -> schedule y deactivateCurrent empujaba
//a blocked, dejando una ventana en la que t era visible a dequeueExpired
//en otro CPU pero aun no estaba en `blocked`. wakeup() exige linked==true
//y quedaba no-op -> lost wakeup (sleep infinito). Con el orden actual,
//cuando addSleeper hace a t visible al tick, t ya esta en `blocked` y
//el wakeup remoto lo mueve a ready correctamente.
void AdminProcess::sleep(Thread* t, u32 ticks) {
    //Contrato Fase 4c: self-block. Firma acepta Thread* por herencia, pero
    //blockCurrent asume que t es el thread actual — aserto explicito.
    KASSERT(t == core.schedulerService.current());
    core.schedulerService.getScheduler()->blockCurrent(0);        //state=BLOCK + push a blocked (atomico)
    sleepManager->addSleeper(t, (u32) core.clock.getTicks() + ticks);
    core.schedulerService.schedule();
}

//----- Private helpers --------------------------------------------------------

void AdminProcess::deleteProcess(Process* process) {
    Thread* run = scheduler->current();
    processes.unregisterProcess(process);
    int i = 0;
    while (i < threads.count()) {
        Thread* t = threads.getItem(i);
        if (t->process == process && t != run) {
            terminateThread(t);           //cleanup completo — single point of truth
            //no ++i: la lista se recorto
        } else i++;
    }
}
