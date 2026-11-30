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

//Familia FILE de la libc. open/close/read/write viven en stdio/lowio.cc.
//printf/scanf en stdio/print.cc y stdio/scan.cc. putchar/getchar en stdio/console.cc.
//Registro global de streams abiertos: lista enlazada via FILE::next_open,
//usada por fflush(NULL) y por exit() para no perder buffered writes.
#include "../../includes/stdio.h"
#include "../../includes/unistd.h"
#include "../../includes/stdlib.h"
#include "../../includes/syscall.h"
#include "../../includes/string.h"
#include "../../includes/errno.h"

extern FILE *stdout;
extern FILE *stdin;
extern FILE *stderr;

//Definiciones del kernel para el flag k que se pasa a open()
#define FILE_R                0x1
#define FILE_W                0x2
#define FILE_RW               0x3
#define FILE_TRUNCATE         0x4
#define FILE_CREATE           0x8

enum commandFileSystem {
    cmfDeleteFile = 2, cmfMoveFile = 5
};

//Lista enlazada de streams abiertos. Head local a este TU; recorrida solo
//desde fflush(NULL). En single-threaded no requiere sincronizacion.
static FILE *g_open_streams = 0;

static void register_stream(FILE *s) {
    s->next_open = g_open_streams;
    g_open_streams = s;
}

static void unregister_stream(FILE *s) {
    FILE **cur = &g_open_streams;
    while (*cur) {
        if (*cur == s) { *cur = s->next_open; s->next_open = 0; return; }
        cur = &(*cur)->next_open;
    }
}

int flagsresult(const char* mode, int *kflag) {
    int flags = 0, k = 0;
    if (mode == 0 || *mode == 0) { *kflag = 0; return 0; }
    switch (*mode++) {
        case 'r': flags |= FILE_CAN_READ;
                  k |= FILE_R; break;
        case 'w': flags |= FILE_CAN_WRITE;
                  k |= FILE_W | FILE_TRUNCATE | FILE_CREATE; break;
        case 'a': flags |= FILE_CAN_WRITE | FILE_APPEND;
                  k |= FILE_W | FILE_CREATE; break;
        default: break;
    }
    //Flags secundarios: '+' extiende a lectura/escritura, 'b' es no-op.
    while (*mode) {
        if (*mode == '+') { flags |= FILE_CAN_READ | FILE_CAN_WRITE; k |= FILE_RW; }
        mode++;
    }
    *kflag = k;
    return flags;
}

FILE* fopen(const char* path, const char* mode) {
    int fd, kflags = 0, flags = 0;
    flags = flagsresult(mode, &kflags);
    fd = open(path, kflags);
    if (fd < 0) { errno = ENOENT; return 0; }

    FILE* stream = (FILE*) malloc(sizeof (FILE));
    if (stream == 0) { close(fd); errno = ENOMEM; return 0; }
    stream->buffer = (char*) malloc(SIZE_BUFFER);
    if (stream->buffer == 0) { free(stream); close(fd); errno = ENOMEM; return 0; }

    stream->fd = fd;
    stream->flags = flags;
    stream->error = 0;
    stream->eof = 0;
    stream->posbuffer = 0;
    stream->sizebuffer = SIZE_BUFFER;
    stream->countdatabuffer = 0;
    stream->offset = 0;
    stream->ungetch_slot = 0;
    stream->has_ungetch = 0;
    stream->next_open = 0;
    register_stream(stream);
    return stream;
}

FILE* fdopen(int fd, const char* mode) {
    int kflags = 0;
    FILE* stream = (FILE*) malloc(sizeof (FILE));
    if (stream == 0) { errno = ENOMEM; return 0; }
    stream->fd = fd;
    stream->flags = flagsresult(mode, &kflags) | FILE_UNBUFFER;
    stream->error = 0;
    stream->eof = 0;
    stream->buffer = 0;
    stream->posbuffer = 0;
    stream->sizebuffer = SIZE_BUFFER;
    stream->countdatabuffer = 0;
    stream->offset = 0;
    stream->ungetch_slot = 0;
    stream->has_ungetch = 0;
    stream->next_open = 0;
    register_stream(stream);
    return stream;
}

