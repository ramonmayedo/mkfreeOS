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

#ifndef IBLOCKCACHE_H
#define IBLOCKCACHE_H
#include "../../../../defines/types.h"

//Contrato de la cache de bloques. Impl concreta: `Kernel::Cache::BlockCache`.
//Consumidores: la posee `BlockManager` (composicion privada) y la usa cada
//BlockCacheDevice wrapper (que recibe el puntero al construirse).
//Nadie mas debe verla — no hay `core.blockCache` global.
class IBlockCache {
public:
    virtual ~IBlockCache() {}
    virtual int  readBlock  (u32 device, u64 block, u32 count, char *buf) = 0;
    virtual int  writeBlock (u32 device, u64 block, u32 count, char *buf) = 0;
    virtual void flush() = 0;
};

#endif
