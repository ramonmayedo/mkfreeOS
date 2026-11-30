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

#ifndef PROCESS_H
#define PROCESS_H
#include "../../defines/types.h"
#include "ProcessTypes.h"
#include "../../libs/collections/List.h"
#include "../../core/memory/ProcessAddressSpace.h"
#include "../ipc/IProcessIPCBuffer.h"

class IProcessImage;
class IProcessHandleTable;
class IProcessHandleObject;
class Thread;   //forward — threadTerminated() acepta Thread* pero no lo referencia inline

class Process {
public:
    Process(IProcessImage* img, int apid, int apriority);
    //Kernel process: sin imagen, sin thread interno, addressSpace=nullptr
    //(kernel siempre mapeado en cualquier AS activo). Base para kernel tasks.
    Process(int apid, int apriority);
    int getpid();
    int getPriority() const { return priority; }
    void setParent(Process *aparent);
    Process *getParent();
    int addProcessChild(Process *achild);
    int deleteProcessChild(Process *achild);
    int sendState(int acommand, u32 filtro);
    void onActivate();
    void onDesactivate();
    ProcessData image;
    ProcessAddressSpace *addressSpace;
    IProcessIPCBuffer *ipcBuffer;
    IProcessHandleTable *handles;
    int priority;
    u64 cpuTicks;
    u64 getCpuTicks() const { return cpuTicks; }
    //pthread: crea un thread nuevo. La pila recibe (arg0, arg1) en cdecl para
    //que el trampoline userspace los reciba como parametros formales.
    int addThread(u32 eip, u32 arg0, u32 arg1);
    void* sbrk(int increment);
    //Reemplaza handles 0/1/2 con los pasados. Usado por execv_io para
    //redirigir stdin/stdout/stderr del hijo. Cierra los defaults antes.
    //Los caller deben haber retenido cada handle (una ref por posicion).
    void setStdio(IProcessHandleObject* in, IProcessHandleObject* out, IProcessHandleObject* err);
    void setExitCode(int code) { exitCode = code; }
    int  getExitCode() const   { return exitCode; }
    //Llamado por Thread::terminate cuando el thread deja de participar en
    //el proceso. Decrementa aliveThreads. Si el resultado es 0 y state ==
    //PROCESS_DYING → dispara becomeZombie(). En estado RUNNING (clean exit
    //aún no coordinado) sólo decrementa — el path fatal via killCurrent
    //hace la transición a DYING antes.
    void threadTerminated(Thread* t);
    //Transición atómica DYING → ZOMBIE + encolar en ProcessManager::
    //zombieProcesses para reap diferido. NO hace delete this.
    void becomeZombie();
    //Getter del estado atómico. Para lectores defensivos que quieran
    //rechazar operaciones sobre un proceso muriendo.
    u32  getState() const { return state; }
    //CAS atómico RUNNING → DYING. Retorna true si esta llamada ganó la
    //transición (el caller es el destructor único). Serializa cross-CPU
    //la entrada a killCurrentProcess sobre el mismo Process.
    bool tryStartDying();
    ~Process();

private:
    u32 pid;
    List<Process*> processChild;
    Process *processParent;
    int type;
    int exitCode;      //status pasado a exit(); 0 por default
    //Estado atómico ProcessState (RUNNING/DYING/ZOMBIE). Modificado sólo
    //via CAS (killCurrentProcess RUNNING→DYING, becomeZombie DYING→ZOMBIE).
    volatile u32 state;
    //Threads del proceso aún participantes (no reaped lógicamente).
    //Increment en addThread, decrement en threadTerminated.
    volatile u32 aliveThreads;
    int deleteAllProcessChild();
};

#endif

