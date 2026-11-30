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

#ifndef PROCESSTYPES_H
#define PROCESSTYPES_H

//Ciclo de vida atómico del Process. Transiciones válidas:
//  RUNNING → DYING  (CAS único, en killCurrentProcess)
//  DYING   → ZOMBIE (último threadTerminated cuando aliveThreads==0)
//  ZOMBIE  → freed  (ProcessManager::reapZombies desde tick, fuera del path
//                    de Thread::terminate → evita ciclos parent-destroyed-by-child)
enum ProcessState {
    PROCESS_RUNNING = 0,
    PROCESS_DYING   = 1,
    PROCESS_ZOMBIE  = 2,
};

//#include "../../architecture/x86/includes/reg.h"   // RegX86Info — include huerfano (ningun struct lo usa)
//#include "../../storage/filesystem/File.h"   // → core/vfs/
#include "../../core/vfs/File.h"

struct SegFile {
    u32 offsetFile;
    u8* begin;
    u8* end;
    u32 size;       //memsz — footprint total en memoria
    u32 fileSize;   //filesz — bytes reales en el fichero (el resto es zero-fill)
};

struct ProcessData {
    SegFile bss;
    SegFile exec;
    SegFile heap;
    SegFile stack;
    u32 stackThread;
    u32 entryPoint;   //ELF e_entry — dir de _start, no confundir con exec.begin.
};

struct FilesProcess{
    File *file;
    int id;
};

struct ControlTime{
    u32 standarTime;
    int plannedTime;
    u32 beforeConsumedTime;
    u32 filter;
    u32 timeConsumed;
};

#endif

