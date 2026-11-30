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

#ifndef IDECONTROLLER_H
#define IDECONTROLLER_H
#include "IdeChannel.h"
#include "IdeBusMaster.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "../../../contracts/devices/IDeviceTimer.h"
#include "../../../contracts/buses/IBus.h"
#include "../../../architecture/IrqLines.h"

class IDeviceManagerPublic;
class IdeAtaProtocol;
class IMemoryManagerPublic;
class IInterruptManagerPublic;

//Bus IDE. Coordina 2 canales fisicos y expone IBus para descubrimiento por
//BusManager. scan() inicializa canales, sondea slots y publica un IdeDevice
//RAW por slot ocupado — los drivers de storage (IdeDiskDriver / IdeAtapiCdDriver)
//los captan por suscripcion y crean los devices funcionales.
//Aparece como "dev/bus/ide0" en el DeviceManager.
class IdeController : public IDevice, public IDeviceExport, public IBus {
public:
    IdeController();
    //Timer + protocolo ATA + memory manager + interrupt manager se inyectan
    //antes de addDevice — file-scope static no puede recibir args en ctor. El
    //protocolo se guarda como miembro y recibe el BusMaster al scan(); sin externs.
    void initialize(IDeviceTimer* timer, IdeAtaProtocol* ata,
                    IMemoryManagerPublic* mem, IInterruptManagerPublic* intr);
    //IDevice
    void* queryInterface(u32 iid) override;
    //IDeviceExport
    const char* getClassName() override { return "bus"; }
    const char* getName()      override { return "ide"; }
    //IBus — inicializa canales, probe, y publica IdeDevice raw por slot.
    void scan(IDeviceManagerPublic* dm) override;
    void handleIRQ(IrqLine irq);
private:
    IDeviceTimer*            timer;
    IdeAtaProtocol*          ataProtocol;
    IMemoryManagerPublic*    mem;
    IInterruptManagerPublic* intr;
    IdeBusMaster             bm;
    IdeChannel      channels[2];
    IdeSlot         slots[4];
    u8              slotCount;
};

#endif
