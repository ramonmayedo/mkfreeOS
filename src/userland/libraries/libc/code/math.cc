#include "../includes/math.h"

//Math libc — thin wrappers de x87 FPU (fsqrt/fsin/fcos/fpatan/etc.).
//La FPU x87 esta habilitada por el kernel al bootear (CR0.EM=0, CR0.MP=1).
//Todas las funciones asumen input en radianes para trigonometricas.

//----- sqrt ------------------------------------------------------------------

double sqrt(double x) {
    double r;
    asm ("fsqrt" : "=t"(r) : "0"(x));
    return r;
}

float sqrtf(float x) { return (float) sqrt((double) x); }

//----- trigonometricas -------------------------------------------------------
//fsin/fcos/fptan aceptan entrada en radianes en |x| < 2^63. Para argumentos
//muy grandes hay que reducir el rango manualmente — Doom siempre entra con
//valores en un rango razonable, no aplica optimizar.

double sin(double x) {
    double r;
    asm ("fsin" : "=t"(r) : "0"(x));
    return r;
}

double cos(double x) {
    double r;
    asm ("fcos" : "=t"(r) : "0"(x));
    return r;
}

double tan(double x) {
    //fptan pushea 1.0 tras el resultado — hay que descartarlo con fstp.
    double r;
    asm ("fptan; fstp %%st(0)" : "=t"(r) : "0"(x));
    return r;
}

float sinf(float x) { return (float) sin((double) x); }
float cosf(float x) { return (float) cos((double) x); }

//----- atan / atan2 ----------------------------------------------------------
//fpatan: computa arctan(ST(1) / ST(0)) y pop. ST(0) queda con el resultado
//en rango (-pi, pi] (cuadrante-aware — como atan2 POSIX).

double atan2(double y, double x) {
    double r;
    asm ("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)");
    return r;
}

double atan(double x) {
    //atan(x) = atan2(x, 1) — misma instruccion con y=x, x=1.
    return atan2(x, 1.0);
}

//----- asin / acos -----------------------------------------------------------
//x87 no tiene instruccion directa. Uso identidades trigonometricas:
//  asin(x) = atan2(x, sqrt(1 - x^2))
//  acos(x) = atan2(sqrt(1 - x^2), x)

double asin(double x) {
    return atan2(x, sqrt(1.0 - x * x));
}

double acos(double x) {
    return atan2(sqrt(1.0 - x * x), x);
}

//----- exp / log / pow -------------------------------------------------------
//x87 provee f2xm1 (2^x - 1) y fyl2x (y * log2(x)). exp/log usan cambios de
//base. Rango util limitado — para |x| grande, out of range.

double log2(double x) {
    //fyl2x: ST(1) * log2(ST(0)), pop.  Con ST(1)=1 → log2(x).
    double r;
    asm ("fyl2x" : "=t"(r) : "0"(x), "u"(1.0) : "st(1)");
    return r;
}

double log(double x) {
    //ln(x) = log2(x) / log2(e) = log2(x) * ln(2) ≈ * 0.6931...
    return log2(x) * 0.69314718055994530942;
}

double exp(double x) {
    //e^x = 2^(x * log2(e)). f2xm1 requiere argumento en [-1, 1].
    //Separar en parte entera y fraccional: 2^n * 2^f.
    double y = x * M_LOG2E;   //y = x * log2(e)
    double intPart;
    asm ("frndint" : "=t"(intPart) : "0"(y));
    double frac = y - intPart;
    double frac2m1;
    asm ("f2xm1" : "=t"(frac2m1) : "0"(frac));   //2^frac - 1
    double frac2 = frac2m1 + 1.0;                 //2^frac
    //Multiplicar por 2^intPart via fscale.
    double result;
    asm ("fscale" : "=t"(result) : "0"(frac2), "u"(intPart));
    return result;
}

double pow(double base, double exponent) {
    //pow(b, e) = exp(e * log(b)). Para base <= 0 comportamiento indefinido.
    if (base == 0.0) return 0.0;
    return exp(exponent * log(base));
}

//----- utilities -------------------------------------------------------------

double fabs(double x) {
    double r;
    asm ("fabs" : "=t"(r) : "0"(x));
    return r;
}

float fabsf(float x) { return (float) fabs((double) x); }

double floor(double x) {
    //frndint respeta el rounding mode del FPU (por default: to-nearest).
    //Para floor real: cambiar temporalmente rounding-down.
    //Truco simple: si x >= 0, restar y truncar; sino ajustar.
    //Impl portable:
    if (x >= 0.0) {
        double r; asm ("frndint" : "=t"(r) : "0"(x));   //to-nearest
        if (r > x) r -= 1.0;                            //ajuste a floor
        return r;
    } else {
        double r; asm ("frndint" : "=t"(r) : "0"(x));
        if (r > x) r -= 1.0;
        return r;
    }
}

double ceil(double x) {
    double r; asm ("frndint" : "=t"(r) : "0"(x));
    if (r < x) r += 1.0;
    return r;
}

double fmod(double x, double y) {
    //fprem calcula el modulo respetando signo de x.
    double r;
    asm ("fprem" : "=t"(r) : "0"(x), "u"(y));
    return r;
}
