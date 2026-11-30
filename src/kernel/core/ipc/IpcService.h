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

#ifndef IPC_SERVICE_H
#define IPC_SERVICE_H

#include "MessageQueueIpc.h"

class ProcessManager;
class SyncService;
class SchedulerService;

//Servicio IPC: send/receive de mensajes con bloqueo por WAIT_IPC_MESSAGE.
class IpcService {
public:
    void initialize(MessageQueueIpc* q, ProcessManager* pm,
                    SyncService* sync, SchedulerService* schedSvc);

    int  sendMessage      (int receiverPid, const IPCMessage& msg);
    bool receiveMessage   (IPCMessage& msg);
    void wakeMessageWaiter(int receiverPid);

private:
    MessageQueueIpc*  ipc;
    ProcessManager*   processes;
    SyncService*      sync;
    SchedulerService* schedSvc;
};

#endif
