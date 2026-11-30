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

#include "kernel.h"
#include "process/ElfImageBuilder.h"
#include "../contracts/object/IProcessHandleObject.h"
#include "score.h"
#include "KernelState.h"
#include "../core/memory/VirtualMemory.h"
#include "../core/memory/KernelMemoryManager.h"
#include "../core/memory/ProcessMemoryManager.h"
#include "../drivers/bus/ide/IdeController.h"
#include "../init/installPlatformDevices.h"
#include "../init/installDrivers.h"
#include "../architecture/arch.h"

extern KernelCore core;
extern Arch arch;

// Fase post-managers que requiere scheduler activo (para que BlockManager
// use el path async DMA en probes MBR/FAT). Corre como kernel task; el hilo
// de boot le cede el control con schedule() al final de kernel().
static void boot_finalize(void *)
{
    core.log.printf("[BF] enter cpu=%i /n", arch.cpu->currentCpuId());
    ClockMap dt = core.clock.get();
    core.console.printf("MKFREE kernel ready  h:%i m:%i s:%i /n", dt.hour, dt.minute, dt.second);
    core.console.printf("MKFREE kernel ready  y:%i m:%i d:%i /n", dt.year, dt.month, dt.day);

    core.log.printf("[BF] pre storageManager.start /n");
    //Scheduler activo aqui — necesario para async DMA en MBR/FAT probes.
    //storageManager.start() dispara blockManager.start(), que notifica a
    //partitionManager sobre los discos ya capturados (setup se hizo en start()).
    core.storageManager.start();
    core.log.printf("[BF] post storageManager.start /n");

    //Fix SMP: BlockManager::start() retorna despues de notificar subscribers,
    //pero los probes MBR/FAT corren async (DMA + wait). Antes de Fase 3/4
    //el timing "ganaba la carrera" por azar; ahora (con IRQs off por spinlocks
    //nested) los probes tardan diferente y a veces volume 'a' no esta
    //montado al llegar aca -> openAsHandle fallaba -> kernelStop.
    //Retry-with-sleep hasta 3s. Deuda: implementar storageManager.waitReady().
    int volSel = -1;
    Thread* self = core.schedulerService.current();
    int retry;
    for (retry = 0; retry < 300; retry++) {   //300 * 10ms = 3s max
        volSel = core.volumeManager.selectVolume('a');
        if (volSel != -1) break;
        core.adminProcess.sleep(self, 10);
    }
    if (volSel == -1) {
        core.log.kernelStop("KERNEL volume 'a' not mounted after 3s /n");
        while (1) ;
    }
    core.log.printf("[BF] volume 'a' ready after %i retries /n", retry);

    core.console.printf("Volume selected [a] /n");
    VolumeInfo *infoMedia = core.volumeManager.getInfoVolume('a');
    if (infoMedia) {
        core.console.printf("label=%s /n", infoMedia->labelVolume);
        core.console.printf("type=%s /n", infoMedia->labelType);
        core.console.printf("oem=%s /n", infoMedia->labelOem);
        core.console.printf("size=%i MB /n", infoMedia->size / 1048576);
    }

    IProcessHandleObject *initFile =
        core.fileSystem.openAsHandle("a/system/bin/init.elf", FILE_R);
    if (!initFile)
    {
        core.log.kernelStop("KERNEL init.elf not found /n");
        while (1)
            ;
    }
    char **arg = 0;
    ElfImageBuilder builder(initFile, 0, arg);
    core.adminProcess.createProcess(&builder, priorityVeryLow);
    initFile->release();

    core.threadService.killCurrentThread();
    while (1)
        ;
}

// Secuencia de arranque — dictada por core. El bootloader (entry.asm) salta aqui
// tras los ctors globales.
void start()
{
    archBootstrap();
    arch.cpu->initialize();
    virtualMemory->initialize();
    kernelMemory->initialize();
    processMemory->initialize();
    
    arch.cpu->initializeTimer();

    core.deviceManager.initialize();

    core.videoManager.initialize();
    core.deviceManager.subscribe(&core.videoManager);

    core.inputManager.initialize();
    core.deviceManager.subscribe(&core.inputManager);

    core.deviceManager.subscribe(&core.clock);

    core.blockManager.initialize();
    core.deviceManager.subscribe(&core.blockManager);

    core.busManager.initialize(&core.deviceManager);
    core.deviceManager.subscribe(&core.busManager);   //captura IBus (PCI, ...)

    arch.cpu->initializeSMP();

    core.storageManager.initialize();                 //setup: subscribe partitionManager + registra drivers
    installDrivers(&core.deviceManager);              //subscribers antes de publicar
    installPlatformDevices(&core.deviceManager);      //CPU + PCI + IDE + Vga + RtcCmos
    core.busManager.scanBuses();                       //pci.scan + ide.scan → BlockManager captura silencioso
    //MBR probes se disparan en boot_finalize via storageManager.start() (scheduler activo).

    core.kernelServices.init(&core.clock);

    core.console.initialize();

    core.fileSystem.initialize();
 
    core.deviceNamespace.initialize(&core.fileSystem);
    core.processNamespace.initialize(&core.fileSystem);
    core.sysNamespace.initialize(&core.fileSystem);

    core.adminProcess.initialize();
    arch.eventHandler = &core.adminProcess;
    arch.interrupt->initialize();
    arch.cpu->initializeCPUs();
    arch.cpu->startKernel();

    //Punto de activación de concurrencia: de aquí en adelante, los allocators
    //adquieren SpinlockIrq. Antes de esta línea, el flow secuencial de start()
    //garantiza single-thread invariant. IDT y arch.interrupt ya están
    //inicializados en este punto, por lo que cli/sti internos del SpinlockIrq
    //(que hacen sti unconditional en unlock) son seguros.
    virtualMemory->enableConcurrency();          //g_phys/kernelPagePool/kernelHeap allocators
    kernelMemory->enableConcurrency();           //g_mmio/g_dma allocators
    processMemory->shared()->enableConcurrency();//g_sharedAlloc
    core.deviceManager.enableConcurrency();      //subscribers/devices/families
    core.malloc.enableConcurrency();

    kernel();
}

void kernel()
{
    // Ceder al scheduler. Todo lo pesado (storage + init.elf) corre en el
    // kernel task boot_finalize con scheduler activo -> BlockManager va por
    // async DMA en los probes.
    core.adminProcess.createKernelTask(boot_finalize, nullptr, priorityNormal);
    core.schedulerService.schedule(); // transferir; nunca vuelve aqui
    while (1)
        ;
}
