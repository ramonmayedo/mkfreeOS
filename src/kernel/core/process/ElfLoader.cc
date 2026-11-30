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

#include "ElfLoader.h"
#include "../memory/VmConstants.h"

ElfLoader::ElfLoader() {
}

int ElfLoader::load(u8 *afile, ProcessData *aprocess) {
    Elf32Ehdr *elf32Ehdr = (Elf32Ehdr*) afile;
    Elf32Phdr *elf32Phdr = (Elf32Phdr*) (afile + elf32Ehdr->phoff);
    Elf32Scdr *elf32Scdr = (Elf32Scdr*) (afile + elf32Ehdr->shoff);
    u32 virtualAddrBegin, virtualAddrEnd;

    //Entry point declarado por el ELF (e_entry). Sin esto, ElfImageBuilder
    //usaria seg.exec.begin como entry — funciona por casualidad sólo si _start
    //resulta ser el primer simbolo de .text. Con runtime.o separado, .text[0]
    //es main → salta a main sin ejecutar _start → PF al fallar el prologue.
    aprocess->entryPoint = elf32Ehdr->entry;

    for (int i = 0; i < elf32Ehdr->phnum; i++, elf32Phdr++) {
        if (elf32Phdr->type == PT_LOAD) {
            virtualAddrBegin = elf32Phdr->vaddr;
            virtualAddrEnd = elf32Phdr->vaddr + elf32Phdr->memsz;

            if (VM_USER_PAGE > virtualAddrBegin) return 0;
            if (VM_USER_PAGE_END < virtualAddrEnd) return 0;

            if (elf32Phdr->flags == PF_X + PF_R) {
                aprocess->exec.begin      = (u8*) virtualAddrBegin;
                aprocess->exec.end        = (u8*) virtualAddrEnd;
                aprocess->exec.size       = elf32Phdr->memsz;
                aprocess->exec.fileSize   = elf32Phdr->filesz;
                aprocess->exec.offsetFile = (u32) afile + elf32Phdr->offset;
            }
            if (elf32Phdr->flags == PF_W + PF_R) {
                aprocess->bss.begin       = (u8*) virtualAddrBegin;
                aprocess->bss.end         = (u8*) virtualAddrEnd;
                aprocess->bss.size        = elf32Phdr->memsz;
                aprocess->bss.fileSize    = elf32Phdr->filesz;
                aprocess->bss.offsetFile  = (u32) afile + elf32Phdr->offset;
            }
        }
    }
    return 1;
}

int ElfLoader::isValidElf(u8 *afile) {
    Elf32Ehdr *elf32Ehdr = (Elf32Ehdr *) afile;
    if (elf32Ehdr->ident[0] == 0x7f && elf32Ehdr->ident[1] == 'E'
            && elf32Ehdr->ident[2] == 'L' && elf32Ehdr->ident[3] == 'F') {
        Elf32Ehdr *elf32Ehdr = (Elf32Ehdr*) afile;
        Elf32Phdr *elf32Phdr = (Elf32Phdr*) (afile + elf32Ehdr->phoff);
        u32 virtualAddrBegin, virtualAddrEnd;
        for (int i = 0; i < elf32Ehdr->phnum; i++, elf32Phdr++) {
            if (elf32Phdr->type == PT_LOAD) {
                virtualAddrBegin = elf32Phdr->vaddr;
                virtualAddrEnd = elf32Phdr->vaddr + elf32Phdr->memsz;
                if (VM_USER_PAGE > virtualAddrBegin) return 1;
                if (VM_USER_PAGE_END < virtualAddrEnd) return 1;
            }
        }
        return 0;
    }
    return 1;
}