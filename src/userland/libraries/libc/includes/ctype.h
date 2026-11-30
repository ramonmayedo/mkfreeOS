#ifndef CTYPE_H
#define CTYPE_H

//C89/C99/POSIX character classification + case conversion. Implementacion via
//tabla lookup __ctype_table[256] (patron glibc/musl). Funciones static inline
//en este header — cada TU genera su copia (~5 instrucciones), evita call
//overhead en parsers hot (scanf, atoi_base, etc). La tabla es unica (.rodata).

#ifndef EOF
#define EOF (-1)
#endif

extern const unsigned char __ctype_table[256];

//Flags internos — expuestos por si algun modulo quiere combinaciones custom.
//La API publica son las funciones is*/to* de abajo.
#define _CT_UPPER  0x01    //'A'..'Z'
#define _CT_LOWER  0x02    //'a'..'z'
#define _CT_DIGIT  0x04    //'0'..'9'
#define _CT_SPACE  0x08    //' ', '\t', '\n', '\v', '\f', '\r'
#define _CT_PUNCT  0x10    //printable no alfanumerico no espacio
#define _CT_CNTRL  0x20    //0..31, 127 (DEL)
#define _CT_HEX    0x40    //'a'..'f', 'A'..'F' (solo letras hex)
#define _CT_BLANK  0x80    //' ', '\t' solamente

//Classification — mask AND directo sobre la tabla.
static inline int isalpha (int c) { return __ctype_table[(unsigned char) c] & (_CT_UPPER | _CT_LOWER); }
static inline int isdigit (int c) { return __ctype_table[(unsigned char) c] & _CT_DIGIT; }
static inline int isalnum (int c) { return __ctype_table[(unsigned char) c] & (_CT_UPPER | _CT_LOWER | _CT_DIGIT); }
static inline int isspace (int c) { return __ctype_table[(unsigned char) c] & _CT_SPACE; }
static inline int isupper (int c) { return __ctype_table[(unsigned char) c] & _CT_UPPER; }
static inline int islower (int c) { return __ctype_table[(unsigned char) c] & _CT_LOWER; }
static inline int iscntrl (int c) { return __ctype_table[(unsigned char) c] & _CT_CNTRL; }
static inline int ispunct (int c) { return __ctype_table[(unsigned char) c] & _CT_PUNCT; }
static inline int isxdigit(int c) { return __ctype_table[(unsigned char) c] & (_CT_DIGIT | _CT_HEX); }
static inline int isblank (int c) { return __ctype_table[(unsigned char) c] & _CT_BLANK; }

//isprint/isgraph por rango directo (evita añadir un bit _CT_PRINT redundante).
//Con c=EOF (-1), la comparacion signed `c >= 0x20` es false — retorna 0 correcto.
static inline int isprint (int c) { return c >= 0x20 && c <= 0x7E; }
static inline int isgraph (int c) { return c >= 0x21 && c <= 0x7E; }

//POSIX extension — no ISO C moderno pero comun en libcs Unix.
static inline int isascii (int c) { return c >= 0 && c <= 0x7F; }
static inline int toascii (int c) { return c & 0x7F; }

//Case conversion — guard EOF explicito (POSIX). Delta 'A'-'a' evita asumir ASCII
//(aunque en ASCII sean equivalentes a +/-32, el codigo queda mas portable).
static inline int toupper(int c) {
    if (c == EOF) return EOF;
    return (__ctype_table[(unsigned char) c] & _CT_LOWER) ? c - 'a' + 'A' : c;
}

static inline int tolower(int c) {
    if (c == EOF) return EOF;
    return (__ctype_table[(unsigned char) c] & _CT_UPPER) ? c - 'A' + 'a' : c;
}

#endif
