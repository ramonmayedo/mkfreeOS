#include "filesystem.h"
#include "../../score.h"
#include "../../vfs/VirtualFileSystem.h"
#include "../../vfs/IDirectoryObject.h"
#include "../../object/handleids.h"
#include "../../process/Process.h"
#include "../../process/AdminProcess.h"
#include "../../process/IWaitManager.h"
#include "../../object/IProcessHandleTable.h"
#include "../../../contracts/object/IProcessHandleObject.h"
#include "../../../contracts/filesystem/IFileSystem.h"
#include "../../../defines/fcntl.h"
#include "../../../defines/errno.h"

extern KernelCore core;

//Opcodes de sysFileSystem. Duplicado en userspace (library/code/stdio.cc,
//dirent.cc). Cualquier cambio aqui debe reflejarse alli o rompe el ABI.
namespace {
enum commandFileSystem {
    cmfCreateDir = 1, cmfDeleteFile = 2, cmfDeleteFolder = 3, cmfRenameFile = 4, cmfMoveFile = 5,
    cmfOpen = 6, cmfRead = 7, cmfWrite = 8, cmfClose = 9, cmfGetEntDir = 10, cmfLSeek = 11,
    cmfIoctl = 12, cmfRewindDir = 13
};

//Resuelve fd -> handle -> IDirectoryObject. Centraliza el patron para no
//duplicarlo en cada op de directorio (paralelo al getSemaphore del semaforo).
static IDirectoryObject* getDirectory(Process* p, u32 fd) {
    IProcessHandleObject* h = p->handles->get(fd);
    if (!h) return nullptr;
    return (IDirectoryObject*) h->queryInterface(IID_HANDLE_DIRECTORY);
}
}

u32 handleFilesystem(SyscallContext *ctx, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) {
    Process* process = ctx->process;
    switch (p1) {
        //Ops de namespace — el root dispatchea al mount que corresponda.
        case cmfCreateDir:    return core.fileSystem.mkdir ((const char*) p2)                       ? 0 : 1;
        case cmfDeleteFile:   return core.fileSystem.remove((const char*) p2)                       ? 0 : 1;
        case cmfDeleteFolder: return core.fileSystem.remove((const char*) p2)                       ? 0 : 1;
        case cmfRenameFile:   return core.fileSystem.rename((const char*) p2, (const char*) p3)     ? 0 : 1;
        case cmfMoveFile:     return core.fileSystem.rename((const char*) p2, (const char*) p3)     ? 0 : 1;
        case cmfOpen: {
            //Uniforme: el router elige el mount correcto (file / device / system alias).
            IProcessHandleObject* h = core.fileSystem.openAsHandle((const char*) p2, (int) p3);
            if (!h) return (u32)-1;                        //POSIX: -1 en error (fd 0 es valido)
            h->openFlags = (int) p3;
            return (u32) process->handles->add(h);
        }
        case cmfRead: {
            IProcessHandleObject* h = process->handles->get(p2);
            if (!h) return (u32)-1;
            while (true) {
                int result = h->read((void*) p3, (u32) p4);
                if (result != DEV_WAIT) return (u32) result;
                if (h->openFlags & O_NONBLOCK) return (u32)(-EAGAIN);
                int token = h->waitObject();
                if (token < 0) return (u32)(-EAGAIN);
                core.syncService.wait(core.schedulerService.current(), WAIT_INPUT, (u32) token);
            }
        }
        case cmfWrite: {
            IProcessHandleObject* h = process->handles->get(p2);
            if (!h) return (u32)-1;
            return (u32) h->write((void*) p3, (u32) p4);
        }
        case cmfClose: {
            return (u32)(process->handles->close(p2) ? p2 : 0);
        }
        case cmfLSeek: {
            IProcessHandleObject* h = process->handles->get(p2);
            if (!h) return (u32)-1;
            return (u32) h->seek((int) p3, (int) p4);
        }
        case cmfGetEntDir: {
            IDirectoryObject* d = getDirectory(process, p2);
            if (!d) return 0;
            return (u32)(d->readDir((FileEntry*) p3) ? 1 : 0);
        }
        case cmfRewindDir: {
            IDirectoryObject* d = getDirectory(process, p2);
            if (!d) return (u32)-1;
            return d->rewind() ? 0 : (u32)-1;
        }
        case cmfIoctl: {
            IProcessHandleObject* h = process->handles->get(p2);
            if (!h) return (u32)-1;
            return (u32) h->ioctl((u32) p3, (void*) p4);
        }
        default: return 0;
    }
}
