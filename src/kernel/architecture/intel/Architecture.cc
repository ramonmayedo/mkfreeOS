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

#include "Architecture.h"
#include "../arch.h"

extern Arch arch;

Architecture::Architecture() {
}

void Architecture::deseableInterruption() {
    asm("cli");
}

void Architecture::enabledInterruption() {
    asm("sti");
}

void Architecture::reset() {
    asm("cli");
    u8 good = 0x02;
    while ((good & 0x02) != 0)
        good = arch.io->read8(0x64);
    arch.io->write8(0x64, 0xFE);
}

void Architecture::shutDown() {
    arch.io->write16(0x604, 0x2000);
}
