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

#include "BlockCacheDevice.h"
#include "cache/IBlockCache.h"

BlockCacheDevice::BlockCacheDevice(IBlockDevice* araw, IBlockCache* acache, u32 aid)
    : raw(araw), cache(acache), id(aid) {}

int BlockCacheDevice::readBlock (u64 lba, u32 n, char* b) { return cache->readBlock (id, lba, n, b); }
int BlockCacheDevice::writeBlock(u64 lba, u32 n, char* b) { return cache->writeBlock(id, lba, n, b); }

int BlockCacheDevice::getDeviceType() { return raw->getDeviceType(); }
u32 BlockCacheDevice::getBlockSize()  { return raw->getBlockSize(); }
