#ifndef SYS_MSG_H
#define SYS_MSG_H

#include <sys/types.h>
#include <stddef.h>

//POSIX SysV message queues — subset MVP para mkfree. El modelo:
//  * msqid == key == pid  → cada proceso tiene una "cola" implicita a su pid.
//  * msgsnd(pid, ...) envia un mensaje al proceso `pid`.
//  * msgrcv(getpid(), ...) recibe el proximo mensaje dirigido a este proceso.
//
//El kernel guarda una cola per-proceso en MessageQueueIpc. msgget es no-op
//que devuelve la key (no crea/destruye colas — el ciclo de vida esta atado
//al proceso). msgctl solo acepta IPC_RMID como no-op.

//Flags SysV. mkfree solo interpreta unos pocos hoy.
#define IPC_CREAT   01000
#define IPC_EXCL    02000
#define IPC_NOWAIT  04000
#define IPC_RMID    0
#define IPC_PRIVATE 0

//Payload SysV — el caller define el struct real. Solo importa que el layout
//empiece con `long mtype`. Para el protocolo GUI cliente<->server mkfree
//usa `struct mkfree_msg` (declarado en <mkfreewire.h>) como payload.
struct msgbuf {
    long mtype;
    char mtext[1];
};

//Stub — mkfree no expone estadisticas ni control real de la cola.
struct msqid_ds { int _reserved; };

#ifdef __cplusplus
extern "C" {
#endif

int      msgget(key_t key, int msgflg);
int      msgsnd(int msqid, const void *msgp, size_t msgsz, int msgflg);
ssize_t  msgrcv(int msqid, void *msgp, size_t msgsz, long msgtyp, int msgflg);
int      msgctl(int msqid, int cmd, struct msqid_ds *buf);

#ifdef __cplusplus
}
#endif

#endif
