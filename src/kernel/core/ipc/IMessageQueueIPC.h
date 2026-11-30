#ifndef IMESSAGEQUEUEIPC_H
#define IMESSAGEQUEUEIPC_H
#include "../../defines/types.h"

struct IPCMessage {
    u32 type;
    u32 senderPid;
    u32 data0;
    u32 data1;
};

//Cola de mensajes IPC kernel-wide, indexada por PID destino.
//Sin bloqueo interno: el despertar del thread receptor lo hace AdminProcess.
class IMessageQueueIPC {
public:
    virtual ~IMessageQueueIPC() {}
    //Encola msg para receiverPid. Retorna slot en la cola destino, o -1 si full.
    virtual int  send(int receiverPid, const IPCMessage& msg) = 0;
    //Extrae el primer mensaje de la cola de receiverPid. Retorna true si habia.
    virtual bool receive(int receiverPid, IPCMessage& msg) = 0;
    virtual bool hasMessage(int receiverPid) = 0;
};

#endif
