#ifndef STDIO_H
#define STDIO_H

#include <stddef.h>
#include <stdarg.h>
#include <sys/types.h>

//Banderas de modo/buffer del FILE. eof y error tienen campos dedicados en la
//struct FILE — no viven en flags para que feof/ferror/clearerr sean triviales
//y no dependan de precedencia bitwise.
#define FILE_CAN_READ   0x01
#define FILE_CAN_WRITE  0x02
#define FILE_CAN_RW     0x03
#define FILE_UNBUFFER   0x10
#define BUFFER_READ     0x20
#define BUFFER_WRITE    0x40
#define FILE_APPEND     0x80
#define FILE_STATIC     0x100   //no free/close en fclose (stdin/stdout/stderr)

//Definiciones
#define EOF             -1
#define SIZE_BUFFER     2048

//Para fseek
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

typedef struct FILE {
    int    fd;
    int    flags;
    int    error;              //!= 0 tras I/O fallido; se limpia con clearerr
    int    eof;                //1 tras leer hasta el final; se limpia con clearerr o reposicion
    char  *buffer;
    size_t posbuffer;
    size_t sizebuffer;
    size_t countdatabuffer;
    off_t  offset;             //posicion logica (usada por FILE_APPEND)
    int    ungetch_slot;       //char pushed back cuando no cabe en buffer
    int    has_ungetch;        //1 si ungetch_slot valido (fallback para streams unbuffered)
    struct FILE *next_open;    //enlazado en la lista global de streams abiertos
} FILE;

FILE*  fopen  (const char* path, const char* mode);
FILE*  fdopen (int fd, const char* mode);
size_t fread  (void* abuffer,       size_t size, size_t n, FILE* stream);
size_t fwrite (const void* abuffer, size_t size, size_t n, FILE* stream);
int    fclose (FILE* stream);
int    feof   (FILE* stream);
int    fgetpos(FILE* stream, fpos_t *apos);
int    fsetpos(FILE* stream, const fpos_t *apos);
int    fseek  (FILE* stream, long aoffset, int awhence);
void   rewind (FILE* stream);
long   ftell  (FILE* stream);
int    fgetc  (FILE* stream);
int    ungetc (int c, FILE* stream);
char*  fgets  (char *string, int n, FILE* stream);
char*  gets   (char *string);
int    fputc  (int c, FILE* stream);
int    fputs  (const char *string, FILE* stream);
int    remove (const char *path);
int    rename (const char *name, const char *newname);
void   clearerr(FILE* stream);
int    fprintf  (FILE *stream, const char *string, ...);
int    printf   (const char *string, ...);
int    sprintf  (char *str,    const char *string, ...);
int    snprintf (char *str, size_t size, const char *string, ...);
int    vfprintf (FILE *stream, const char *string, va_list ap);
int    vprintf  (const char *string, va_list ap);
int    vsprintf (char *str,    const char *string, va_list ap);
int    vsnprintf(char *str, size_t size, const char *string, va_list ap);
int    putchar(const int c);
int    getchar(void);
int    puts   (const char *string);
int    fscanf (FILE *stream, const char *string, ...);
int    ferror (FILE *stream);
int    scanf  (const char *string, ...);
int    sscanf (const char *str, const char *string, ...);
int    vsscanf(const char *str, const char *string, va_list ap);
int    fflush (FILE* stream);

#endif
