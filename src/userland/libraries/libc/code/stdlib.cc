/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

#include "../includes/stdlib.h"
#include "../includes/stdint.h"
#include "../includes/unistd.h"
#include "../includes/syscall.h"
#include "../includes/memory.h"
#include "../includes/errno.h"
#include "../includes/spin.h"   //Spinlock TTAS + LockGuard (thread-safety de malloc)

// ---------- Heap interno ----------

#define MALLOC_ALIGN 8  // minimo para double/long long en x86-32; aumentar a 16 si se usa SIMD

static inline size_t align_up(size_t n) {
    return (n + MALLOC_ALIGN - 1) & ~((size_t)(MALLOC_ALIGN - 1));
}

struct SmallocHeader {
    size_t        size;  // tamaño total del bloque (header incluido)
    unsigned char used;  // 0 = libre, 1 = ocupado
    // padding natural: 3 bytes en x86-32 → sizeof = 8, multiplo de MALLOC_ALIGN
};

static unsigned char *b_heap = 0;
static unsigned char *e_heap = 0;
       unsigned char  context = 0;   // extern en operator.cc

// ---------- Spinlock global user (thread-safety) --------------------------
//
// Sin este lock, dos threads del mismo proceso llamando new/free/realloc
// simultáneos corrompen los SmallocHeader (dos writers a `size`/`used`
// sin ordering) → punteros basura o NULL → crashes downstream en el ctor
// que fue invocado sobre this=NULL.
//
// Usa `Spinlock` de spin.h — TTAS (Test-and-Test-and-Set) con memory
// ordering explícito (acquire/release/relaxed). Cero syscall, cero
// bootstrap (zero-init estático antes de main). Sección crítica corta
// (<1µs típico) — spin aceptable frente al costo de una syscall.
static Spinlock s_mallocLock;

// ---------- malloc / free / realloc / calloc ----------
//
// Convención: `_unlocked` corre el cuerpo real SIN tomar el lock — para
// composición interna (realloc combina malloc+free bajo un solo lock).
// Los wrappers públicos toman malloc_lock() alrededor.

static void* malloc_unlocked(size_t size) {
    if (size > SIZE_MAX - sizeof(SmallocHeader)) return NULL;

    size_t mallocSize = align_up(size) + sizeof(SmallocHeader);
    if (mallocSize < sizeof(SmallocHeader) + MALLOC_ALIGN)
        mallocSize = sizeof(SmallocHeader) + MALLOC_ALIGN;

    SmallocHeader *blockMemory;

    if (b_heap == 0) {
        void* heap = sbrk(mallocSize);
        if (heap == (void*)-1) return NULL;
        b_heap = (unsigned char*)heap;
        e_heap = b_heap + mallocSize;
        blockMemory = (SmallocHeader*) b_heap;
        blockMemory->size = mallocSize;
        blockMemory->used = 1;
    } else {
        blockMemory = (SmallocHeader*) b_heap;
        while (blockMemory->used || blockMemory->size < mallocSize) {
            if (blockMemory->size == 0) return NULL;
            blockMemory = (SmallocHeader*)((unsigned char*)blockMemory + blockMemory->size);
            if (blockMemory == (SmallocHeader*) e_heap) {
                void* more = sbrk(mallocSize);
                if (more == (void*)-1) return NULL;
                blockMemory->size = mallocSize;
                blockMemory->used = 0;
                e_heap += mallocSize;
            } else if (blockMemory > (SmallocHeader*) e_heap) return NULL;
        }
        blockMemory->used = 1;
    }

    size_t restSize = blockMemory->size - mallocSize;
    if (restSize >= sizeof(SmallocHeader) + MALLOC_ALIGN) {
        SmallocHeader* partBlockMemory = (SmallocHeader*)((unsigned char*)blockMemory + mallocSize);
        *partBlockMemory = {};
        partBlockMemory->size = restSize;
        partBlockMemory->used = 0;
        blockMemory->size = mallocSize;
    }
    return ((unsigned char*)blockMemory + sizeof(SmallocHeader));
}

static void free_unlocked(void* amemory) {
    unsigned char* memoryPtr = (unsigned char*) amemory;
    if (memoryPtr == 0) return;
    if (memoryPtr < b_heap + sizeof(SmallocHeader)) return;
    if (memoryPtr >= e_heap) return;
    SmallocHeader *blockMemory = (SmallocHeader*)(memoryPtr - sizeof(SmallocHeader));
    if (blockMemory->size == 0) return;
    blockMemory->used = 0;

    SmallocHeader *partBlockMemory = (SmallocHeader*)((unsigned char*)blockMemory + blockMemory->size);
    while (partBlockMemory < (SmallocHeader*) e_heap && partBlockMemory->used == 0) {
        if (partBlockMemory->size == 0) break;
        blockMemory->size += partBlockMemory->size;
        partBlockMemory = (SmallocHeader*)((unsigned char*)blockMemory + blockMemory->size);
    }
}

