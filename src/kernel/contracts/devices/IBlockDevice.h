#ifndef IBLOCKDEVICE_H
#define IBLOCKDEVICE_H
#include "../../defines/types.h"

enum eBlockDeviceType {
    Unknown     = 0,
    ATA_HDD     = 1,
    ATAPI_CDROM = 2,
    SATA_SSD    = 3,
    NVME        = 4,
    USB_STORAGE = 5,
};

//Contrato mínimo de identidad que TODO driver que instancia un IBlockDevice
//debe poder rellenar. Vive junto a la interfaz porque ES parte del contrato:
//los datos que el driver le entrega al BlockManager cuando publica el device.
//Para metadata adicional (vendor, model, serial, firmware) existe IDeviceInfo
//(interfaz separada expuesta como propiedades vía DeviceInfoObject).
struct BlockDeviceInfo {
    eBlockDeviceType type;
    u32              blockSize;    //512, 2048, 4096, ...
    BlockDeviceInfo() : type(Unknown), blockSize(0) {}
};

//Contrato PER-DEVICE de bloques. Cualquier consumidor que necesite leer
//sectores fisicos (partition drivers, FS drivers, etc.) recibe un
//`IBlockDevice*` y usa su API directamente — sin conocer BlockCacheDevice
//(capa de cache interna del manager).
//No extiende IDevice: los device concretos (IdeDiskDevice, etc.) heredan
//ambos explicitamente evitando el diamante.
class IBlockDevice {
public:
    virtual ~IBlockDevice() {}
    //LBA absoluto del disco. Retorna >=0 (bloques transferidos) o <0 (eBlockError).
    virtual int readBlock  (u64 lba, u32 count, char *buffer) = 0;
    virtual int writeBlock (u64 lba, u32 count, char *buffer) = 0;
    //Metadata minima que probes / drivers de particion pueden consultar.
    virtual int getDeviceType() = 0;   //ATA_HDD, ATAPI_CDROM, ... (eBlockDeviceType)
    virtual u32 getBlockSize()  = 0;   //512, 2048, 4096, ...
};

#endif
