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

#ifndef X86_IRQVECTORS_H
#define X86_IRQVECTORS_H
#include "../../defines/types.h"

//Vectores IDT arch-especificos post-PIC remap (base 0x20).
//Cada IRQ line legacy se mapea a 0x20 + IRQ_line. LAPIC timer usa vector
//independiente 0x40 (evita colision con kidt[48]=asm_passint).
constexpr u8 X86_IRQ_PIT_TIMER    = 0x20;   //IRQ0 (PIT programmable timer)
constexpr u8 X86_IRQ_KEYBOARD     = 0x21;   //IRQ1 (PS/2 keyboard)
constexpr u8 X86_IRQ_MOUSE        = 0x2C;   //IRQ12 (PS/2 mouse)
constexpr u8 X86_IRQ_FPU_ERROR    = 0x2D;   //IRQ13 (FPU compat)
constexpr u8 X86_IRQ_DISK_0       = 0x2E;   //IRQ14 (primary IDE)
constexpr u8 X86_IRQ_DISK_1       = 0x2F;   //IRQ15 (secondary IDE)
constexpr u8 X86_IRQ_APIC_TIMER   = 0x40;   //LAPIC timer (fuente principal de ticks)
constexpr u8 X86_IRQ_RESCHED_IPI  = 0x41;   //IPI cross-CPU: wake target CPU para pick del ready remoto

//IRQ line numbers (pre-remap, para configuracion IOAPIC/PIC).
constexpr u8 X86_IRQ_LINE_KEYBOARD  = 1;      //IRQ1
constexpr u8 X86_IRQ_LINE_MOUSE     = 0xC;    //IRQ12
constexpr u8 X86_IRQ_LINE_DISK_0    = 0xE;    //IRQ14
constexpr u8 X86_IRQ_LINE_DISK_1    = 0xF;    //IRQ15

#endif
