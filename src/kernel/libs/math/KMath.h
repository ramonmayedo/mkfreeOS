#pragma once
#include "../../defines/types.h"

class KMath {
public:
    //Division entera de 64 bits sin __udivdi3.
    //En entornos bare-metal 32-bit GCC no enlaza la libreria de runtime
    //que implementa la division nativa de 64 bits; esta funcion la sustituye.
    static u64 div64(u64 a, u64 b);

    //Modulo de 64 bits sin __umoddi3. Definido como a - (a/b)*b via div64.
    static u64 mod64(u64 a, u64 b);
};
