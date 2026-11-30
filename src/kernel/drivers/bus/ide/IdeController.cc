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

#include "IdeController.h"
#include "IdeDevice.h"
#include "IdeAtaProtocol.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../../contracts/managers/IDeviceManagerPublic.h"
#include "../../../contracts/managers/IInterruptManagerPublic.h"

static void ide_irq(void *ctx, IrqLine irq) {
    ((IdeController*)ctx)->handleIRQ(irq);
}

IdeController::IdeController() : timer(0), ataProtocol(0), mem(0), intr(0), slotCount(0) {
}

void IdeController::initialize(IDeviceTimer* atimer, IdeAtaProtocol* ata,
                                IMemoryManagerPublic* aMem, IInterruptManagerPublic* aIntr) {
    timer       = atimer;
    ataProtocol = ata;
    mem         = aMem;
    intr        = aIntr;
    bm.initialize(0, mem);   //modo legacy — sin BusMaster BAR (bar==0 corta init)
}

void* IdeController::queryInterface(u32 iid) {
    if (iid == IID_BUS)           return static_cast<IBus*>(this);
    if (iid == IID_DEVICE_EXPORT) return static_cast<IDeviceExport*>(this);
    return 0;
}

//IBus — inicializa canales, sondea slots y publica IdeDevice raw por cada uno.
void IdeController::scan(IDeviceManagerPublic* dm) {
    intr->registerHandler(IRQ_DISK_0, ide_irq, this);
    intr->registerHandler(IRQ_DISK_1, ide_irq, this);
    ataProtocol->setBusMaster(&bm);
    slotCount = 0;
    channels[0].initialize(0x1F0, 0x3F6, 0);
    channels[1].initialize(0x170, 0x376, 1);
    for (int ch = 0; ch < 2; ch++)
        slotCount += channels[ch].probe(&slots[slotCount], slotCount);
    for (int i = 0; i < slotCount; i++) {
        IdeDeviceType t = (slots[i].type == ATAPI_CDROM) ? IdeDeviceType::Atapi : IdeDeviceType::Ata;
        u32 bs          = (slots[i].type == ATAPI_CDROM) ? 2048 : 512;
        dm->addDevice(new IdeDevice(slots[i].ch, slots[i].index, t, bs));
    }
}

void IdeController::handleIRQ(IrqLine irq) {
    int ch = (irq == IRQ_DISK_0) ? 0 : 1;
    channels[ch].handleIRQ();
    intr->endOfInterrupt(irq);
}
