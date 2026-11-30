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

//Tabla estatica __ctype_table[256] en .rodata. Las funciones is*/to* viven
//como static inline en ctype.h para evitar call overhead. Solo la tabla
//necesita vivir en un TU compilado (una unica copia en la imagen final).
#include "../includes/ctype.h"

//Aliases cortos para la construccion de la tabla.
#define U _CT_UPPER
#define L _CT_LOWER
#define D _CT_DIGIT
#define S _CT_SPACE
#define P _CT_PUNCT
#define C _CT_CNTRL
#define H _CT_HEX
#define B _CT_BLANK

const unsigned char __ctype_table[256] = {
    //0x00..0x07: NUL SOH STX ETX EOT ENQ ACK BEL — todos CNTRL
    C,      C,      C,      C,      C,      C,      C,      C,
    //0x08..0x0F: BS \t \n \v \f \r SO SI — HT y whitespace controls
    C,      C|S|B,  C|S,    C|S,    C|S,    C|S,    C,      C,
    //0x10..0x17: DLE DC1 DC2 DC3 DC4 NAK SYN ETB
    C,      C,      C,      C,      C,      C,      C,      C,
    //0x18..0x1F: CAN EM SUB ESC FS GS RS US
    C,      C,      C,      C,      C,      C,      C,      C,
    //0x20..0x27: ' ' ! " # $ % & '
    S|B,    P,      P,      P,      P,      P,      P,      P,
    //0x28..0x2F: ( ) * + , - . /
    P,      P,      P,      P,      P,      P,      P,      P,
    //0x30..0x37: 0 1 2 3 4 5 6 7 — DIGIT
    D,      D,      D,      D,      D,      D,      D,      D,
    //0x38..0x3F: 8 9 : ; < = > ?
    D,      D,      P,      P,      P,      P,      P,      P,
    //0x40..0x47: @ A B C D E F G — A-F son UPPER + HEX
    P,      U|H,    U|H,    U|H,    U|H,    U|H,    U|H,    U,
    //0x48..0x4F: H I J K L M N O
    U,      U,      U,      U,      U,      U,      U,      U,
    //0x50..0x57: P Q R S T U V W
    U,      U,      U,      U,      U,      U,      U,      U,
    //0x58..0x5F: X Y Z [ \ ] ^ _
    U,      U,      U,      P,      P,      P,      P,      P,
    //0x60..0x67: ` a b c d e f g — a-f son LOWER + HEX
    P,      L|H,    L|H,    L|H,    L|H,    L|H,    L|H,    L,
    //0x68..0x6F: h i j k l m n o
    L,      L,      L,      L,      L,      L,      L,      L,
    //0x70..0x77: p q r s t u v w
    L,      L,      L,      L,      L,      L,      L,      L,
    //0x78..0x7F: x y z { | } ~ DEL
    L,      L,      L,      P,      P,      P,      P,      C,
    //0x80..0xFF: no-ASCII, sin flags. 128 entradas a 0.
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
