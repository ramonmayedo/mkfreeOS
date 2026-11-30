#ifndef PROCESSMANAGER_H
#define PROCESSMANAGER_H
#include "../../libs/collections/LockedList.h"
#include "Process.h"

class IProcessImage;

//Directorio + ciclo de vida de procesos.
//No conoce al scheduler ni a threads. Cross-cutting (matar procesos, cascade
//a threads) queda en AdminProcess.
class ProcessManager {
public:
    void      initialize();

    //Crea Process a partir de una imagen ya materializada + lo registra.
    //Retorna el Process creado, con pid asignado.
    Process* create(IProcessImage* image, int priority);

    Process* getByPid(int pid);
    void      unregisterProcess(Process* p);

    int       count();
    Process* getItem(int i);

    //Encola un Process en estado ZOMBIE. Llamado por Process::becomeZombie.
    //El reap real (delete Process) lo hace reapZombies() desde tick.
    void      enqueueZombie(Process* p);
    //Libera todos los Process encolados como ZOMBIE. Invocado desde
    //AdminProcess::tick() — fuera del path de Thread::terminate para
    //evitar el ciclo parent-destroyed-by-child.
    void      reapZombies();

    //Fix SMP (Fase 4c): expone lock manual del processList para que los
    //generadores de /proc puedan hacer snapshot batch bajo un solo
    //critical section (evita UAF si un proceso muere entre count() y
    //getItem() individuales).
    void            lockList()   { processList.lock(); }
    void            unlockList() { processList.unlock(); }
    List<Process*>& rawList()    { return processList.unlocked(); }

private:
    //LockedList<T> protege con SpinlockIrq internamente — safe con IRQ y con
    //multiples CPUs concurrentes ejecutando exec/exit sobre la tabla global.
    LockedList<Process*> processList;
    //Zombie list — Process en estado ZOMBIE esperando reap. Encolados por
    //Process::becomeZombie, drenados por reapZombies desde tick.
    LockedList<Process*> zombieProcesses;
    //Contador atomico de pid via arch.atomic->fetchAddOrdered — evita que dos
    //spawns concurrentes obtengan el mismo pid.
    volatile u32          pid;
};

#endif
