#include "ElfImageBuilder.h"
#include "ElfProcessImage.h"
#include "UserStackBuilder.h"
#include "../../contracts/object/IProcessHandleObject.h"
#include "../score.h"
#include "../../core/memory/VirtualMemory.h"
#include "../../core/memory/ProcessAddressSpace.h"
#include "../../architecture/x86/memory/X86MemoryOps.h"

extern KernelCore core;

ElfImageBuilder::ElfImageBuilder(IProcessHandleObject* afile, int aargc, char** aargv)
    : file(afile), argc(aargc), argv(aargv) {}

IProcessImage* ElfImageBuilder::build() {
    if (!file) {
        core.log.printf("[execv] build FAIL: file=null /n");
        return 0;
    }
    int size = file->getSize();
    if (size <= 0) {
        core.log.printf("[execv] build FAIL: size=%i /n", size);
        return 0;
    }

    u8* elfBuffer = new u8[size];
    int got = file->read(elfBuffer, (u32) size);
    if (got != size) {
        //got<size ⇒ corrupcion/truncamiento de I/O — pista clave si esto salta.
        core.log.printf("[execv] build FAIL: read got=%i expected=%i /n", got, size);
        delete[] elfBuffer;
        return 0;
    }
    if (core.elfLoader.isValidElf(elfBuffer)) {
        //Volcamos magic para distinguir "no-ELF (bytes corruptos)" de
        //"ELF con PT_LOAD fuera de rango de usuario".
        core.log.printf("[execv] build FAIL: isValidElf; magic=%h %h %h %h /n",
            (int) elfBuffer[0], (int) elfBuffer[1], (int) elfBuffer[2], (int) elfBuffer[3]);
        delete[] elfBuffer;
        return 0;
    }

    ProcessData seg{};   //zero-init: si load falla y aun asi seguimos, no leemos basura de stack
    if (!core.elfLoader.load(elfBuffer, &seg)) {
        core.log.printf("[execv] build FAIL: load rechazo (vaddr fuera user page) /n");
        delete[] elfBuffer;
        return 0;
    }

    char** kargv = argc ? copyArgvToKernel() : 0;

    ProcessAddressSpace* as = new ProcessAddressSpace(virtualMemory);
    as->initialize();          //activa el AS del nuevo proceso

    //exec: map + copy filesz + zero-fill (memsz - filesz).
    //Defensivo: para PF_X+PF_R suele ser filesz==memsz, pero no lo asumimos.
    int count = ((u32)(seg.exec.end - seg.exec.begin) / VM_PAGE_SIZE) + 1;
    u8* p = seg.exec.begin;
    for (int i = 0; i < count; i++) { as->mapPage(p); p += VM_PAGE_SIZE; }
    //Fast copy con rep movsb (hardware-optimizado ~1 byte/ciclo) — clave para
    //evitar congelar la CPU durante el syscall (asm_syscall corre con cli/sti;
    //cuanto más rápido el load, menos tiempo sin IRQs).
    X86MemoryOps::copyBytes(seg.exec.begin,
                            (const u8*) seg.exec.offsetFile,
                            seg.exec.fileSize);
    //Zero-fill del tail con rep stosl (4 bytes/iter). Asume alineación a 4 en
    //ELF standard; residual de 1-3 bytes es despreciable.
    u32 execZero = seg.exec.size - seg.exec.fileSize;
    if (execZero >= 4)
        X86MemoryOps::fill32((u32*)(seg.exec.begin + seg.exec.fileSize),
                             0, execZero / 4);

    //data+bss: copiar filesz (que son .data) + zero-fill (memsz-filesz) (que
    //es el .bss real, uninitialized -> cero por spec ELF).
    int countBSS = ((u32)(seg.bss.end - seg.bss.begin) / VM_PAGE_SIZE) + 1;
    p = seg.bss.begin;
    for (int i = 0; i < countBSS; i++) { as->mapPage(p); p += VM_PAGE_SIZE; }
    X86MemoryOps::copyBytes(seg.bss.begin,
                            (const u8*) seg.bss.offsetFile,
                            seg.bss.fileSize);
    u32 bssZero = seg.bss.size - seg.bss.fileSize;
    if (bssZero >= 4)
        X86MemoryOps::fill32((u32*)(seg.bss.begin + seg.bss.fileSize),
                             0, bssZero / 4);

    //Copias desde elfBuffer terminadas -> seguro liberarlo.
    delete[] elfBuffer;

    //stack usuario — delegado. Precondicion: 'as' es el AS activo (lo es
    //tras as->initialize() arriba). kargv es kernel-safe.
    UserStackBuilder stackBuilder;
    UserStack stack = stackBuilder.create(as, argc, kargv);

    //heap base — primera pagina despues del BSS
    u32 heapBase = ((u32) seg.bss.end & 0xFFFFF000) + VM_PAGE_SIZE;

    //pool de stacks para threads futuros
    u32 threadPool = VM_USER_STACK - 64 * VM_PAGE_SIZE;

    //Wire heap virtual: sbrk avanza brkCurrent sin mapear; el PF handler y
    //UserMemoryPool cuentan lo fisico. Limite = frontera del layout arch-neutral.
    as->setBrk(heapBase, VM_USER_STACK_END);

    as->restorePrevious();     //vuelve al AS del caller

    if (argc) freeKernelArgv(kargv);

    return new ElfProcessImage(as, seg.entryPoint, stack.top,
                                heapBase, threadPool);
}

//Ex-Process::saveArgMainToKernel. Duplica strings de argv al heap kernel
//para que sobrevivan al cambio de address space durante materializacion.
char** ElfImageBuilder::copyArgvToKernel() {
    char** param = new char*[argc + 1];
    int i, lenght;
    for (i = 0; i < argc; i++) {
        lenght = core.string.strLenght(argv[i]);
        param[i] = new char[lenght + 1];
        core.string.strCopy(param[i], argv[i], lenght);
    }
    param[i] = 0;
    return param;
}

void ElfImageBuilder::freeKernelArgv(char** kargv) {
    for (int i = 0; i < argc; i++) delete[] kargv[i];
    delete[] kargv;
}
