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

#ifndef SCORE_H
#define SCORE_H

//Servicios del sistema — instancia global 'core' accesible desde cualquier modulo.

#include "../core/memory/Malloc.h"
#include "device/input/InputManager.h"
#include "device/DeviceManager.h"
#include "time/Clock.h"
#include "../core/device/block/BlockManager.h"
#include "../core/vfs/PartitionManager.h"
#include "KernelServices.h"
#include "../core/vfs/FsManager.h"
#include "../core/vfs/VirtualFileSystem.h"
#include "../libs/string/kstring.h"
#include "../libs/string/kconversion.h"
#include "process/ElfLoader.h"
#include "syscall/SystemCall.h"
#include "device/console/TextConsoleRenderer.h"
#include "process/AdminProcess.h"
#include "process/ThreadService.h"
#include "scheduler/SchedulerService.h"
#include "sync/SyncService.h"
#include "ipc/IpcService.h"
#include "socket/SocketManager.h"
#include "../libs/collections/kmemory.h"
#include "device/console/Console.h"
#include "log/Log.h"
#include "interrupt/InterruptManager.h"
#include "device/BusManager.h"
#include "device/video/VideoManager.h"
#include "../core/vfs/VolumeManager.h"
#include "device/DeviceNamespace.h"
#include "process/ProcessNamespace.h"
#include "sys/SysNamespace.h"
#include "../core/device/block/cache/BlockCache.h"
#include "storage/StorageManager.h"

struct KernelCore {
    Malloc malloc;                //acceso a rutinas de malloc del kernel
    InputManager  inputManager;   //Cola central de eventos de input (keyboard, mouse, ...)
    DeviceManager deviceManager;  //Bus de dispositivos — desacopla drivers de managers
    Clock clock;                  //acceso al reloj
    BlockManager blockManager;    //Manager de dispositivos de bloque (HDD/SSD/CDROM/USB)
    PartitionManager partitionManager;   //Descubre particiones logicas (MBR/CDROM)
    KernelServices kernelServices;        //Servicios del kernel inyectados a los drivers de FS
    FsManager fsManager;                 //Detecta y monta filesystems sobre particiones
    VirtualFileSystem fileSystem;         //VFS: registro de IFileSystem* y open/read
    KString     string;            //Manejo de string
    KConversion conversion;        //Conversiones
    ElfLoader  elfLoader;         //Manejador de archivos ELF
    SystemCall systemCall;        //LLamadas al sistema
    TextConsoleRenderer textConsoleRenderer;   //Renderer de texto sobre IVideoDevice (extraido de Cgraphics)
    AdminProcess     adminProcess;    //Owner de managers; process lifecycle + timer + arch event handler
    SchedulerService schedulerService; //schedule() + current() + hasRunnable() + context switch
    SyncService      syncService;      //wait/notify + block/wake + cond
    ThreadService    threadService;    //Thread lifecycle (pthread: create/exit/join/detach/cancel/yield)
    IpcService       ipcService;       //sendMessage/receiveMessage/wakeMessageWaiter
    SocketManager    socketManager;    //AF_LOCAL/SOCK_STREAM sockets (bind/listen/accept/connect/send/recv)
    KMemory memory;                //Manejo de memoria
    Console console;              //Console del sistema — serializa stdout via Mutex. Antes Cpioscreen.
    Log log;                      //Log al puerto 0xE9 (Bochs/QEMU debugcon)
    InterruptManager interruptManager; //Fachada neutral que envuelve arch.interrupt
    BusManager busManager;        //Subscriber que agrupa IBus y dispara scan() en cada uno
    VideoManager videoManager;    //Manager arch-neutral de dispositivos de video
    VolumeManager   volumeManager;   //Mount/resolve de volumenes FS — backend de VolumeMount
    DeviceNamespace  deviceNamespace;  //IVirtualMount "dev/"
    ProcessNamespace processNamespace; //IVirtualMount "proc/"
    SysNamespace     sysNamespace;     //IVirtualMount "sys/"
    StorageManager  storageManager;   //Orquesta drivers de particion/FS + enumeracion de discos
};

#endif
