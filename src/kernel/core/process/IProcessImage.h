#ifndef IPROCESSIMAGE_H
#define IPROCESSIMAGE_H
#include "../../defines/types.h"

class ProcessAddressSpace;

//Imagen materializada de un proceso: address space listo, con paginas mapeadas
//y datos copiados, stack usuario con argc/argv colocados. Process la consume
//sin saber si vino de un ELF, de fork(), o de otra fuente.
//Ownership: la imagen NO es duena del addressSpace tras materializar — solo
//lo expone. Process toma ownership en su ctor; la imagen puede destruirse.
class IProcessImage {
public:
    virtual ~IProcessImage() {}
    virtual ProcessAddressSpace* addressSpace() = 0;
    virtual u32                   entryPoint() = 0;        //EIP inicial
    virtual u32                   userStackTop() = 0;      //ESP inicial (post argc/argv)
    virtual u32                   heapStart() = 0;         //base del heap (primera pag post-BSS)
    virtual u32                   threadStackPool() = 0;   //pool de stacks para threads futuros
};

#endif