void* malloc(size_t size) {
    LockGuard<Spinlock> g(&s_mallocLock);
    return malloc_unlocked(size);
}

void free(void* amemory) {
    LockGuard<Spinlock> g(&s_mallocLock);
    free_unlocked(amemory);
}

void* realloc(void* amemory, size_t asize) {
    //Todo bajo un solo lock: malloc+memcpy+free atómico respecto a la
    //free-list. Si soltamos entre malloc y free, otro thread podría
    //fusionar el bloque origen y el memcpy leería basura.
    LockGuard<Spinlock> g(&s_mallocLock);
    if (amemory == 0) return malloc_unlocked(asize);
    if (asize == 0)   { free_unlocked(amemory); return NULL; }

    SmallocHeader *blockMemory = (SmallocHeader*)((unsigned char*)amemory - sizeof(SmallocHeader));
    if (blockMemory->size == 0) return amemory;

    size_t dataSize = blockMemory->size - sizeof(SmallocHeader);
    void *newptr = malloc_unlocked(asize);
    if (!newptr) return NULL;

    size_t copySize = dataSize < asize ? dataSize : asize;
    memcpy(newptr, amemory, copySize);
    free_unlocked(amemory);
    return newptr;
}

void* calloc(size_t nmemb, size_t size) {
    //malloc ya toma el lock. memset fuera — el buffer devuelto es propiedad
    //exclusiva del caller, no toca metadata del heap.
    void* ptr = malloc(nmemb * size);
    if (ptr) memset((char*)ptr, 0, (int)(nmemb * size));
    return ptr;
}

// ---------- atoi / strtol ----------

int atoi(const char* str) {
    if (!str) return 0;

    while (*str == ' ' || *str == '\t') str++;

    int sign = 1;
    if      (*str == '-') { sign = -1; str++; }
    else if (*str == '+') { str++; }

    int value = 0;
    while (*str >= '0' && *str <= '9') {
        value = value * 10 + (*str - '0');
        str++;
    }
    return value * sign;
}

long strtol(const char* nptr, char** endptr, int base) {
    if (!nptr) {
        if (endptr) *endptr = (char*)nptr;
        return 0;
    }

    if (base != 0 && (base < 2 || base > 36)) {
        if (endptr) *endptr = (char*)nptr;
        errno = EINVAL;
        return 0;
    }

    while (*nptr == ' '  || *nptr == '\t' || *nptr == '\n' ||
           *nptr == '\r' || *nptr == '\v' || *nptr == '\f') nptr++;

    int sign = 1;
    if      (*nptr == '-') { sign = -1; nptr++; }
    else if (*nptr == '+') { nptr++; }

    if (base == 0) {
        if (*nptr == '0' && (*(nptr+1) == 'x' || *(nptr+1) == 'X'))
            { base = 16; nptr += 2; }
        else if (*nptr == '0')
            { base = 8; nptr++; }
        else
            base = 10;
    } else if (base == 16 && *nptr == '0' &&
               (*(nptr+1) == 'x' || *(nptr+1) == 'X')) {
        nptr += 2;
    }

    long result = 0;
    const char* start = nptr;
    while (*nptr) {
        int digit;
        if      (*nptr >= '0' && *nptr <= '9') digit = *nptr - '0';
        else if (*nptr >= 'a' && *nptr <= 'z') digit = *nptr - 'a' + 10;
        else if (*nptr >= 'A' && *nptr <= 'Z') digit = *nptr - 'A' + 10;
        else break;
        if (digit >= base) break;

        if (result > (LONG_MAX - digit) / base) {
            errno = ERANGE;
            if (endptr) *endptr = (char*)nptr;
            return sign == 1 ? LONG_MAX : LONG_MIN;
        }

        result = result * base + digit;
        nptr++;
    }

    if (endptr) *endptr = (char*)(nptr == start ? start : nptr);
    return result * sign;
}

static inline int isHexDigit(char c) {
    return (c >= '0' && c <= '9') ||
           (c >= 'a' && c <= 'f') ||
           (c >= 'A' && c <= 'F');
}

