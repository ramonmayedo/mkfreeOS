#ifndef IDEDISKDEVICE_H
#define IDEDISKDEVICE_H
#include "../../../contracts/devices/IBlockDevice.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "../../../contracts/devices/IProcessHandleProvider.h"

class IIdeDevice;
class IdeAtaProtocol;

//Device funcional para discos ATA (HDD/SSD) sobre bus IDE. Recibe el
//IIdeDevice (raw slot info) y el protocolo ATA a usar. Publicado por
//IdeDiskDriver al matchear IIdeDevice de type Ata. Dependencia explícita
//via ctor — sin externs.
class IdeDiskDevice :
    public IDevice,
    public IDeviceExport,
    public IBlockDevice,
    public IProcessHandleProvider
{
public:
    IdeDiskDevice(IIdeDevice* ide, IdeAtaProtocol* protocol);

    //IDevice
    void* queryInterface(u32 iid) override;

    //IDeviceExport
    const char* getClassName() override { return "block"; }
    const char* getName()      override { return "disk"; }

    //IBlockDevice
    int readBlock (u64 lba, u32 count, char* buffer) override;
    int writeBlock(u64 lba, u32 count, char* buffer) override;
    int getDeviceType() override;
    u32 getBlockSize()  override;

    //IProcessHandleProvider
    IProcessHandleObject* createHandle() override;

private:
    IIdeDevice*     ide;
    IdeAtaProtocol* protocol;
};

#endif
