add_subdirectory(bus/ps2)

# Sources planos del drivers/makefile (concreto: IDE + video/vga + ps2 + rtc + pci)
target_sources(kernel PRIVATE
    bus/ide/IdeController.cc
    bus/ide/IdeChannel.cc
    bus/ide/IdeDevice.cc
    bus/ide/IdeBusMaster.cc
    bus/ide/IdeAtaProtocol.cc
    bus/ide/IdeAtapiProtocol.cc
    storage/ide/IdeDiskDevice.cc
    storage/ide/IdeDiskDriver.cc
    storage/ide/IdeAtapiCdDevice.cc
    storage/ide/IdeAtapiCdDriver.cc
    video/vga/Vga.cc
    video/vga/RegisterVga.cc
    video/vga/videomode/Mode320x200x256.cc
    video/vga/videomode/ModeText80x25x16.cc
    video/vga/videomode/Mode720x480x4.cc
    video/fonts/lucidaconsole.asm
    video/fonts/systembyte.asm
    video/fonts/basic.asm
    video/vga/palette/palette256.asm
    ps2/keyboard/PS2KeyboardDriver.cc
    ps2/keyboard/PS2KeyboardDevice.cc
    ps2/keyboard/PS2KeyboardDecoder.cc
    ps2/keyboard/PS2ScancodeMap.cc
    ps2/mouse/PS2MouseDriver.cc
    ps2/mouse/PS2MouseDevice.cc
    ps2/mouse/PS2MouseDecoder.cc
    rtc/RtcCmos.cc
    video/bochs/BxVgaDriver.cc
    video/bochs/BochsVgaDevice.cc
    bus/pci/Pci.cc
    bus/pci/PciDevice.cc
)
