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

#include "IpcService.h"
#include "../process/Process.h"
#include "../process/ProcessManager.h"
#include "../process/Thread.h"
#include "../process/IWaitManager.h"
#include "../scheduler/SchedulerService.h"
#include "../sync/SyncService.h"

void IpcService::initialize(MessageQueueIpc* aq, ProcessManager* apm,
                            SyncService* async, SchedulerService* aschedSvc) {
    ipc       = aq;
    processes = apm;
    sync      = async;
    schedSvc  = aschedSvc;
}

//Data plane: encola msg. Luego notifica al waiter (si lo hay) mediante
//wakeMessageWaiter. Retorna slot >= 0 en exito, -1 si pid destino invalido
//o cola llena. Solo notifica si el encolado tuvo exito — evita wake espurio.
int IpcService::sendMessage(int receiverPid, const IPCMessage& msg) {
    if (!processes->getByPid(receiverPid)) return -1;
    int slot = ipc->send(receiverPid, msg);
    if (slot >= 0) wakeMessageWaiter(receiverPid);
    return slot;
}

//Control plane: despierta un thread del proceso receiver que este bloqueado
//esperando mensaje (WAIT_IPC_MESSAGE + object=receiverPid). No falla si no
//hay waiter — el mensaje ya esta en la cola y sera consumido por el proximo
//receive.
void IpcService::wakeMessageWaiter(int receiverPid) {
    sync->notify(WAIT_IPC_MESSAGE, (u32) receiverPid);
}

//Fix SMP lost-wakeup: usa waitUntil (CV-style) en vez de check-wait-check.
//El patron viejo tenia una ventana entre el primer `receive()` y el `wait()`
//donde un sender concurrente podia enqueue + notify sin waiter registrado
//-> wakeup perdido -> thread bloqueado forever.
struct _IpcRecvCtx { IMessageQueueIPC* ipc; int pid; };
static bool _ipcHasMessagePredicate(void* ud) {
    _IpcRecvCtx* c = (_IpcRecvCtx*) ud;
    return c->ipc->hasMessage(c->pid);
}
bool IpcService::receiveMessage(IPCMessage& msg) {
    Thread* run = schedSvc->current();
    u32 pid = run->process->getpid();
    _IpcRecvCtx ctx = { ipc, (int) pid };
    sync->waitUntil(WAIT_IPC_MESSAGE, pid, _ipcHasMessagePredicate, &ctx);
    return ipc->receive(pid, msg);
}
