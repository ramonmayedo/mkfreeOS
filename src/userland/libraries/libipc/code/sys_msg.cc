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

//SysV IPC message queues — rutea al canal de comandos del kernel
//(cmpSendCommand/cmpGetCommand). msqid == key == pid del proceso destino.
#include "../includes/sys/msg.h"
#include <mkfreewire.h>  //struct mkfree_msg (windowing/protocol/)
#include "../includes/syscall.h"
#include "../includes/sys/types.h"
#include "../includes/unistd.h"     //getpid

//SYNC con src/kernel/core/syscall/abi/AdminProcessAbi.h.
enum {
    cmpSendCommand = 6,
    cmpGetCommand  = 7
};

int msgget(key_t key, int msgflg) {
    (void) msgflg;
    //IPC_PRIVATE (0) → cola propia. Sino la key ES el msqid: es el pid destino.
    if (key == 0) return (int) getpid();
    return (int) key;
}

int msgsnd(int msqid, const void *msgp, size_t msgsz, int msgflg) {
    (void) msgflg;
    if (!msgp || msgsz < sizeof(int) * 3) return -1;
    //Vista del payload como mkfree_msg. mtype va aparte (no dentro de msgsz).
    const struct mkfree_msg* m = (const struct mkfree_msg*) msgp;
    //Ruteo: (cmd, receiver_pid, p1, p2). sender_pid lo captura el kernel.
    return (int) sysCall_5(sysAdminProcess, cmpSendCommand,
                           (u32) m->mtype, (u32) msqid,
                           (u32) m->parameter1, (u32) m->parameter2);
}

ssize_t msgrcv(int msqid, void *msgp, size_t msgsz, long msgtyp, int msgflg) {
    (void) msqid;   //el kernel siempre entrega los mensajes destinados al pid propio
    (void) msgflg;
    if (!msgp || msgsz < sizeof(int) * 3) return -1;
    struct mkfree_msg* m = (struct mkfree_msg*) msgp;
    int cmd = 0, sender = 0, p1 = 0, p2 = 0;
    int r = (int) sysCall_5(sysAdminProcess, cmpGetCommand,
                            (u32) (uintptr_t) &cmd,
                            (u32) (uintptr_t) &sender,
                            (u32) (uintptr_t) &p1,
                            (u32) (uintptr_t) &p2);
    if (r < 0) return -1;
    //POSIX: msgtyp>0 = solo tipo exacto; <0 = ≤ |msgtyp|. MVP: si el caller
    //filtra por tipo y el mensaje no coincide, retornamos -1 (no filtramos
    //en userspace ni reencolamos — el kernel no soporta peek).
    if (msgtyp > 0 && cmd != msgtyp)     return -1;
    if (msgtyp < 0 && cmd >  -msgtyp)    return -1;
    m->mtype       = cmd;
    m->sender_pid  = sender;
    m->parameter1  = p1;
    m->parameter2  = p2;
    return (ssize_t) (sizeof(int) * 3);   //bytes del payload (excluye mtype)
}

int msgctl(int msqid, int cmd, struct msqid_ds *buf) {
    (void) msqid; (void) buf;
    if (cmd == IPC_RMID) return 0;   //no-op — la cola vive con el proceso
    return -1;                        //otros comandos no soportados
}
