#ifndef STDLIB_H
#define STDLIB_H

#include <stddef.h>
#include <limits.h>

// ---------- tipos div ----------
typedef struct { int       quot; int       rem; } div_t;
typedef struct { long      quot; long      rem; } ldiv_t;
typedef struct { long long quot; long long rem; } lldiv_t;

#define RAND_MAX 2147483647

// ---------- memoria dinamica ----------
void* malloc(size_t size);
void  free(void* ptr);
void* realloc(void* ptr, size_t size);
void* calloc(size_t nmemb, size_t size);

// ---------- control de proceso ----------
void exit(int status);   // implementada en unistd.cc
__attribute__((noreturn)) void abort(void);

// ---------- conversion numerica ----------
int           atoi(const char* str);
long          strtol(const char* nptr,  char** endptr, int base);
unsigned long strtoul(const char* nptr, char** endptr, int base);

// ---------- aritmetica ----------
int       abs(int x);
long      labs(long x);
long long llabs(long long x);

div_t   div(int numer,       int denom);
ldiv_t  ldiv(long numer,     long denom);
lldiv_t lldiv(long long numer, long long denom);

// ---------- algoritmos ----------
void  qsort(void* base, size_t nmemb, size_t size,
            int (*compar)(const void*, const void*));
void* bsearch(const void* key, const void* base, size_t nmemb, size_t size,
              int (*compar)(const void*, const void*));

// ---------- generacion de numeros pseudo-aleatorios ----------
int  rand(void);
void srand(unsigned int seed);

#endif
