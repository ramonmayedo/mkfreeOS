#include "installDrivers.h"
#include "installPlatformDevices.h"   //extern ataProtocol / atapiProtocol / ps2Controller
#include "../core/memory/KernelMemoryManager.h"   //kernelMemory (implementa IMemoryManagerPublic)
#include "../core/score.h"                          //KernelCore core (para &core.inputManager, &core.interruptManager)
#include "../contracts/managers/IDeviceManagerPublic.h"
#include "../device/system/input/SystemKeyboardDevice.h"
#include "../device/system/input/SystemMouseDevice.h"
#include "../device/system/video/SystemVideoDevice.h"
#include "../drivers/video/bochs/BxVgaDriver.h"
#include "../drivers/storage/ide/IdeDiskDriver.h"
#include "../drivers/storage/ide/IdeAtapiCdDriver.h"
#include "../drivers/ps2/keyboard/PS2KeyboardDriver.h"
#include "../drivers/ps2/mouse/PS2MouseDriver.h"

extern KernelCore core;

//Drivers subscribers (nivel 2) + system virtual devices — instancias unicas,
//lifetime = kernel. Los system devices toman IInputManagerPublic* del inputManager.
BxVgaDriver          bxvgaDriver(kernelMemory);
IdeDiskDriver        diskDriver(&ataProtocol);
IdeAtapiCdDriver     cdDriver(&atapiProtocol);
PS2KeyboardDriver    ps2KeyboardDriver(&core.interruptManager);
PS2MouseDriver       ps2MouseDriver(&core.interruptManager);
SystemKeyboardDevice systemKeyboard(&core.inputManager);
SystemMouseDevice    systemMouse(&core.inputManager);
SystemVideoDevice    systemVideo(&core.videoManager);

void installDrivers(IDeviceManagerPublic* dm) {
    dm->subscribe(&bxvgaDriver);        //matchea PCI Bochs → BochsVgaDevice
    dm->subscribe(&diskDriver);         //matchea IIdeDevice Ata   → IdeDiskDevice
    dm->subscribe(&cdDriver);           //matchea IIdeDevice Atapi → IdeAtapiCdDevice
    dm->subscribe(&ps2KeyboardDriver);  //matchea IPS2Device Keyboard → PS2KeyboardDevice
    dm->subscribe(&ps2MouseDriver);     //matchea IPS2Device Mouse    → PS2MouseDevice
    dm->addDevice(&systemKeyboard);     //publica dev/input/keyboard → KeyboardObject via inputManager
    dm->addDevice(&systemMouse);        //publica dev/input/mouse    → MouseObject via inputManager
    dm->addDevice(&systemVideo);        //publica dev/video/primary  → VideoDeviceObject(videoManager->getPrimary())
}
