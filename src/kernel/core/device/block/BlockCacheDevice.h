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

#ifndef BLOCKCACHEDEVICE_H
#define BLOCKCACHEDEVICE_H
#include "../../../contracts/devices/IBlockDevice.h"

class IBlockCache;
class BlockManager;

//Capa de cache sobre un IBlockDevice* raw (el driver concreto, e.g. IdeDiskDevice).
//NO implementa IDevice ni IProcessHandleProvider — no es un device de bus,
//es una vista con cache para consumidores internos del kernel (FS, particiones).
//readBlock/writeBlock delegan en IBlockCache; cache miss → BlockManager::readRaw
//que llama raw->readBlock() directamente.
class BlockCacheDevice : public IBlockDevice {
public:
    BlockCacheDevice(IBlockDevice* raw, IBlockCache* cache, u32 id);

    int   readBlock  (u64 lba, u32 count, char* buffer) override;
    int   writeBlock (u64 lba, u32 count, char* buffer) override;
    int   getDeviceType() override;
    u32   getBlockSize()  override;

    IBlockDevice* raw;   //driver device — publico para BlockManager::readRaw/writeRaw

private:
    IBlockCache* cache;
    u32          id;

    friend class BlockManager;
};

#endif
