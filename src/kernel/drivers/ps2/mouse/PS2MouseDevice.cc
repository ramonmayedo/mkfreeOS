#include "PS2MouseDevice.h"
#include "../../../contracts/devices/IPS2Device.h"
#include "../../../contracts/devices/IInputEventListener.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../../contracts/managers/IInterruptManagerPublic.h"
#include "../../../architecture/IrqLines.h"

PS2MouseDevice::PS2MouseDevice(IPS2Device* aDev, IInterruptManagerPublic* aIntr)
    : dev(aDev), listener(0), intr(aIntr), state(0) {}

void PS2MouseDevice::initialize() {
    //El 8042 ya viene con aux enabled + IRQ2 habilitado (Ps2Controller::initialize).
    //Aca solo enviamos comandos mouse-level via dev->sendCommand (route por 0xD4).
    write(0xF6); ack();   //set defaults
    //Secuencia IntelliMouse: activa protocolo de 4 bytes con Z-axis
    write(0xF3); ack(); write(200); ack();
    write(0xF3); ack(); write(100); ack();
    write(0xF3); ack(); write(80);  ack();
    write(0xF2); ack();
    u8 mouseId = read();
    if (mouseId == 0x03 || mouseId == 0x04)
        decoder.setIntelliMouse(true);
    //Restaurar sample rate a 100 Hz — la secuencia magica lo dejo en 80
    write(0xF3); ack(); write(100); ack();
    write(0xF4); ack();   //enable stream mode

    intr->registerHandler(IRQ_MOUSE,
        [](void* ctx, IrqLine) { ((PS2MouseDevice*)ctx)->IRQ(); }, this);
}

void PS2MouseDevice::IRQ() {
    u8 status = dev->readStatus();
    if ((status & 0x20) && (status & 0x1)) {
        InputEvent e;
        if (decoder.decode(dev->readData(), e) && listener) {
            listener->onInputEvent(e);
            if (decoder.hasPendingWheel()) {
                InputEvent we = { INPUT_MOUSE_WHEEL, INPUT_DEV_MOUSE, 0,
                                  (u32)(decoder.pendingDz()) };
                decoder.clearPendingWheel();
                listener->onInputEvent(we);
            }
        }
    }
}

void* PS2MouseDevice::queryInterface(u32 iid) {
    if (iid == IID_INPUT)         return static_cast<IInputDevice*>(this);
    if (iid == IID_DEVICE_EXPORT) return static_cast<IDeviceExport*>(this);
    return 0;
}

u8   PS2MouseDevice::waitReadData() { waitInPut(); return dev->readData(); }
void PS2MouseDevice::waitOutPut()   { while ((dev->readStatus() & 2)); }
void PS2MouseDevice::waitInPut()    { while (!(dev->readStatus() & 1)); }

void PS2MouseDevice::write(u8 data) {
    waitOutPut();
    dev->sendCommand(data);   //port 2 → 0xD4 prefix interno + writeData
}

u8   PS2MouseDevice::read() { waitInPut(); return dev->readData(); }
void PS2MouseDevice::ack()  { u8 d = read(); (void) d; }