unsigned long strtoul(const char* nptr, char** endptr, int base) {
    if (!nptr) {
        if (endptr) *endptr = (char*)nptr;
        return 0;
    }

    if (base != 0 && (base < 2 || base > 36)) {
        if (endptr) *endptr = (char*)nptr;
        errno = EINVAL;
        return 0;
    }

    while (*nptr == ' '  || *nptr == '\t' || *nptr == '\n' ||
           *nptr == '\r' || *nptr == '\v' || *nptr == '\f') nptr++;

    int sign = 1;
    if      (*nptr == '-') { sign = -1; nptr++; }
    else if (*nptr == '+') { nptr++; }

    if (base == 0) {
        if (*nptr == '0' && (*(nptr+1) == 'x' || *(nptr+1) == 'X')
            && isHexDigit(*(nptr+2)))
            { base = 16; nptr += 2; }
        else if (*nptr == '0')
            { base = 8; nptr++; }
        else
            base = 10;
    } else if (base == 16 && *nptr == '0' &&
               (*(nptr+1) == 'x' || *(nptr+1) == 'X') &&
               isHexDigit(*(nptr+2))) {
        nptr += 2;
    }

    unsigned long result = 0;
    const char* start = nptr;
    while (*nptr) {
        int digit;
        if      (*nptr >= '0' && *nptr <= '9') digit = *nptr - '0';
        else if (*nptr >= 'a' && *nptr <= 'z') digit = *nptr - 'a' + 10;
        else if (*nptr >= 'A' && *nptr <= 'Z') digit = *nptr - 'A' + 10;
        else break;
        if (digit >= base) break;

        if (result > (ULONG_MAX - (unsigned long)digit) / (unsigned long)base) {
            errno = ERANGE;
            if (endptr) *endptr = (char*)nptr;
            return ULONG_MAX;
        }

        result = result * (unsigned long)base + (unsigned long)digit;
        nptr++;
    }

    if (endptr) *endptr = (char*)(nptr == start ? start : nptr);
    return sign < 0 ? (0UL - result) : result;
}

// ---------- control de proceso ----------

void abort(void) {
    //cmpExit=2 en el subsistema sysAdminProcess. Codigo interno; el proceso
    //termina con status -1. exit() de unistd.cc hace lo mismo pero flusheando.
    sysCall_2(sysAdminProcess, 2, (unsigned int)-1);
    while (1);
}

// ---------- aritmetica ----------

int       abs(int x)         { return x < 0 ? -x : x; }
long      labs(long x)       { return x < 0 ? -x : x; }
long long llabs(long long x) { return x < 0 ? -x : x; }

div_t div(int numer, int denom) {
    div_t r;
    r.quot = numer / denom;
    r.rem  = numer % denom;
    return r;
}

ldiv_t ldiv(long numer, long denom) {
    ldiv_t r;
    r.quot = numer / denom;
    r.rem  = numer % denom;
    return r;
}

//lldiv movido a lldiv.cc para aislar dependencia libgcc __divdi3/__moddi3.

// ---------- algoritmos ----------

static void swap_bytes(unsigned char* a, unsigned char* b, size_t size) {
    while (size--) {
        unsigned char tmp = *a;
        *a++ = *b;
        *b++ = tmp;
    }
}

static void qsort_range(unsigned char* base, size_t lo, size_t hi, size_t size,
                        int (*compar)(const void*, const void*)) {
    while (lo < hi) {
        // pivote: ultimo elemento; particion Lomuto
        unsigned char* pivot = base + hi * size;
        size_t i = lo;
        for (size_t j = lo; j < hi; j++) {
            if (compar(base + j * size, pivot) <= 0) {
                swap_bytes(base + i * size, base + j * size, size);
                i++;
            }
        }
        swap_bytes(base + i * size, pivot, size);

        // recursionar en la particion pequeña; iterar sobre la grande → profundidad O(log n)
        size_t left_len  = (i > lo) ? (i - 1 - lo) : 0;
        size_t right_len = hi - i;
        if (left_len <= right_len) {
            if (i > lo) qsort_range(base, lo, i - 1, size, compar);
            lo = i + 1;
        } else {
            qsort_range(base, i + 1, hi, size, compar);
            if (i > lo) hi = i - 1;
            else        break;
        }
    }
}

void qsort(void* base, size_t nmemb, size_t size,
           int (*compar)(const void*, const void*)) {
    if (!base || nmemb < 2 || !size || !compar) return;
    qsort_range((unsigned char*)base, 0, nmemb - 1, size, compar);
}

void* bsearch(const void* key, const void* base, size_t nmemb, size_t size,
              int (*compar)(const void*, const void*)) {
    if (!key || !base || !size || !compar) return NULL;
    size_t lo = 0, hi = nmemb;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        int cmp = compar(key, (const char*)base + mid * size);
        if      (cmp == 0) return (void*)((const char*)base + mid * size);
        else if (cmp  < 0) hi = mid;
        else               lo = mid + 1;
    }
    return NULL;
}

// ---------- pseudo-aleatorios (LCG ANSI C) ----------

static uint32_t rand_seed = 1;

void srand(unsigned int seed) { rand_seed = seed; }

int rand(void) {
    rand_seed = rand_seed * 1103515245u + 12345u;
    return (int)(rand_seed >> 1);   // 0..2^31-1 == RAND_MAX
}
