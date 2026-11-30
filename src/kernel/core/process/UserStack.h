#ifndef USERSTACK_H
#define USERSTACK_H
#include "../../defines/types.h"

//Layout inicial del stack usuario tras colocar argc/argv/env.
//top:  ESP con el que arrancara el thread (apunta al slot de "return addr").
//argc: valor placed on stack, expuesto para introspeccion.
//argv: direccion virtual del array argv[] on stack.
struct UserStack {
    u32 top;
    u32 argc;
    u32 argv;
};

#endif
