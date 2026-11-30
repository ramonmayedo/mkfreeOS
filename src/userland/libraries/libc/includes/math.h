#ifndef MATH_H
#define MATH_H

//Math libc — implementado con instrucciones x87 nativas (fsqrt/fsin/fcos/
//fpatan/etc.). La FPU esta habilitada por el kernel (ver IRQ_FPU_ERROR
//en IrqLines.h). Sin dep de SSE — compatible con -mno-sse del toolchain.

#define M_PI       3.14159265358979323846
#define M_PI_2     1.57079632679489661923
#define M_PI_4     0.78539816339744830962
#define M_E        2.71828182845904523536
#define M_SQRT2    1.41421356237309504880
#define M_LOG2E    1.44269504088896340736

//Trigonometricas (radianes).
double sin  (double x);
double cos  (double x);
double tan  (double x);
double asin (double x);
double acos (double x);
double atan (double x);
double atan2(double y, double x);

//Potencias.
double sqrt(double x);
double pow (double base, double exp);
double exp (double x);
double log (double x);
double log2(double x);

//Utilities.
double fabs (double x);
double floor(double x);
double ceil (double x);
double fmod (double x, double y);

//Float variants (para APIs POSIX que las esperan).
float  sqrtf (float x);
float  sinf  (float x);
float  cosf  (float x);
float  fabsf (float x);

#endif
