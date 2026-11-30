#include "KMath.h"

u64 KMath::div64(u64 a, u64 b) {
    if (b == 0 || a == 0) return 0;

    //Normalizar: reducir b a 32 bits desplazando ambos operandos la misma
    //cantidad. La proporcion se conserva; se pierde 1 bit de precision por
    //iteracion, aceptable para contadores y porcentajes.
    while ((b >> 32) != 0) {
        a >>= 1;
        b >>= 1;
    }

    u32 d  = (u32)b;
    if (d == 0) return 0;

    u32 hi = (u32)(a >> 32);
    u32 lo = (u32)a;

    //Caso comun: dividendo cabe en 32 bits, division directa.
    if (hi == 0) return lo / d;

    //Dividendo de 64 bits, divisor de 32 bits.
    //Descomponer: calcular cociente de la mitad alta y su resto, luego
    //completar la mitad baja con la instruccion divl de x86 (EDX:EAX / r32).
    //Como rem = hi % d < d, el cociente de la segunda division cabe en 32 bits
    //y divl no desborda.
    u32 qhi = hi / d;
    u32 rem  = hi % d;
    u32 qlo;
    asm volatile("divl %2"
        : "=a"(qlo), "=d"(rem)
        : "rm"(d), "0"(lo), "1"(rem));

    return ((u64)qhi << 32) | qlo;
}

u64 KMath::mod64(u64 a, u64 b) {
    if (b == 0) return 0;
    return a - div64(a, b) * b;
}
