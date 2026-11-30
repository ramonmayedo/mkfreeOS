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

//Familia printf. Un unico core `vformat` con sink abstracto (callback +
//contexto opaco). Sinks disponibles: FILE* (fputc) y buffer char* (append,
//con o sin limite para snprintf).
#include "../../includes/stdio.h"
#include "../../includes/stdarg.h"
#include "convert.h"

extern FILE *stdout;

typedef void (*sink_putc)(void*, char);

static void file_sink(void *ctx, char c) {
    fputc(c, (FILE*) ctx);
}

struct str_ctx {
    char  *dst;
    size_t count;   //caracteres "producidos" (con o sin escribir al buffer)
    size_t max;     //tope del buffer; 0 = ilimitado (sprintf)
};

static void str_sink(void *ctx, char c) {
    struct str_ctx *s = (struct str_ctx*) ctx;
    //Con limite: solo escribimos si dejamos hueco al terminador NUL.
    //count sigue creciendo para reportar el "would-have-been" length (POSIX).
    if (s->max == 0 || s->count + 1 < s->max) s->dst[s->count] = c;
    s->count++;
}

static int print_str(sink_putc out, void *ctx, const char *s) {
    if (s == 0) s = "(null)";           //convencion libc — evita page fault
    int n = 0;
    while (*s) { out(ctx, *s++); n++; }
    return n;
}

//Imprime `s` con padding hasta `width` chars. `leftAlign` = padding a la
//derecha (POSIX flag '-'). `zeroFill` = padding con '0' en vez de espacio
//(solo right-align; ignorado en left-align y strings sin sentido tipico).
//Si len(s) >= width, imprime sin truncar.
static int print_padded(sink_putc out, void *ctx, const char *s,
                        int width, bool leftAlign, bool zeroFill) {
    if (s == 0) s = "(null)";
    int len = 0;
    for (const char* q = s; *q; q++) len++;
    int pad = (width > len) ? (width - len) : 0;
    char padChar = (zeroFill && !leftAlign) ? '0' : ' ';
    int n = 0;
    if (!leftAlign) {
        for (int i = 0; i < pad; i++) { out(ctx, padChar); n++; }
    }
    for (const char* q = s; *q; q++) { out(ctx, *q); n++; }
    if (leftAlign) {
        for (int i = 0; i < pad; i++) { out(ctx, ' '); n++; }
    }
    return n;
}

static void strToLower(char *s) {
    while (*s) { if (*s >= 'A' && *s <= 'F') *s += 32; s++; }
}

static int vformat(sink_putc out, void *ctx, const char *fmt, va_list ap) {
    if (fmt == 0) return 0;
    char buffer[14];
    int written = 0;
    for (const char *p = fmt; *p; p++) {
        if (*p != '%') { out(ctx, *p); written++; continue; }
        p++;
        //Parse POSIX-lite: [-][0][width]<conversion>. Sin precision,
        //length modifiers, ni width dinamico (*).
        bool leftAlign = false;
        bool zeroFill  = false;
        while (*p == '-' || *p == '0') {
            if (*p == '-') leftAlign = true;
            if (*p == '0') zeroFill  = true;
            p++;
        }
        int width = 0;
        while (*p >= '0' && *p <= '9') {
            width = width * 10 + (*p - '0');
            p++;
        }
        switch (*p) {
            case 'i':
            case 'd': IntToStrChar(va_arg(ap, int), buffer);
                      written += print_padded(out, ctx, buffer, width, leftAlign, zeroFill);
                      break;
            case 'u': UIntToStrChar(va_arg(ap, unsigned int), buffer);
                      written += print_padded(out, ctx, buffer, width, leftAlign, zeroFill);
                      break;
            case 'h':   //legacy alias de %X (hex 8 digitos mayusculas)
            case 'X': IntToHexChar((int) va_arg(ap, unsigned int), buffer, 8);
                      written += print_padded(out, ctx, buffer, width, leftAlign, zeroFill);
                      break;
            case 'x': IntToHexChar((int) va_arg(ap, unsigned int), buffer, 8);
                      strToLower(buffer);
                      written += print_padded(out, ctx, buffer, width, leftAlign, zeroFill);
                      break;
            case 'p': written += print_str(out, ctx, "0x");
                      IntToHexChar((int)(uintptr_t) va_arg(ap, void*), buffer, 8);
                      written += print_str(out, ctx, buffer); break;
            case 's': written += print_padded(out, ctx, va_arg(ap, const char*),
                                              width, leftAlign, false);
                      break;
            case 'c': {
                //Un char es longitud 1 — padding se calcula sobre 1.
                char cc = (char) va_arg(ap, int);
                if (!leftAlign) for (int i = 1; i < width; i++) { out(ctx, ' '); written++; }
                out(ctx, cc); written++;
                if (leftAlign) for (int i = 1; i < width; i++) { out(ctx, ' '); written++; }
                break;
            }
            case '%': out(ctx, '%'); written++; break;
            case 0:   out(ctx, '%'); written++; return written;
            default:  out(ctx, '%'); out(ctx, *p); written += 2; break;
        }
    }
    return written;
}

int vfprintf(FILE *stream, const char *fmt, va_list ap) {
    if (stream == 0) return 0;
    return vformat(file_sink, stream, fmt, ap);
}

int vprintf(const char *fmt, va_list ap) {
    return vfprintf(stdout, fmt, ap);
}

int vsprintf(char *str, const char *fmt, va_list ap) {
    if (str == 0) return 0;
    struct str_ctx ctx = { str, 0, 0 };     //max=0 = ilimitado
    int r = vformat(str_sink, &ctx, fmt, ap);
    str[ctx.count] = 0;
    return r;
}

//NOTA: nuestro vsnprintf con size==0 retorna 0 (mas seguro que el estandar
//C99 que dice "no escribir nada pero retornar la longitud completa"). En un
//OS embebido preferimos no invocar vformat con un sink que no puede escribir.
int vsnprintf(char *str, size_t size, const char *fmt, va_list ap) {
    if (str == 0 || size == 0) return 0;
    struct str_ctx ctx = { str, 0, size };
    int r = vformat(str_sink, &ctx, fmt, ap);
    //Terminador NUL siempre dentro del buffer, no incluido en la cuenta.
    str[ctx.count < size ? ctx.count : size - 1] = 0;
    return r;
}

int fprintf(FILE *stream, const char *fmt, ...) {
    if (stream == 0) return 0;
    va_list ap;
    va_start(ap, fmt);
    int r = vfprintf(stream, fmt, ap);
    va_end(ap);
    return r;
}

int printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vfprintf(stdout, fmt, ap);
    va_end(ap);
    return r;
}

int sprintf(char *str, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vsprintf(str, fmt, ap);
    va_end(ap);
    return r;
}

int snprintf(char *str, size_t size, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vsnprintf(str, size, fmt, ap);
    va_end(ap);
    return r;
}
