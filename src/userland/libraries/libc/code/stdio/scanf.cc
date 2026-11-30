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

//Dispatcher del formato de scanf. Delega parsing a parse.cc y consumo a fgetc/
//ungetc de file.cc. Soporta: %d %i %o %u %x %X %s %c %p %% + ancho %Ns/%Nd/%Nc,
//+ whitespace en formato (consume cualquier whitespace del stream), + sscanf
//via FILE fake en memoria (fgetc detecta fd<0 y termina en EOF).
#include "../../includes/stdio.h"
#include "../../includes/stdarg.h"
#include "../../includes/string.h"
#include "../../includes/sys/types.h"

extern FILE *stdin;

extern int          skip_spaces  (FILE *stream);
extern int          extract_token(char *dst, int max, FILE *stream);
extern int          atoi_base    (const char *s, int base);
extern unsigned int atoi_base_u  (const char *s, int base);

static inline int fmt_is_space(int c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

static int sup_fscanf(FILE *stream, const char *fmt, va_list ap) {
    if (fmt == 0) return 0;
    char buf[32];
    int matched = 0;
    for (const char *p = fmt; *p; p++) {
        //Whitespace en el fmt: consume cualquier cantidad de whitespace del stream.
        if (fmt_is_space(*p)) { skip_spaces(stream); continue; }
        //Literal (no %): debe matchear byte a byte del stream.
        if (*p != '%') {
            int c = fgetc(stream);
            if (c != *p) { if (c != EOF) ungetc(c, stream); return matched; }
            continue;
        }
        p++;
        //Ancho opcional: %Nd, %Ns, %Nc, ...
        int width = 0;
        while (*p >= '0' && *p <= '9') { width = width * 10 + (*p - '0'); p++; }
        switch (*p) {
            case '%': {
                int c = fgetc(stream);
                if (c != '%') { if (c != EOF) ungetc(c, stream); return matched; }
                break;
            }
            case 'c': {
                //%c respeta ancho. No skipea whitespace. Sin NUL terminador.
                int count = (width > 0) ? width : 1;
                char *dst = va_arg(ap, char*);
                for (int i = 0; i < count; i++) {
                    int c = fgetc(stream);
                    if (c == EOF) return matched;
                    dst[i] = (char) c;
                }
                matched++;
                break;
            }
            case 's': {
                char *dst = va_arg(ap, char*);
                int max = (width > 0) ? width + 1 : 0x7FFFFFFF;
                int n = extract_token(dst, max, stream);
                if (n == EOF) return matched ? matched : EOF;
                if (n > 0) matched++;
                break;
            }
            case 'd':
            case 'i': {
                int n = extract_token(buf, sizeof buf, stream);
                if (n == EOF) return matched ? matched : EOF;
                int base = (*p == 'd') ? 10 : 0;              //'i' autodetecta base
                *va_arg(ap, int*) = atoi_base(buf, base);
                matched++;
                break;
            }
            case 'u':
            case 'o':
            case 'x':
            case 'X': {
                int n = extract_token(buf, sizeof buf, stream);
                if (n == EOF) return matched ? matched : EOF;
                int base = (*p == 'u') ? 10 : (*p == 'o') ? 8 : 16;
                *va_arg(ap, unsigned int*) = atoi_base_u(buf, base);
                matched++;
                break;
            }
            case 'p': {
                int n = extract_token(buf, sizeof buf, stream);
                if (n == EOF) return matched ? matched : EOF;
                *va_arg(ap, void**) = (void*) (uintptr_t) atoi_base_u(buf, 16);
                matched++;
                break;
            }
            case 0: return matched;   //%X sin especificador final
            default: break;           //especificador desconocido: se ignora
        }
    }
    return matched;
}

int fscanf(FILE *stream, const char *fmt, ...) {
    if (stream == 0) return 0;
    if ((stream->flags & FILE_CAN_READ) == 0) { stream->error = 1; return 0; }
    va_list ap;
    va_start(ap, fmt);
    int r = sup_fscanf(stream, fmt, ap);
    va_end(ap);
    return r;
}

int scanf(const char *fmt, ...) {
    if (stdin == 0) return 0;             //guard: fdopen podria haber fallado
    va_list ap;
    va_start(ap, fmt);
    int r = sup_fscanf(stdin, fmt, ap);
    va_end(ap);
    return r;
}

//sscanf usa un FILE fake en memoria: fd=-1 hace que fgetc termine en EOF
//cuando se agota el buffer, sin llamar al kernel. Comparte todo el pipeline
//(has_ungetch, extract_token, atoi_base) con la version streamed.
//NOTA: ungetc puede sobreescribir el buffer origen; sscanf modifica in-place.
//No pases string literals — pasa buffers stack o heap.
int vsscanf(const char *str, const char *fmt, va_list ap) {
    if (str == 0) return 0;
    FILE fake;
    fake.fd              = -1;
    fake.flags           = FILE_CAN_READ;
    fake.error           = 0;
    fake.eof             = 0;
    fake.buffer          = (char*) str;
    fake.posbuffer       = 0;
    fake.sizebuffer      = 0;
    fake.countdatabuffer = strlen(str);
    fake.offset          = 0;
    fake.ungetch_slot    = 0;
    fake.has_ungetch     = 0;
    return sup_fscanf(&fake, fmt, ap);
}

int sscanf(const char *str, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = vsscanf(str, fmt, ap);
    va_end(ap);
    return r;
}
