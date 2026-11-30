#ifndef PROCESSHANDLETABLE_H
#define PROCESSHANDLETABLE_H
#include "IProcessHandleTable.h"
#include "../../libs/collections/LockedList.h"

class ProcessHandleTable : public IProcessHandleTable {
public:
    ProcessHandleTable();
    void initialize() override;

    int  add(IProcessHandleObject* object, u32 rights, u32 flags) override;
    int  addAt(int id, IProcessHandleObject* object, u32 rights, u32 flags) override;
    IProcessHandleObject* get(int id) override;
    bool close(int id) override;
    void closeAll() override;
    int  nextHandleId() override;

private:
    struct HandleEntry {
        u32                   id;
        IProcessHandleObject* object;
        u32                   rights;
        u32                   flags;
    };
    //Dos threads del mismo proceso pueden hacer open/close concurrente. Sin
    //lock, nextId++ era racy → dos threads recibian el mismo fd. LockedList
    //serializa mutaciones; nextId atomico garantiza id unico.
    LockedList<HandleEntry*> entries;
    volatile u32             nextId;

    HandleEntry* findByIdLocked(int id);   //precondicion: entries.lock() tomado
};

#endif
