#include "../includes/mailboxipc.h"
#include "../includes/syscall.h"
#include "../includes/unistd.h"       //getpid
#include "../includes/sys/types.h"

//Subcomandos del handler sysAdminProcess. Los slots 10/11 los ocupa hoy el
//byte-buffer per-proceso del kernel (process->ipcBuffer->read/write) — aqui
//los usamos como transporte de buzones. Renombrar el ABI del kernel a
//cmpMailbox* queda para otra iter (ver AdminProcessAbi.h).
enum commandAdminProcessMailbox {
    cmpMailboxReceive = 10,
    cmpMailboxSend    = 11
};

int MailboxIPC::send(int pid, const void *msg, size_t size) {
    return (int) sysCall_5(sysAdminProcess, cmpMailboxSend,
                           (u32) pid, (uintptr_t) msg, 0, (u32) size);
}

int MailboxIPC::receive(void *msg, size_t size) {
    return (int) sysCall_5(sysAdminProcess, cmpMailboxReceive,
                           (u32) getpid(), (uintptr_t) msg, 0, (u32) size);
}
