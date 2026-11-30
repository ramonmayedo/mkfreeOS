#ifndef USERSTACKBUILDER_H
#define USERSTACKBUILDER_H
#include "IUserStackBuilder.h"

//Layout SysV-like: al entrar main(argc, argv), esp+0=ret addr slot,
//esp+4=argc, esp+8=argv. Compatible con el _start de la libc del proyecto.
class UserStackBuilder : public IUserStackBuilder {
public:
    UserStack create(ProcessAddressSpace* as, int argc, char** argv) override;
};

#endif
