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

#include "../includes/string.h"
#include "../includes/stdlib.h"
#include "../includes/memory.h"

// ---------- básicas ----------

size_t strlen(const char* s) {
    if (!s) return 0;
    size_t len = 0;
    while (s[len] != '\0') len++;
    return len;
}

int strcmp(const char* a, const char* b) {
    while (*a && (*a == *b)) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

char* strcpy(char* dest, const char* src) {
    if (!dest || !src) return dest;
    char* start = dest;
    while ((*dest++ = *src++) != '\0');
    return start;
}

char* strcat(char* dest, const char* src) {
    if (!dest || !src) return dest;
    char* ptr = dest;
    while (*ptr) ptr++;
    while ((*ptr++ = *src++) != '\0');
    return dest;
}

// ---------- strtok ----------

static inline int isSep(char c, const char* sep) {
    for (const char* p = sep; *p; p++)
        if (c == *p) return 1;
    return 0;
}

static char* strtok_ptr = 0;

char* strtok(char* str, const char* sep) {
    if (!sep) return 0;
    if (str) strtok_ptr = str;
    if (!strtok_ptr) return 0;

    while (*strtok_ptr && isSep(*strtok_ptr, sep)) strtok_ptr++;
    if (*strtok_ptr == '\0') { strtok_ptr = 0; return 0; }

    char* token = strtok_ptr;
    while (*strtok_ptr && !isSep(*strtok_ptr, sep)) strtok_ptr++;

    if (*strtok_ptr) { *strtok_ptr = '\0'; strtok_ptr++; }
    else             { strtok_ptr = 0; }

    return token;
}

// ---------- variantes con n ----------

char* strncpy(char* dest, const char* src, size_t n) {
    if (!dest || !src) return dest;
    size_t i = 0;
    for (; i < n && src[i] != '\0'; i++) dest[i] = src[i];
    for (; i < n; i++) dest[i] = '\0';
    return dest;
}

int strncmp(const char* a, const char* b, size_t n) {
    while (n--) {
        unsigned char ca = (unsigned char)*a;
        unsigned char cb = (unsigned char)*b;
        if (ca != cb) return ca - cb;
        if (ca == '\0') return 0;
        a++; b++;
    }
    return 0;
}

// ---------- búsqueda ----------

char* strchr(const char* s, int c) {
    if (!s) return 0;
    unsigned char uc = (unsigned char)c;
    for (; *s != '\0'; s++)
        if ((unsigned char)*s == uc) return (char*)s;
    return c == '\0' ? (char*)s : 0;
}

char* strrchr(const char* s, int c) {
    if (!s) return 0;
    unsigned char uc = (unsigned char)c;
    const char* last = 0;
    for (; *s != '\0'; s++)
        if ((unsigned char)*s == uc) last = s;
    if (c == '\0') return (char*)s;
    return (char*)last;
}

char* strstr(const char* s, const char* sub) {
    if (!s || !sub) return 0;
    if (*sub == '\0') return (char*)s;
    for (; *s != '\0'; s++) {
        const char* sp = s;
        const char* bp = sub;
        while (*sp == *bp && *bp != '\0') { sp++; bp++; }
        if (*bp == '\0') return (char*)s;
    }
    return 0;
}

// ---------- variantes seguras / reentrantes ----------

size_t strnlen(const char* s, size_t maxlen) {
    if (!s) return 0;
    size_t len = 0;
    while (len < maxlen && s[len] != '\0') len++;
    return len;
}

char* strncat(char* dest, const char* src, size_t n) {
    if (!dest || !src) return dest;
    char* ptr = dest;
    while (*ptr) ptr++;
    while (n-- && *src) *ptr++ = *src++;
    *ptr = '\0';
    return dest;
}

char* strtok_r(char* str, const char* sep, char** saveptr) {
    if (!sep || !saveptr) return 0;
    if (str) *saveptr = str;
    if (!*saveptr) return 0;

    while (**saveptr && isSep(**saveptr, sep)) (*saveptr)++;
    if (**saveptr == '\0') { *saveptr = 0; return 0; }

    char* token = *saveptr;
    while (**saveptr && !isSep(**saveptr, sep)) (*saveptr)++;

    if (**saveptr) { **saveptr = '\0'; (*saveptr)++; }
    else           { *saveptr = 0; }

    return token;
}

// ---------- asignación dinámica ----------

char* strdup(const char* s) {
    if (!s) return 0;
    size_t len = strlen(s) + 1;
    char* copy = (char*)malloc(len);
    if (!copy) return 0;
    return (char*)memcpy(copy, s, len);
}

// ---------- exploración de conjuntos de caracteres ----------

size_t strspn(const char* s, const char* accept) {
    if (!s || !accept) return 0;
    size_t count = 0;
    while (s[count] && isSep(s[count], accept)) count++;
    return count;
}

size_t strcspn(const char* s, const char* reject) {
    if (!s || !reject) return s ? strlen(s) : 0;
    size_t count = 0;
    while (s[count] && !isSep(s[count], reject)) count++;
    return count;
}

char* strpbrk(const char* s, const char* accept) {
    if (!s || !accept) return 0;
    for (; *s != '\0'; s++)
        if (isSep(*s, accept)) return (char*)s;
    return 0;
}
