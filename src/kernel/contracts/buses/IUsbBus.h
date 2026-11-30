#ifndef IUSBBUS_H
#define IUSBBUS_H

//Placeholder. Cuando exista bus USB en el kernel, este contrato definira
//los metodos de descubrimiento/enumeracion analogos a IPciBus.
class IUsbBus {
public:
    virtual ~IUsbBus() {}
};

#endif
