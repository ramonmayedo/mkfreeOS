#ifndef IBUS_H
#define IBUS_H

class IDeviceManagerPublic;

//Contrato uniforme de un bus fisico. scan() descubre el hardware crudo del
//bus y publica cada device descubierto via dm->addDevice(). El BusManager
//agrupa los buses (subscriber por IID_BUS) y les pasa el dm en scanBuses.
//Explicito: nada de globales — el bus recibe su destino de publicacion.
class IBus {
public:
    virtual void scan(IDeviceManagerPublic* dm) = 0;
};

#endif