size_t fread(void* abuffer, size_t size, size_t n, FILE* stream) {
    if (stream == 0 || size == 0 || n == 0) { if (stream == 0) errno = EINVAL; return 0; }
    if ((stream->flags & FILE_CAN_READ) == 0) { stream->error = 1; errno = EBADF; return 0; }
    if (stream->eof || stream->error) return 0;

    size_t bsize = size * n;
    size_t bytes_read = 0;
    for (size_t i = 0; i < bsize; i++) {
        int c = fgetc(stream);
        if (stream->error || stream->eof) return bytes_read / size;
        ((char*) abuffer)[i] = (char) c;
        bytes_read++;
    }
    return n;
}

int fgetc(FILE* stream) {
    if (stream == 0) { errno = EINVAL; return 0; }
    if ((stream->flags & FILE_CAN_READ) == 0) { stream->error = 1; errno = EBADF; return 0; }
    if (stream->has_ungetch) {                //pushback slot tiene prioridad
        stream->has_ungetch = 0;
        stream->eof = 0;
        return stream->ungetch_slot;
    }
    if (stream->eof) return EOF;

    //FILE_UNBUFFER (stdin/stdout/stderr desde fdopen tienen buffer=NULL):
    //lee directo un byte al stack. El path bufferizado abajo haria un
    //load desde stream->buffer[i] = NULL[i] → PF err=0x05 en userspace.
    if (stream->flags & FILE_UNBUFFER) {
        unsigned char b;
        ssize_t r = read(stream->fd, &b, 1);
        if (r < 0)  { stream->error = 1; errno = EIO; return EOF; }
        if (r == 0) { stream->eof = 1;   return EOF; }
        return b;
    }

    if (stream->posbuffer >= stream->countdatabuffer) {
        if (stream->fd < 0) { stream->eof = 1; return EOF; }   //FILE en memoria (sscanf)
        if (stream->flags & BUFFER_WRITE) fflush(stream);
        ssize_t r = read(stream->fd, stream->buffer, stream->sizebuffer);
        if (r < 0)  { stream->error = 1; errno = EIO; return EOF; }
        if (r == 0) { stream->eof = 1;   return EOF; }
        stream->countdatabuffer = (size_t) r;
        stream->posbuffer = 0;
    }
    stream->flags |= BUFFER_READ;
    return (unsigned char) stream->buffer[stream->posbuffer++];
}

int ungetc(int c, FILE *stream) {
    if (stream == 0 || c == EOF) return EOF;
    //Estrategia 1: decrementar posbuffer si hay hueco (deshace un fgetc previo).
    if (stream->posbuffer > 0 && stream->buffer != 0) {
        stream->posbuffer--;
        stream->buffer[stream->posbuffer] = (char) c;
        stream->eof = 0;
        return (unsigned char) c;
    }
    //Estrategia 2: slot dedicado. Necesario para streams unbuffered (stdin) o
    //buffer vacio antes de la primera lectura. C89/C99: solo 1 char garantizado.
    if (stream->has_ungetch) return EOF;
    stream->ungetch_slot = (unsigned char) c;
    stream->has_ungetch = 1;
    stream->eof = 0;
    return (unsigned char) c;
}

int fflush(FILE* stream) {
    if (stream == 0) {
        //fflush(NULL): flushea todos los streams abiertos (POSIX).
        int err = 0;
        for (FILE *s = g_open_streams; s != 0; s = s->next_open) {
            if (fflush(s) == EOF) err = EOF;
        }
        return err;
    }
    if (stream->flags & BUFFER_READ) {
        off_t pos = (off_t) stream->posbuffer - (off_t) stream->countdatabuffer;
        if (pos != 0) lseek(stream->fd, pos, SEEK_CUR);
        stream->countdatabuffer = 0;
        stream->posbuffer = 0;
        stream->flags &= ~BUFFER_READ;
        stream->eof = 0;
        stream->has_ungetch = 0;
    } else if (stream->posbuffer > 0) {
        //Loop hasta agotar posbuffer o error — write() puede escribir parcial.
        size_t total = 0;
        while (total < stream->posbuffer) {
            ssize_t r = write(stream->fd, stream->buffer + total, stream->posbuffer - total);
            if (r <= 0) { stream->error = 1; errno = EIO; return EOF; }
            total += (size_t) r;
        }
        stream->flags &= ~BUFFER_WRITE;
        stream->posbuffer = 0;
        return (int) total;
    }
    return 0;
}

