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

#ifndef ATOMICBITMAP_H
#define ATOMICBITMAP_H

#include "../../defines/types.h"
#include "../../architecture/arch.h"

//`arch` es un singleton global definido en cada arch (x86: X86Components.cc).
//Los templates que llaman `arch.atomic->...` necesitan la declaración visible.
extern Arch arch;

//Bitmap sobre un buffer externo (caller provee). Operaciones atómicas —
//safe entre CPUs sin lock via CAS loop. Uso típico:
//   - Allocators de páginas físicas (BitmapPageAllocator retrofit)
//   - Pool de IDs de handle
//   - Freelists de slots (mensajes IPC, sockets, etc.)
//
//Bit numeración: bit 0 = LSB del word 0.
class AtomicBitmap {
public:
    static const u32 kInvalid = (u32) -1;

    AtomicBitmap() : _words(0), _wordCount(0) {}

    //Init sobre buffer externo. `wordCount` = número de u32.
    void initialize(volatile u32 *words, u32 wordCount) {
        _words = words;
        _wordCount = wordCount;
    }

    //Set atómico del bit. Retorna el valor previo (true si ya estaba set).
    bool testAndSet(u32 bit) {
        u32 idx  = bit >> 5;
        u32 mask = 1u << (bit & 31);
        u32 old  = arch.atomic->load(&_words[idx], moRelaxed);
        while (true) {
            if (old & mask) return true;              //ya estaba set
            u32 exp = old;
            if (arch.atomic->cmpxchg(&_words[idx], &exp, old | mask,
                                     moAcqRel, moRelaxed))
                return false;                         //nosotros lo pusimos en 1
            old = exp;                                //CAS falló — retry con nuevo valor
        }
    }

    //Clear atómico del bit. Retorna el valor previo (true si estaba set).
    bool testAndClear(u32 bit) {
        u32 idx  = bit >> 5;
        u32 mask = 1u << (bit & 31);
        u32 old  = arch.atomic->load(&_words[idx], moRelaxed);
        while (true) {
            if (!(old & mask)) return false;          //ya estaba clear
            u32 exp = old;
            if (arch.atomic->cmpxchg(&_words[idx], &exp, old & ~mask,
                                     moAcqRel, moRelaxed))
                return true;                          //nosotros lo bajamos a 0
            old = exp;
        }
    }

    //Read atómico del bit.
    bool test(u32 bit) const {
        u32 idx  = bit >> 5;
        u32 mask = 1u << (bit & 31);
        return (arch.atomic->load(&_words[idx], moRelaxed) & mask) != 0;
    }

    //Busca el primer bit en 0 y lo marca atómicamente. Retorna el índice,
    //o `kInvalid` si el bitmap está lleno.
    //
    //Implementación naive: itera words, dentro de cada uno prueba bits con
    //testAndSet. O(N) worst case. Adecuado para pocos-cientos de bits.
    //TODO: optimización con __builtin_ctz(~word) + hint del último libre.
    u32 allocateFirst() {
        for (u32 w = 0; w < _wordCount; w++) {
            u32 word = arch.atomic->load(&_words[w], moRelaxed);
            if (word == 0xFFFFFFFFu) continue;        //full word, skip
            for (u32 b = 0; b < 32; b++) {
                if (word & (1u << b)) continue;       //bit ya en 1, skip
                u32 bit = (w << 5) | b;
                if (!testAndSet(bit)) return bit;     //conseguimos ese bit
                //Otro CPU nos ganó ese bit → seguir probando bits del word
            }
        }
        return kInvalid;
    }

    //Libera un bit reservado. Alias legible para testAndClear cuando el
    //valor previo no importa.
    void free(u32 bit) { testAndClear(bit); }

private:
    volatile u32 *_words;
    u32           _wordCount;
};

#endif
