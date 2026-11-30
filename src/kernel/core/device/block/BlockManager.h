/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

#ifndef BLOCKMANAGER_H
#define BLOCKMANAGER_H
#include "../../../defines/types.h"
#include "../../../core/process/Thread.h"
#include "../../../libs/collections/List.h"
#include "../../../contracts/devices/IBlockDevice.h"                 //IBlockDevice + BlockDeviceInfo + eBlockDeviceType
#include "IBlockRaw.h"                    //IBlockRaw — HW-direct para la cache
#include "cache/BlockCache.h"
#include "cache/BlockBufferAllocator.h"
#include "../../../contracts/managers/IDeviceSubscriber.h"
#include "IBlockDeviceSubscriber.h"

class IDeviceManagerPublic;

#define DISK_REQUEST_READ  0x1
#define DISK_REQUEST_WRITE 0x2

enum eBlockError {
    BLOCK_OK             =  0,
    BLOCK_ERROR          = -1,
    BLOCK_READ_ONLY      = -2,
    BLOCK_INVALID_DEVICE = -3,
    BLOCK_INVALID_BLOCK  = -4,
    BLOCK_NO_MEDIUM      = -5,
};

struct DevicePort {
    u32 regBase;
    u32 regControl;
};

class BlockCacheDevice;

//Manager de dispositivos de bloque. Suscribe al DeviceManager para recibir
//IBlockDevice* del driver (IdeDiskDevice), los envuelve con BlockCacheDevice
//(capa de cache) y los almacena. IBlockRaw privado para uso interno de la cache.
//addDriver/installDevices/endInitialization migrados a DeviceEnumerator.
class BlockManager : public IDeviceSubscriber, private IBlockRaw {
public:
    BlockManager();
    void initialize();

    //Consultas por id — hoy nadie externo las usa; mantenidas por si aparece
    //un consumidor pull-based.
    int            getCountDevice();
    IBlockDevice  *getDevice(int id);

    //IDeviceSubscriber — recibe IDevice* del bus, filtra por IID_BLOCK,
    //envuelve con BlockCacheDevice (cache), almacena y notifica a blockSubscribers.
    bool onDevice(IDevice* device, IDeviceManagerPublic* dm) override;

    //subscribe(): suscriptores reciben BlockCacheDevice* (con cache).
    //PartitionManager se suscribe aqui para que sus probe/attach lean via cache.
    void subscribe(IBlockDeviceSubscriber* s);

    //Activacion diferida — hasta que start() se llame, onDevice captura silencioso
    //(los MBR probes de partitionManager requieren scheduler activo). start()
    //dispara la notificacion a subscribers sobre todos los devices capturados.
    void start();

    //Sync total de la cache — para syscall shutdown.
    void sync();

    //Estadísticas del allocator de buffers de cache (para sys/mem/cache).
    LabStats cacheStats() const { return bufferAllocator.getStats(); }

    //addDriver/enumerateAllDevices/installDevices/endInitialization migrados a DeviceEnumerator.

private:
    //IBlockRaw — solo la cache lo ve via el puntero que le entrega initialize().
    int  readRaw    (u32 did, u64 block, u32 count, char *buffer) override;
    int  writeRaw   (u32 did, u64 block, u32 count, char *buffer) override;
    u32  getBlockSize(u32 did) override;

    BlockBufferAllocator            bufferAllocator;
    Kernel::Cache::BlockCache       cache;
    List<BlockCacheDevice*>        devices;
    List<IBlockDeviceSubscriber*>   blockSubscribers;
    bool                            started = false;
};

#endif
