#ifndef IDEATAPICDDEVICE_H
#define IDEATAPICDDEVICE_H
#include "../../../contracts/devices/IBlockDevice.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "../../../contracts/devices/IProcessHandleProvider.h"

class IIdeDevice;
class IdeAtapiProtocol;

//Device funcional para CD-ROM ATAPI sobre bus IDE. Recibe el IIdeDevice raw
//y el protocolo ATAPI a usar. Publicado por IdeAtapiCdDriver al matchear
//IIdeDevice de type Atapi. Dependencia explícita — sin externs. Read-only.
class IdeAtapiCdDevice :
    public IDevice,
    public IDeviceExport,
    public IBlockDevice,
    public IProcessHandleProvider
{
public:
    IdeAtapiCdDevice(IIdeDevice* ide, IdeAtapiProtocol* protocol);

    void* queryInterface(u32 iid) override;
    const char* getClassName() override { return "block"; }
    const char* getName()      override { return "cdrom"; }
    int readBlock (u64 lba, u32 count, char* buffer) override;
    int writeBlock(u64 lba, u32 count, char* buffer) override;
    int getDeviceType() override;
    u32 getBlockSize()  override;
    IProcessHandleObject* createHandle() override;

private:
    IIdeDevice*       ide;
    IdeAtapiProtocol* protocol;
};

#endif
