#include "ProcessHandleTable.h"
#include "../../contracts/object/IProcessHandleObject.h"
#include "../../architecture/arch.h"

extern Arch arch;

ProcessHandleTable::ProcessHandleTable() : nextId(HANDLE_FIRST_USER) {}

void ProcessHandleTable::initialize() {
    //LockedList se auto-inicializa (ctor default). nextId ya en el ctor.
}

int ProcessHandleTable::add(IProcessHandleObject* object, u32 rights, u32 flags) {
    //fetchAdd atomico — cero race en generacion de fd entre threads del proc.
    u32 id = arch.atomic->fetchAddOrdered(&nextId, 1, moSeqCst);
    entries.add(new HandleEntry{id, object, rights, flags});
    return (int) id;
}

int ProcessHandleTable::addAt(int id, IProcessHandleObject* object, u32 rights, u32 flags) {
    //Reserva de slot fijo: findByIdLocked + add bajo mismo lock para evitar
    //que otro thread nos gane el id entre check y add.
    entries.lock();
    if (findByIdLocked(id) != 0) {
        entries.unlock();
        return -1;
    }
    entries.unlocked().add(new HandleEntry{(u32) id, object, rights, flags});
    entries.unlock();
    //Avanzar nextId si el id fijado lo supera. Loop CAS-like para no pisarnos
    //con otro add() concurrente.
    u32 want = (u32) id + 1;
    while (true) {
        u32 cur = arch.atomic->load(&nextId, moRelaxed);
        if (want <= cur) break;
        u32 exp = cur;
        if (arch.atomic->cmpxchg(&nextId, &exp, want, moSeqCst, moRelaxed))
            break;
    }
    return id;
}

IProcessHandleObject* ProcessHandleTable::get(int id) {
    entries.lock();
    HandleEntry* e = findByIdLocked(id);
    IProcessHandleObject* obj = e ? e->object : 0;
    entries.unlock();
    return obj;
}

bool ProcessHandleTable::close(int id) {
    //Extraccion atomica bajo lock; close() del object corre FUERA para
    //evitar sleeping/heap dentro del critical section (mismo patron que
    //ThreadManager::reapZombies).
    entries.lock();
    HandleEntry* e = findByIdLocked(id);
    IProcessHandleObject* obj = 0;
    if (e) {
        obj = e->object;
        entries.unlocked().remove(e);
    }
    entries.unlock();
    if (!e) return false;
    obj->close();
    delete e;
    return true;
}

void ProcessHandleTable::closeAll() {
    //Drain: en cada iteracion sacamos UN entry bajo lock y lo cerramos fuera.
    while (true) {
        entries.lock();
        HandleEntry* e = 0;
        if (entries.unlocked().count() > 0) {
            e = entries.unlocked().getItem(0);
            entries.unlocked().remove(e);
        }
        entries.unlock();
        if (!e) break;
        e->object->close();
        delete e;
    }
}

int ProcessHandleTable::nextHandleId() {
    return (int) arch.atomic->load(&nextId, moRelaxed);
}

//Precondicion: caller tiene entries.lock() tomado.
ProcessHandleTable::HandleEntry* ProcessHandleTable::findByIdLocked(int id) {
    List<HandleEntry*>& snap = entries.unlocked();
    int n = snap.count();
    for (int i = 0; i < n; i++) {
        HandleEntry* e = snap.getItem(i);
        if ((int) e->id == id) return e;
    }
    return 0;
}
