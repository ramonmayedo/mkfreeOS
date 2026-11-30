#ifndef ELFIMAGEBUILDER_H
#define ELFIMAGEBUILDER_H
#include "IProcessImageBuilder.h"
#include "../../defines/types.h"

class IProcessHandleObject;

//Construye una imagen de proceso a partir de un handle abierto sobre un ELF.
//El builder consume el handle via IProcessHandleObject (getSize + read) —
//cualquier fuente (File via VFS, blob en RAM, stream futuro) sirve. Es
//owner del buffer intermedio durante build(); NO toma ownership del handle
//(el caller decide cuando cerrar).
class ElfImageBuilder : public IProcessImageBuilder {
public:
    ElfImageBuilder(IProcessHandleObject* file, int argc, char** argv);
    IProcessImage* build() override;

private:
    IProcessHandleObject* file;
    int    argc;
    char** argv;

    char** copyArgvToKernel();
    void   freeKernelArgv(char** kargv);
};

#endif
