#ifndef IPCIBUS_H
#define IPCIBUS_H

class IPciDevice;

//Vista abstracta del bus PCI. getDevice() retorna la vista PCI-especifica
//(IPciDevice); un matcher generico que solo necesita IBusDevice recibe uno
//por herencia (IPciDevice : IBusDevice) y discrimina via type().
class IPciBus {
public:
    virtual ~IPciBus() {}
    virtual int         getCountDevice()   = 0;
    virtual IPciDevice* getDevice(int id)  = 0;
};

#endif
