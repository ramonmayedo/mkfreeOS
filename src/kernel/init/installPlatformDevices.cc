#include "installPlatformDevices.h"
#include "../architecture/arch.h"
#include "../core/score.h"
#include "../core/memory/KernelMemoryManager.h"   //kernelMemory (implementa IMemoryManagerPublic)
#include "../contracts/managers/IDeviceManagerPublic.h"
#include "../drivers/bus/ide/IdeController.h"
#include "../drivers/video/vga/Vga.h"
#include "../drivers/rtc/RtcCmos.h"

extern Arch       arch;
extern KernelCore core;

//Devices de plataforma — instancias unicas, lifetime = kernel. Centralizadas
//aqui para evitar dispersion en KernelCore o alocaciones heap sin owner claro.
Pci               pci;
IdeAtaProtocol    ataProtocol;
IdeAtapiProtocol  atapiProtocol;
IdeController     ide;
Vga               vga;
RtcCmos           rtc;
Ps2Controller     ps2Controller;

void installPlatformDevices(IDeviceManagerPublic* dm) {
    dm->addDevice(arch.cpu->getDevice());   //CPU via arch layer
    dm->addDevice(&pci);                     //bus PCI — IDevice + IBus (busManager captura)
    atapiProtocol.init(&core.clock);         //inject IClock antes de cualquier probe ATAPI
    ataProtocol.init();                      //allocar Mutex::waitQueue post-Malloc
    ide.initialize(&core.clock, &ataProtocol, kernelMemory, &core.interruptManager);
    dm->addDevice(&ide);                     //bus IDE — IDevice + IBus (busManager captura)
    dm->addDevice(&vga);                     //VGA legacy
    dm->addDevice(&rtc);                     //Real-Time Clock CMOS
    ps2Controller.initialize();              //bring-up 8042 (aux port + IRQ2 config)
    dm->addDevice(&ps2Controller);           //bus PS/2 — IDevice + IBus (busManager captura, scan publica raw)
}
