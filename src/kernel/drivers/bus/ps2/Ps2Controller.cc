#include "Ps2Controller.h"
#include "Ps2Device.h"
#include "../../../architecture/arch.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../../contracts/managers/IDeviceManagerPublic.h"

extern Arch arch;

#define PS2_DATA    0x60
#define PS2_STATUS  0x64
#define PS2_COMMAND 0x64

static inline void ps2_wait_input_ready() { while (arch.io->read8(PS2_STATUS) & 2); }
static inline void ps2_wait_output_ready() { while (!(arch.io->read8(PS2_STATUS) & 1)); }

void Ps2Controller::initialize() {
    //1) Drain buffer de arranque.
    while (readStatus() & 0x01) readData();
    //2) Enable auxiliary port (mouse).
    ps2_wait_input_ready();
    writeCommand(0xA8);
    //3) Habilitar IRQ2 (mouse) en el config byte: read/modify/write via 0x20/0x60.
    ps2_wait_input_ready();
    writeCommand(0x20);
    ps2_wait_output_ready();
    u8 status = readData() | 0x02;
    ps2_wait_input_ready();
    writeCommand(0x60);
    ps2_wait_input_ready();
    writeData(status);
}

u8   Ps2Controller::readData()             { return arch.io->read8(PS2_DATA); }
u8   Ps2Controller::readStatus()           { return arch.io->read8(PS2_STATUS); }
void Ps2Controller::writeData(u8 data)     { arch.io->write8(PS2_DATA, data); }
void Ps2Controller::writeCommand(u8 cmd)   { arch.io->write8(PS2_COMMAND, cmd); }

void* Ps2Controller::queryInterface(u32 iid) {
    if (iid == IID_BUS)           return static_cast<IBus*>(this);
    if (iid == IID_DEVICE_EXPORT) return static_cast<IDeviceExport*>(this);
    return 0;
}

void Ps2Controller::scan(IDeviceManagerPublic* dm) {
    dm->addDevice(new Ps2Device(this, Ps2DeviceType::Keyboard, 1));
    dm->addDevice(new Ps2Device(this, Ps2DeviceType::Mouse,    2));
}
