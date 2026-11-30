#ifndef STRING_H
#define STRING_H

#include <stddef.h>

size_t strlen (const char* s);
int    strcmp (const char* a,   const char* b);
char*  strcpy (char* dest,      const char* src);
char*  strcat (char* dest,      const char* src);
char*  strtok (char* str,       const char* sep);

char*  strncpy(char* dest,      const char* src, size_t n);
int    strncmp(const char* a,   const char* b,   size_t n);
char*  strchr (const char* s,   int c);
char*  strrchr(const char* s,   int c);
char*  strstr (const char* s,   const char* sub);

size_t strnlen (const char* s,  size_t maxlen);
char*  strncat (char* dest,     const char* src, size_t n);
char*  strtok_r(char* str,      const char* sep, char** saveptr);
char*  strdup  (const char* s);

size_t strspn (const char* s, const char* accept);
size_t strcspn(const char* s, const char* reject);
char*  strpbrk(const char* s, const char* accept);

#endif
