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

#ifndef IBLOCKRAW_H
#define IBLOCKRAW_H
#include "../../../defines/types.h"

//Micro-contrato de I/O directo a driver, SIN pasar por cache. Existe solo
//para que `IBlockCache` invoque al manager en misses/writeback. NO tiene
//otros consumidores legitimos — el resto del kernel entra por
//`IBlockDevice::readBlock`, que pasa por la cache.
//
//`BlockManager` lo implementa como override privado y solo lo expone a
//la cache pasando `this` como `IBlockRaw*` en `cache.initialize(this)`.
class IBlockRaw {
public:
    virtual ~IBlockRaw() {}
    virtual int  readRaw    (u32 did, u64 block, u32 count, char *buf) = 0;
    virtual int  writeRaw   (u32 did, u64 block, u32 count, char *buf) = 0;
    virtual u32  getBlockSize(u32 did) = 0;
};

#endif
