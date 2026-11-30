#ifndef MAILBOXIPC_H
#define MAILBOXIPC_H
#include <stddef.h>

//Buzon IPC per-proceso. Cada proceso mkfree tiene UN buzon (kernel-page,
//byte-buffer) accesible por otros procesos. `send(pid, msg, size)` deposita
//bytes en el buzon de `pid`. `receive(msg, size)` lee desde el propio buzon
//del caller (getpid()). La sincronizacion externa (msgsnd/msgrcv sobre
//<sys/msg.h>) es responsabilidad del caller — este subsistema solo copia bytes.
class MailboxIPC {
public:
    int send   (int pid, const void *msg, size_t size);
    int receive(         void       *msg, size_t size);
};

#endif
