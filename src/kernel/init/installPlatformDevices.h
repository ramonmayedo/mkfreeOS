#ifndef INSTALLPLATFORMDEVICES_H
#define INSTALLPLATFORMDEVICES_H
#include "../drivers/bus/pci/Pci.h"
#include "../drivers/bus/ps2/Ps2Controller.h"
#include "../drivers/bus/ide/IdeAtaProtocol.h"
#include "../drivers/bus/ide/IdeAtapiProtocol.h"

class IDeviceManagerPublic;

//Instancias globales de devices de plataforma — declaradas aqui para que el
//kernel core no las contenga. Ownership + lifetime = archivo.
extern Pci              pci;
extern Ps2Controller    ps2Controller;   //bus PS/2 — publicado como IBus, scan() publica raw devices
extern IdeAtaProtocol   ataProtocol;     //protocolo ATA del bus IDE — consumido por IdeDiskDriver
extern IdeAtapiProtocol atapiProtocol;   //protocolo ATAPI del bus IDE — consumido por IdeAtapiCdDriver

//Registra los devices de plataforma (CPU, PCI, IDE, Vga, RtcCmos, PS/2) en el
//DeviceManager.
void installPlatformDevices(IDeviceManagerPublic* dm);

#endif
