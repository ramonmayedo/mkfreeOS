#ifndef IUSERSTACKBUILDER_H
#define IUSERSTACKBUILDER_H
#include "UserStack.h"
#include "../../defines/types.h"

class ProcessAddressSpace;

//Construye el stack inicial usuario dentro de un address space dado.
//Precondiciones:
//  - `as` debe ser el address space ACTIVO cuando se invoca create().
//    Los stores van via CR3 actual (hardware), no via el objeto `as`.
//  - `argv` debe ser kernel-safe (sobrevivir al switch de AS). El caller
//    (ELF builder o Fork builder) es responsable de copiar userspace→kernel
//    antes de llamar aqui. El stack builder no accede a argv del padre.
class IUserStackBuilder {
public:
    virtual ~IUserStackBuilder() {}
    virtual UserStack create(ProcessAddressSpace* as, int argc, char** argv) = 0;
};

#endif
