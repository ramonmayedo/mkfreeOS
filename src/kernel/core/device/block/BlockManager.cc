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

#include "BlockManager.h"
#include "BlockCacheDevice.h"
//#include "../../../architecture/x86/x86.h"
#include "../../../core/score.h"
#include "../../../contracts/devices/deviceids.h"

extern KernelCore core;
//extern X86Components x86;

BlockManager::BlockManager() {
}

void BlockManager::initialize() {
    devices.initialize();
    blockSubscribers.initialize();
    bufferAllocator.initialize();
    cache.initialize(this, &bufferAllocator);
}

void BlockManager::subscribe(IBlockDeviceSubscriber* s) {
    blockSubscribers.add(s);
}

void BlockManager::sync() {
    cache.flush();
}

//IDeviceSubscriber — recibe el device del driver, lo envuelve con cache.
//Pre-start: solo captura (subscribers no reciben — MBR probe requiere scheduler).
//Post-start: notifica directo (hot-plug futuro).
bool BlockManager::onDevice(IDevice* device, IDeviceManagerPublic* dm) {
    (void) dm;
    IBlockDevice* raw = (IBlockDevice*) device->queryInterface(IID_BLOCK);
    if (!raw) return false;
    u32 id = (u32) devices.count();
    BlockCacheDevice* cached = new BlockCacheDevice(raw, &cache, id);
    devices.add(cached);
    cache.registerDevice(id);
    core.log.printf("BlockManager: device registrado id=%i /n", (int) id);
    if (started) {
        for (int i = 0; i < blockSubscribers.count(); i++)
            blockSubscribers.getItem(i)->onBlockDevice(cached);
    }
    return true;
}

//Activacion — notifica a subscribers sobre todos los devices ya capturados.
//Idempotente: segunda llamada no re-notifica.
void BlockManager::start() {
    if (started) return;
    started = true;
    for (int i = 0; i < devices.count(); i++)
        for (int j = 0; j < blockSubscribers.count(); j++)
            blockSubscribers.getItem(j)->onBlockDevice(devices.getItem(i));
}

IBlockDevice* BlockManager::getDevice(int id) {
    if (id < 0 || id >= devices.count()) return 0;
    return devices.getItem(id);
}

int BlockManager::getCountDevice() {
    return devices.count();
}

u32 BlockManager::getBlockSize(u32 did) {
    if ((int)did >= devices.count()) return 0;
    BlockCacheDevice* dev = devices.getItem((int)did);
    return dev ? dev->raw->getBlockSize() : 0;
}

int BlockManager::readRaw(u32 did, u64 block, u32 count, char* buffer) {
    if ((int) did >= devices.count()) return BLOCK_INVALID_DEVICE;
    BlockCacheDevice* dev = devices.getItem((int) did);
    if (dev == 0) return BLOCK_INVALID_DEVICE;
    //async (wakeThreadCompletion, blockThread) — deuda: se migra cuando
    //IBlockDevice exponga readAsync o se anade IBlockDeviceAsync.
    return dev->raw->readBlock(block, count, buffer);
}

int BlockManager::writeRaw(u32 did, u64 block, u32 count, char* buffer) {
    if ((int) did >= devices.count()) return BLOCK_INVALID_DEVICE;
    BlockCacheDevice* dev = devices.getItem((int) did);
    if (dev == 0) return BLOCK_INVALID_DEVICE;
    //read-only check — deuda: IBlockDevice necesita isReadOnly()
    return dev->raw->writeBlock(block, count, buffer);
}

