#ifndef IBUSDEVICE_H
#define IBUSDEVICE_H
#include "../devices/IDevice.h"
#include "BusType.h"

//Vista bus-agnostica de un dispositivo publicado por un bus (PCI, USB, ...).
//Solo expone el discriminador type(). Los getters concretos (vendor/device,
//BARs, endpoints, ...) viven en el sub-contrato especifico (IPciDevice,
//IUsbDevice, ...). Cero acoplamiento con structs bus-especificas al nivel
//generico.
class IBusDevice : public IDevice {
public:
    virtual ~IBusDevice() {}
    virtual BusType type() = 0;
};

#endif
