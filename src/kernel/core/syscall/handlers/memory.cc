#include "memory.h"
#include "../abi/SharedMemoryAbi.h"
#include "../../memory/ProcessMemoryManager.h"
#include "../../memory/SharedMemoryManager.h"
#include "../../memory/SharedMemoryRegion.h"
#include "../../memory/SharedMemoryMapping.h"
#include "../../memory/ProcessAddressSpace.h"
#include "../../process/Process.h"

//SYNC WITH library/includes/sys/shm.h
#define IPC_CREAT   01000
#define IPC_STAT    2
#define IPC_RMID    0

u32 handleMemory(SyscallContext *ctx, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) {
    SharedMemoryManager* sm    = processMemory->shared();
    ProcessAddressSpace* space = ctx->process->addressSpace;
    switch (p1) {
        case cmsGetZone: {                    //shmget(key, size, flags)
            int key   = (int) p2;
            u32 size  = (u32) p3;
            int flags = (int) p4;
            SharedMemoryRegion* r = nullptr;
            if (key != 0) {                   //IPC_PRIVATE == 0 siempre crea
                r = sm->findByKey(key);
                if (!r && !(flags & IPC_CREAT)) return (u32) -1;
            }
            if (!r) r = sm->create(key, size);
            return r ? r->id() : (u32) -1;
        }
        case cmsSharedZone: {                 //shmat(id, &size_out)
            SharedMemoryRegion* r = sm->findById(p2);
            if (!r) return 0;
            SharedMemoryMapping* m = new SharedMemoryMapping(r, space);
            if (!m->attach()) { delete m; return 0; }
            space->sharedMappings->add(m);
            if (p3) *(u32*) p3 = r->bytes();
            return (u32) m->vaddr();
        }
        case cmsDetachZone: {                 //shmdt(addr)
            SharedMemoryMapping* m = space->findSharedMappingByAddr((void*) p2);
            if (!m) return (u32) -1;
            space->sharedMappings->remove(m);
            m->detach();                      //unmap + region->release (puede destruir)
            delete m;
            return 0;
        }
        case cmsCtlZone: {                    //shmctl(id, cmd, &buf)
            int cmd = (int) p3;
            if (cmd == IPC_RMID) return sm->destroy(p2) ? 0 : (u32) -1;
            if (cmd == IPC_STAT) {
                SharedMemoryRegion* r = sm->findById(p2);
                if (!r || !p4) return (u32) -1;
                *(u32*) p4 = r->bytes();
                return 0;
            }
            return (u32) -1;
        }
        default: return 0;
    }
}
