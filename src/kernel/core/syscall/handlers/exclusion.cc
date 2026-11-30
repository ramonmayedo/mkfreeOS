#include "exclusion.h"
#include "../../score.h"
#include "../abi/SemaphoreAbi.h"
#include "../../object/IProcessHandleTable.h"
#include "../../object/handleids.h"
#include "../../../contracts/object/IProcessHandleObject.h"
#include "../../sync/SemaphoreObject.h"
#include "../../sync/ISemaphoreObject.h"

//Resuelve fd userspace -> handle -> ISemaphoreObject. nullptr si fd invalido
//o el handle no es un semaforo. Centraliza el patron para no duplicarlo en
//cada subcomando de sysExclusion.
static ISemaphoreObject* getSemaphore(SyscallContext* ctx, int fd) {
    IProcessHandleObject* h = ctx->process->handles->get(fd);
    if (!h) return nullptr;
    return (ISemaphoreObject*) h->queryInterface(IID_HANDLE_SEMAPHORE);
}

u32 handleExclusion(SyscallContext *ctx, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) {
    (void) p4; (void) p5;
    switch (p1) {
        case cmeNewSemaphore: {
            SemaphoreObject* obj = new SemaphoreObject((int) p2);
            return (u32) ctx->process->handles->add(obj);
        }
        case cmeDelSemaphore:
            return ctx->process->handles->close((int) p2) ? 1 : 0;
        case cmeWaitSemaphore:
        case cmeSignalSemaphore: {
            ISemaphoreObject* sem = getSemaphore(ctx, (int) p2);
            if (!sem) return (u32)-1;
            if (p1 == cmeWaitSemaphore) sem->wait(); else sem->signal();
            return 0;
        }
        case cmeTryWaitSemaphore: {
            ISemaphoreObject* sem = getSemaphore(ctx, (int) p2);
            if (!sem) return (u32)-1;
            return sem->tryWait() ? 0 : (u32)-1;
        }
        case cmeGetValueSemaphore: {
            ISemaphoreObject* sem = getSemaphore(ctx, (int) p2);
            if (!sem) return (u32)-1;
            int* out = (int*) p3;
            if (!out) return (u32)-1;
            *out = sem->getValue();
            return 0;
        }
        default: return (u32)-1;
    }
}
