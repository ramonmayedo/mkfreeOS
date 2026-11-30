#ifndef MESSAGEQUEUEIPC_H
#define MESSAGEQUEUEIPC_H
#include "IMessageQueueIPC.h"
#include "../../libs/collections/List.h"
#include "../../libs/collections/LockedList.h"

//Fwd de la clase interna — impl vive en el .cc.
class ProcessMailbox;

class MessageQueueIpc : public IMessageQueueIPC {
public:
    MessageQueueIpc();
    ~MessageQueueIpc();
    void initialize();

    int  send(int receiverPid, const IPCMessage& msg) override;
    bool receive(int receiverPid, IPCMessage& msg) override;
    bool hasMessage(int receiverPid) override;

private:
    //Fix SMP (Fase 4d): LockedList protege iteracion vs add concurrente.
    //getOrCreate usa double-checked locking para evitar dos mailboxes con
    //el mismo pid.
    LockedList<ProcessMailbox*>* mailboxes;
    ProcessMailbox* getOrCreate(int pid);
    ProcessMailbox* find(int pid);
};

#endif
