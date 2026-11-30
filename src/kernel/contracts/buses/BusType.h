#ifndef BUSTYPE_H
#define BUSTYPE_H

//Discriminador de subtipos de IBusDevice. Un matcher generico chequea
//IBusDevice::type() y luego hace static_cast al IXxxDevice concreto.
enum class BusType {
    PCI,
    USB,
    VirtIO
};

#endif
