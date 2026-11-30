#ifndef IDEVICE_H
#define IDEVICE_H
#include "../../defines/types.h"

//Contrato base de cualquier driver de hardware publicado en el bus central.
//queryInterface: patron COM, sin RTTI. Ver eDeviceIID en deviceids.h.
//createHandle() se mueve a IProcessHandleProvider — IDevice es solo
//descubrimiento de tipo, desacoplado del acceso POSIX por proceso.
class IDevice {
public:
    virtual ~IDevice() {}
    virtual void* queryInterface(u32 iid) = 0;
};

#endif
