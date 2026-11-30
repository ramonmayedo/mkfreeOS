#pragma once
#include "../../contracts/object/IProcessHandleObject.h"
#include "../../defines/types.h"

class IBlockDevice;

//Handle POSIX per-process para acceso raw a un dispositivo de bloque
//(analogo a /dev/sda). read/write operan en unidades de sector, avanzando
//lba automaticamente. ioctl/seek retornan -1 en esta iteracion.
class BlockDeviceObject : public IProcessHandleObject {
public:
    BlockDeviceObject(IBlockDevice* device);
    const char* typeName() const override { return "block-device"; }
private:
    IBlockDevice* device;
    u64           lba;
};
