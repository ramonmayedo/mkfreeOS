#include "ThreadManager.h"
#include "AdminProcess.h"   //THREAD_BLOCK / THREAD_ZOMBIE
#include "../../architecture/arch.h"

extern Arch arch;

void ThreadManager::initialize() {
    //allThreads/zombieThreads ya inicializados por LockedList ctor default.
    tid = 0;
}

int ThreadManager::registerThread(Thread* t) {
    u32 newTid = arch.atomic->fetchAddOrdered(&tid, 1, moSeqCst) + 1;
    t->settid((int) newTid);
    allThreads.add(t);
    return (int) newTid;
}

void ThreadManager::unregisterThread(Thread* t) {
    allThreads.remove(t);
}

Thread* ThreadManager::getByTid(int atid) {
    //Batch walk bajo lock manual (ver ProcessManager::getByPid).
    allThreads.lock();
    List<Thread*> &snap = allThreads.unlocked();
    Thread* found = 0;
    int n = snap.count();
    for (int i = 0; i < n; i++) {
        Thread* t = snap.getItem(i);
        if (t->gettid() == atid) { found = t; break; }
    }
    allThreads.unlock();
    return found;
}

bool ThreadManager::contains(Thread* t) {
    allThreads.lock();
    bool found = allThreads.unlocked().indexOf(t) != -1;
    allThreads.unlock();
    return found;
}

int ThreadManager::count() {
    return allThreads.count();
}

Thread* ThreadManager::getItem(int i) {
    return allThreads.getItem(i);
}

void ThreadManager::enqueueZombie(Thread* t) {
    //Fase 4d SMP #2: idempotente contra doble encolamiento cross-CPU.
    //Bajo dos killCurrentProcess concurrentes del mismo proceso, el ganador
    //puede encolar un thread perdedor DESDE deleteProcess antes de que el
    //perdedor llegue a su propio path. `deathCpu != -1` (default -1 en el
    //ctor de Thread) señala "ya encolado". LockedList::add no dedupe —
    //sin este guard, doble delete en reap.
    if (t->deathCpu != -1) return;
    //Sella el CPU dueño de la stack. reapZombies solo destruye los zombies
    //cuyo `deathCpu` == CPU actual: garantiza que ESE CPU ya saltó de la
    //stack del zombie a otra (via switchContext) antes del free. Sin esto,
    //un unmap desde CPU_A mientras CPU_B seguía usando TLB stale causaba
    //triple fault al próximo `mov cr3` (flush) en CPU_B — ver qemu.log
    //EIP=0x00103bc5 (`pop %ebp` post CR3 change).
    //
    //NOTA: enqueueZombie NO llama t->terminate() — el markZombie (state=
    //ZOMBIE) y todo el cleanup lógico ya fueron hechos por AdminProcess::
    //terminateThread antes de esta llamada. Aquí solo encolamos para reap.
    t->deathCpu = (int) t->cpuId;
    zombieThreads.add(t);
}

//Se llama DESPUES de switchContext en AdminProcess::contextSwitch1: ahi el
//SP ya es el del thread que acaba de resumir, nunca el de un thread muriendo.
//Antes de ese punto seguimos en la stack del saliente y ~Thread() ->
//freePages causaria triple fault.
//
//`cpuId` filtra: solo destruye zombies cuyo `deathCpu` == este CPU. Los
//encolados por otros CPUs quedan en la cola hasta que su CPU dueño los reap
//(en su próximo context switch). Evita el race cross-CPU con TLB stale.
void ThreadManager::reapZombies(int cpuId) {
    Thread* keep[16];
    int nk = 0;
    while (nk < 16) {
        Thread* t = zombieThreads.removeFirst();
        if (!t) break;
        if (t->deathCpu == cpuId) {
            delete t;
        } else {
            keep[nk++] = t;
        }
    }
    //Re-encolar los que no eran nuestros (batch). El orden entre CPUs no
    //importa; cada CPU los verá en su próximo reap.
    for (int i = 0; i < nk; i++) zombieThreads.add(keep[i]);
}
