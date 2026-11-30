#include "adminProcess.h"
#include "../../score.h"
#include "../abi/AdminProcessAbi.h"
#include "../../object/IProcessHandleTable.h"
#include "../../object/handleids.h"
#include "../../../contracts/object/IProcessHandleObject.h"
#include "../../sync/ISemaphoreObject.h"
#include "../../process/ElfImageBuilder.h"
#include "../../process/Process.h"
#include "../../process/AdminProcess.h"
#include "../../ipc/IMessageQueueIPC.h"

extern KernelCore core;

u32 handleAdminProcess(SyscallContext *ctx, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5) {
    Thread* run = ctx->thread;
    switch ((int) p1) {
        case cmpExecV: {
            //p2=path, p3=argv, p4=ExecOptions* (opcional).
            char*  fileName = (char*)  p2;
            char** argv     = (char**) p3;
            ExecOptions* opts = (ExecOptions*) p4;
            int argc = 0;
            if (argv != 0) {
                char** ptrArg = argv;
                while (*ptrArg++) argc++;
            }
            //Uniforme con cmfOpen: VFS resuelve el mount, handles table gobierna lifecycle.
            IProcessHandleObject* h = core.fileSystem.openAsHandle(fileName, FILE_R);
            if (!h) return (u32)-1;
            int fd = run->process->handles->add(h);
            if (fd < 0) { h->release(); return (u32)-1; }

            //Handles para stdin/stdout/stderr del hijo:
            //  - Con opts: usa los fds indicados por el caller (execv_io) del padre.
            //  - Sin opts: el hijo nace sin stdio. Es responsabilidad del padre pasar
            //    fds explicitos via execv_io — el kernel no hereda automaticamente.
            IProcessHandleObject* pStdin  = 0;
            IProcessHandleObject* pStdout = 0;
            IProcessHandleObject* pStderr = 0;
            if (opts) {
                pStdin  = run->process->handles->get(opts->stdinFd);
                pStdout = run->process->handles->get(opts->stdoutFd);
                pStderr = run->process->handles->get(opts->stderrFd);
                if (pStdin)  pStdin->retain();
                if (pStdout) pStdout->retain();
                if (pStderr) pStderr->retain();
            }

            int size = h->getSize();
            ElfImageBuilder builder(h, argc, argv);
            int pid = core.adminProcess.createProcess(&builder, priorityNormal);
            core.log.printf("[execv] LOADED file=%s pid=%i size=%i/n", fileName, pid, size);

            //Instalar fds heredados en el hijo antes de que su thread arranque.
            if (pid > 0) {
                Process* child = core.adminProcess.getProcess(pid);
                if (child) {
                    child->setStdio(pStdin, pStdout, pStderr);
                } else {
                    if (pStdin)  pStdin->release();
                    if (pStdout) pStdout->release();
                    if (pStderr) pStderr->release();
                }
            } else {
                if (pStdin)  pStdin->release();
                if (pStdout) pStdout->release();
                if (pStderr) pStderr->release();
            }

            run->process->handles->close(fd);
            return (u32) pid;
        }
        case cmpExit: {
            int myPid = run->process->getpid();
            run->process->setExitCode((int) p2);
            core.log.printf("[exit] pid=%i status=%i /n", myPid, (int) p2);
            //Notificar a cualquier padre bloqueado en waitpid ANTES de morir.
            core.syncService.notify(WAIT_PROCESS_EXIT, (u32) myPid);
            core.adminProcess.killCurrentProcess();
            return 0;   //dead code: killCurrentProcess no retorna
        }
        case cmpWaitPid: {
            //p2 = pid del hijo a esperar. Bloquea via wait/notify hasta que
            //el proceso muera. Return siempre 0 (MVP: sin propagacion de
            //exit code). El notify llega desde cmpExit del hijo.
            int pid = (int) p2;
            while (core.adminProcess.getProcess(pid) != 0) {
                core.syncService.wait(run, WAIT_PROCESS_EXIT, (u32) pid);
                //Re-check: al despertar puede ser un notify espurio o de otro
                //waiter. Loop hasta que getProcess devuelva null (proceso muerto).
            }
            return 0;
        }
        case cmpSrbk:
            return (u32) run->process->sbrk((int) p2);
        case cmpCreateThread:
            //p2 = trampoline_eip, p3 = start_routine, p4 = arg
            return (u32) run->process->addThread((u32) p2, (u32) p3, (u32) p4);
        case cmpKillThread:
            //Semantica pthread: retval sentinel 0, notify a joiners que esperen.
            return core.threadService.cancelThread((int) p2, 0) ? 0 : (u32)-1;
        case cmpExitThread:
            //pthread_exit — captura retval, wake joiner, noreturn.
            core.threadService.exitCurrentThread((void*) p2);
            return 0;   //dead code
        case cmpJoinThread: {
            void* rv = 0;
            bool ok = core.threadService.joinThread((int) p2, &rv);
            if (!ok) return (u32)-1;
            if (p3) *(void**) p3 = rv;
            return 0;
        }
        case cmpDetachThread:
            return core.threadService.detachThread((int) p2) ? 0 : (u32)-1;
        case cmpGetThreadId:
            return (u32) run->gettid();
        case cmpYieldThread:
            core.threadService.yield();
            return 0;
        case cmpCondWait: {
            //p2 = cond_addr, p3 = mutex_sem_fd. Resolvemos fd → sem aqui.
            IProcessHandleObject* h = run->process->handles->get((int) p3);
            if (!h) return (u32)-1;
            ISemaphoreObject* sem = (ISemaphoreObject*) h->queryInterface(IID_HANDLE_SEMAPHORE);
            if (!sem) return (u32)-1;
            return core.syncService.condWait((u32) p2, sem) ? 0 : (u32)-1;
        }
        case cmpCondSignal:
            core.syncService.condSignal((u32) p2);
            return 0;
        case cmpCondBroadcast:
            core.syncService.condBroadcast((u32) p2);
            return 0;
        case cmpSendCommand: {
            if ((int) p3 == run->process->getpid()) return 0;  //no enviar a si mismo
            IPCMessage msg{ (u32) p2, (u32) run->process->getpid(), (u32) p4, (u32) p5 };
            return (u32) core.ipcService.sendMessage((int) p3, msg);
        }
        case cmpGetCommand: {
            IPCMessage msg;
            if (!core.ipcService.receiveMessage(msg)) return (u32)-1;
            *(u32*) p2 = msg.type;
            *(u32*) p3 = msg.senderPid;
            *(u32*) p4 = msg.data0;
            *(u32*) p5 = msg.data1;
            return 0;
        }
        case cmpGetPid:
            return (u32) run->process->getpid();
        case cmpReadBufferIPC: {
            Process* process = core.adminProcess.getProcess((int) p2);
            if (process == 0) return 0;
            return process->ipcBuffer->read((int) p4, (void*) p3, (int) p5) ? p5 : 0;
        }
        case cmpWriteBufferIPC: {
            Process* process = core.adminProcess.getProcess((int) p2);
            if (process == 0) return 0;
            return process->ipcBuffer->write((int) p4, (void*) p3, (int) p5) ? p5 : 0;
        }
        case cmpSleep:
            core.adminProcess.sleep(run, (u32) p2);
            return 0;
        default: return 0;
    }
}
