#ifndef IIDEDEVICE_H
#define IIDEDEVICE_H
#include "../../defines/types.h"
#include "../buses/ide/IdeDeviceType.h"

class IdeChannel;

//Raw device descubierto en el bus IDE — publicado por IdeController::scan.
//No expone I/O; solo describe qué slot es, tipo y canal. Los drivers
//(IdeDiskDriver, IdeAtapiCdDriver) lo consumen para crear devices funcionales
//que usan los protocolos correspondientes.
class IIdeDevice {
public:
    virtual ~IIdeDevice() {}
    virtual IdeDeviceType type()      = 0;
    virtual IdeChannel*   channel()   = 0;
    virtual u8            index()     = 0;   //0 o 1 dentro del canal
    virtual u32           blockSize() = 0;   //512 ATA, 2048 ATAPI
};

#endif