size_t fwrite(const void* abuffer, size_t size, size_t n, FILE* stream) {
    if (stream == 0 || size == 0 || n == 0) { if (stream == 0) errno = EINVAL; return 0; }
    if ((stream->flags & FILE_CAN_WRITE) == 0) { stream->error = 1; errno = EBADF; return 0; }
    size_t bsize = size * n;

    if (stream->flags & FILE_APPEND) lseek(stream->fd, 0, SEEK_END);
    if (stream->flags & BUFFER_READ) fflush(stream);
    if (bsize > stream->sizebuffer || (stream->flags & FILE_UNBUFFER)) {
        //Loop write parcial.
        size_t total = 0;
        while (total < bsize) {
            ssize_t r = write(stream->fd, (const char*) abuffer + total, bsize - total);
            if (r <= 0) { stream->error = 1; errno = EIO; return total / size; }
            total += (size_t) r;
        }
        return n;
    }
    //Path bufferizado — fputc maneja el flush cuando se llena.
    char* c = (char*) abuffer;
    for (size_t i = 0; i < bsize; i++, c++) {
        if (fputc(*c, stream) == EOF) return i / size;
    }
    return n;
}

int fputc(int c, FILE* stream) {
    if (stream == 0) { errno = EINVAL; return 0; }
    if ((stream->flags & FILE_CAN_WRITE) == 0) { stream->error = 1; errno = EBADF; return 0; }
    if (stream->flags & FILE_UNBUFFER) {
        if (stream->flags & FILE_APPEND) lseek(stream->fd, 0, SEEK_END);
        char b = (char) c;
        ssize_t error = write(stream->fd, &b, 1);
        if (error < 0) { stream->error = 1; errno = EIO; return EOF; }
        return (unsigned char) b;
    }

    if (stream->posbuffer >= (stream->sizebuffer - 1)) {
        int error = fflush(stream);
        if (error == EOF) { stream->error = 1; return EOF; }
    }
    stream->buffer[stream->posbuffer++] = (char) c;
    stream->flags |= BUFFER_WRITE;
    return (unsigned char) c;
}

int fclose(FILE* stream) {
    if (stream == 0) { errno = EINVAL; return EOF; }
    int flush_err = fflush(stream);
    //FILE_STATIC (stdin/stdout/stderr): solo flush, no libera ni cierra fd.
    if (stream->flags & FILE_STATIC) return flush_err;
    int close_err = close(stream->fd);
    unregister_stream(stream);
    free(stream->buffer);
    free(stream);
    return (flush_err == EOF || close_err < 0) ? EOF : 0;
}

int feof(FILE* stream) {
    if (stream == 0) return 0;
    return stream->eof;
}

int ferror(FILE *stream) {
    if (stream == 0) return 0;
    return stream->error;
}

int fgetpos(FILE* stream, fpos_t *apos) {
    if (stream == 0) { errno = EINVAL; return 0; }
    *apos = (fpos_t) ftell(stream);
    return 0;
}

int fsetpos(FILE* stream, const fpos_t *apos) {
    if (stream == 0) { errno = EINVAL; return 0; }
    return (int) lseek(stream->fd, (off_t) *apos, SEEK_SET);
}

void clearerr(FILE* stream) {
    if (stream == 0) return;
    stream->error = 0;
    stream->eof   = 0;
}

int fseek(FILE* stream, long aoffset, int awhence) {
    if (stream == 0) { errno = EINVAL; return -1; }
    fflush(stream);
    off_t r = lseek(stream->fd, (off_t) aoffset, awhence);
    stream->countdatabuffer = 0;
    stream->posbuffer = 0;
    stream->flags &= ~(BUFFER_READ | BUFFER_WRITE);
    stream->eof = 0;
    stream->has_ungetch = 0;
    if (r < 0) { errno = EINVAL; return -1; }
    return 0;
}

void rewind(FILE* stream) {
    if (stream == 0) return;
    clearerr(stream);
    fseek(stream, 0L, SEEK_SET);
}

long ftell(FILE* stream) {
    if (stream == 0) { errno = EINVAL; return -1L; }
    if (stream->error) return -1L;
    long pos = (long) lseek(stream->fd, 0, SEEK_CUR);
    if (stream->flags & BUFFER_READ)       pos -= (long)(stream->countdatabuffer - stream->posbuffer);
    else if (stream->flags & BUFFER_WRITE) pos += (long) stream->posbuffer;
    return pos;
}

int remove(const char *path) {
    return sysCall_2(sysFileSystem, cmfDeleteFile, (uintptr_t) path);
}

int rename(const char *name, const char *newname) {
    return sysCall_3(sysFileSystem, cmfMoveFile, (uintptr_t) name, (uintptr_t) newname);
}
