#include "BlockDeviceObject.h"
#include "../../contracts/devices/IBlockDevice.h"

BlockDeviceObject::BlockDeviceObject(IBlockDevice* d) : device(d), lba(0) {}
