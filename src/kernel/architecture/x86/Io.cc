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

#include "Io.h"

Io::Io() {
} 
void Io::outb(u32 addr,u8 value){
  asm volatile("movb %0,%%al" :"=m"(value));  
  asm volatile("mov %0,%%dx" :"=m"(addr));  
  asm volatile("outb %al, %dx");  
}
void Io::outw(u32 addr,u16 value){
  asm volatile("movw %0,%%ax" :"=m"(value));  
  asm volatile("mov %0,%%dx" :"=m"(addr));  
  asm volatile("outw %ax, %dx");  
}
void Io::outl(u32 addr,u32 value){
  asm volatile("movl %0,%%eax" :"=m"(value));  
  asm volatile("mov %0,%%dx" :"=m"(addr));  
  asm volatile("outl %eax, %dx");    
}
u8 Io::inb(u32 addr){
  u8 value; 
  asm volatile("mov %0,%%dx" :"=m"(addr));   
  asm volatile("inb %dx,%al");
  asm volatile("movb %%al,%0" :"=m"(value)); 
  return value;
}
u16 Io::inw(u32 addr){
  u16 value; 
  asm volatile("mov %0,%%dx" :"=m"(addr));   
  asm volatile("inw %dx, %ax");
  asm volatile("movw %%ax,%0" :"=m"(value)); 
  return value;   
}
u32 Io::inl(u32 addr){
  u32 value;
  asm volatile("mov %0,%%dx" :"=m"(addr));
  asm volatile("inl %dx,%eax");
  asm volatile("movl %%eax,%0" :"=m"(value));
  return value;
}

//IArchIO — delegación 1-línea al legacy (evita duplicar el ensamblador)
void Io::write8 (u32 a, u8  v){ outb(a, v); }
void Io::write16(u32 a, u16 v){ outw(a, v); }
void Io::write32(u32 a, u32 v){ outl(a, v); }
u8   Io::read8  (u32 a){ return inb(a); }
u16  Io::read16 (u32 a){ return inw(a); }
u32  Io::read32 (u32 a){ return inl(a); }

//Transferencia bulk PIO: rep insw / rep outsw — una instruccion por sector
//en vez de 256 llamadas individuales (mismo resultado, mucho menos overhead en emulacion).
//IMPORTANTE: un solo `asm volatile` con constraints de entrada/salida — con
//varios `asm` separados gcc puede pisar %edi/%ecx/%dx entre ellos, colgando
//el kernel en el primer `readBlock` sync (path PIO).
void Io::readWords(u32 port, u16* buf, u32 count) {
    asm volatile("cld\n\t"
                 "rep insw"
                 : "+D"(buf), "+c"(count)
                 : "d"((u16) port)
                 : "memory");
}
void Io::writeWords(u32 port, const u16* buf, u32 count) {
    asm volatile("cld\n\t"
                 "rep outsw"
                 : "+S"(buf), "+c"(count)
                 : "d"((u16) port));
}
