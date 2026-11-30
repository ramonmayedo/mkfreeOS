#include "UserStackBuilder.h"
#include "../score.h"
#include "../../core/memory/ProcessAddressSpace.h"

extern KernelCore core;

UserStack UserStackBuilder::create(ProcessAddressSpace* as, int argc, char** argv) {
    u8* stackTop = (u8*)(VM_USER_STACK + VM_PAGE_SIZE - 16);
    as->mapPage(stackTop);

    char** parametersStack = new char*[argc + 1];
    char* sp = (char*) stackTop;

    //1) copiar strings al tope
    for (int i = 0; i < argc; i++) {
        int len = core.string.strLenght(argv[i]);
        sp -= len + 1;
        core.string.strCopy(sp, argv[i], len);
        parametersStack[i] = sp;
    }

    //2) NULL terminator del argv[]
    sp -= sizeof(char*);
    *((char**) sp) = 0x0;

    //3) argv[] pointers (en orden inverso)
    for (int i = argc - 1; i >= 0; i--) {
        sp -= sizeof(char*);
        *((char**) sp) = parametersStack[i];
    }

    //4) argv (puntero al array argv[])
    sp -= sizeof(char*);
    u32 argvAddr = (u32)(sp + 4);
    *((char**) sp) = (char*) argvAddr;

    //5) argc
    sp -= sizeof(char*);
    *((int*) sp) = argc;

    //6) slot de return address (ESP inicial)
    sp -= sizeof(char*);

    delete[] parametersStack;

    return { (u32) sp, (u32) argc, argvAddr };
}
