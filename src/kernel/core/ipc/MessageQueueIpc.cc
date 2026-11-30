#include "MessageQueueIpc.h"

//Cola per-pid — detalle interno. NO expuesta en el header.
#define MAX_MESSAGES_PER_MAILBOX 30

//Sentinela reservada: slot vacio. Usuarios de la cola no pueden enviar
//mensajes con type == 0xFFFFFFFF. En la practica los `type` reales vienen
//de un enum syscall pequeno, sin colision posible.
static const u32 IPC_TYPE_EMPTY = 0xFFFFFFFFu;

//Fix SMP (Fase 4f): push/pop/hasAny bajo _lock. Sin lock, dos push
//concurrentes pueden encontrar el mismo slot vacio y pisar el primer
//mensaje; dos pop concurrentes pueden devolver el mismo mensaje.
//El uso actual (send single-shot desde un pid -> recv desde otro) rara
//vez pega, pero es la ultima race SMP-safety documentada en IPC.
class ProcessMailbox {
public:
    ProcessMailbox(int pid) : _pid(pid) {
        for (int i = 0; i < MAX_MESSAGES_PER_MAILBOX; i++) slots[i].type = IPC_TYPE_EMPTY;
    }
    int pid() { return _pid; }

    int push(const IPCMessage& msg) {
        LockGuard<SpinlockIrq> g(&_lock);
        for (int i = 0; i < MAX_MESSAGES_PER_MAILBOX; i++) {
            if (slots[i].type == IPC_TYPE_EMPTY) {
                slots[i] = msg;
                return i;
            }
        }
        return -1;
    }

    bool pop(IPCMessage& msg) {
        LockGuard<SpinlockIrq> g(&_lock);
        for (int i = 0; i < MAX_MESSAGES_PER_MAILBOX; i++) {
            if (slots[i].type != IPC_TYPE_EMPTY) {
                msg = slots[i];
                slots[i].type = IPC_TYPE_EMPTY;
                return true;
            }
        }
        return false;
    }

    bool hasAny() {
        LockGuard<SpinlockIrq> g(&_lock);
        for (int i = 0; i < MAX_MESSAGES_PER_MAILBOX; i++)
            if (slots[i].type != IPC_TYPE_EMPTY) return true;
        return false;
    }

private:
    int         _pid;
    IPCMessage  slots[MAX_MESSAGES_PER_MAILBOX];
    SpinlockIrq _lock;
};

MessageQueueIpc::MessageQueueIpc() : mailboxes(0) {}
MessageQueueIpc::~MessageQueueIpc() { delete mailboxes; }

void MessageQueueIpc::initialize() {
    mailboxes = new LockedList<ProcessMailbox*>;
}

int MessageQueueIpc::send(int pid, const IPCMessage& msg) {
    return getOrCreate(pid)->push(msg);
}

bool MessageQueueIpc::receive(int pid, IPCMessage& msg) {
    ProcessMailbox* m = find(pid);
    return m ? m->pop(msg) : false;
}

bool MessageQueueIpc::hasMessage(int pid) {
    ProcessMailbox* m = find(pid);
    return m ? m->hasAny() : false;
}

//Fix SMP (Fase 4d): double-checked locking. `find` sin lock (rapido si
//existe); si no existe, tomar lock, re-check (otro CPU pudo crearlo entre
//find y aca), y agregar bajo lock. Evita dos mailboxes para el mismo pid.
ProcessMailbox* MessageQueueIpc::getOrCreate(int pid) {
    ProcessMailbox* m = find(pid);
    if (m) return m;
    ProcessMailbox* candidate = new ProcessMailbox(pid);
    mailboxes->lock();
    List<ProcessMailbox*>& raw = mailboxes->unlocked();
    int n = raw.count();
    for (int i = 0; i < n; i++) {
        ProcessMailbox* existing = raw.getItem(i);
        if (existing->pid() == pid) {
            mailboxes->unlock();
            delete candidate;
            return existing;
        }
    }
    raw.add(candidate);
    mailboxes->unlock();
    return candidate;
}

//Fix SMP (Fase 4d): iteracion bajo batch lock — sin lock, un add
//concurrente puede invalidar el iterador.
ProcessMailbox* MessageQueueIpc::find(int pid) {
    mailboxes->lock();
    List<ProcessMailbox*>& raw = mailboxes->unlocked();
    ProcessMailbox* found = 0;
    int n = raw.count();
    for (int i = 0; i < n; i++) {
        ProcessMailbox* m = raw.getItem(i);
        if (m->pid() == pid) { found = m; break; }
    }
    mailboxes->unlock();
    return found;
}
