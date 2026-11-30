#include "ProcessManager.h"
#include "IProcessImage.h"
#include "../score.h"
#include "../../architecture/arch.h"

extern KernelCore core;
extern Arch       arch;

void ProcessManager::initialize() {
    //LockedList se auto-inicializa (ctor default llama _inner.initialize()).
    pid = 0;
}

Process* ProcessManager::create(IProcessImage* image, int priority) {
    //fetchAdd atomico → cero race en generacion de pid entre CPUs.
    u32 newPid = arch.atomic->fetchAddOrdered(&pid, 1, moSeqCst) + 1;
    Process* p = new Process(image, (int) newPid, priority);
    processList.add(p);
    return p;
}

Process* ProcessManager::getByPid(int apid) {
    //Batch walk bajo lock manual: evita tomar/soltar el spinlock por cada
    //getItem del loop. Cost del critical section = O(count) — aceptable
    //porque count usual es <20 procesos.
    processList.lock();
    List<Process*> &snap = processList.unlocked();
    Process* found = 0;
    int n = snap.count();
    for (int i = 0; i < n; i++) {
        Process* p = snap.getItem(i);
        if (p->getpid() == apid) { found = p; break; }
    }
    processList.unlock();
    return found;
}

void ProcessManager::unregisterProcess(Process* p) {
    processList.remove(p);
}

int ProcessManager::count() {
    return processList.count();
}

Process* ProcessManager::getItem(int i) {
    return processList.getItem(i);
}

void ProcessManager::enqueueZombie(Process* p) {
    zombieProcesses.add(p);
}

//Drena la zombie list — delete cada Process. Corre desde AdminProcess::tick,
//fuera de destructores de Thread para evitar el ciclo owner-destroyed-by-owned.
//removeFirst lockea internamente y suelta antes de retornar → el delete corre
//FUERA del lock (evita anidamiento zombie.lock → heap.lock).
void ProcessManager::reapZombies() {
    while (true) {
        Process* p = 0;
        zombieProcesses.lock();
        List<Process*>& raw = zombieProcesses.unlocked();
        if (raw.count() > 0) {
            p = raw.getItem(0);
            raw.remove(p);
        }
        zombieProcesses.unlock();
        if (!p) break;
        delete p;
    }
}
