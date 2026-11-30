#include "KeyboardLayout.h"
#include <stdio.h>

KeyboardLayout::KeyboardLayout() {
    //Estado por defecto: todo KEY_NONE_CP (silencio) hasta que load() lo llene.
    for (int i = 0; i < KEY_COUNT; i++)
        for (int j = 0; j < 4; j++)
            table[i][j] = KEY_NONE_CP;
}

bool KeyboardLayout::load(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    unsigned int expected = (unsigned int) sizeof(table);
    unsigned int r = (unsigned int) fread(table, 1, expected, f);
    fclose(f);
    return r == expected;
}

unsigned int KeyboardLayout::translate(unsigned int kc, unsigned int mods) const {
    if (kc == 0 || kc >= (unsigned) KEY_COUNT) return KEY_NONE_CP;
    //Prioridad de columna: AltGr > Ctrl > Shift > Normal. Match con el enum
    //LayoutModifier del generador Python.
    int col;
    if      (mods & MOD_ALTGR) col = 3;
    else if (mods & MOD_CTRL)  col = 2;
    else if (mods & MOD_SHIFT) col = 1;
    else                       col = 0;
    unsigned int cp = table[kc][col];
    //CapsLock: si la letra base (col 0) es a-z ASCII, invertimos Shift para
    //esta tecla. Sin afectar a otras teclas (digitos, simbolos AltGr, etc.).
    if (mods & MOD_CAPS) {
        unsigned int baseCp = table[kc][0];
        if (baseCp >= 0x61 && baseCp <= 0x7A) {   //a-z
            //Toggle col 0 <-> col 1 (o 2/3 → dejamos como esta; CapsLock no
            //debe afectar Ctrl/AltGr).
            if (col == 0) cp = table[kc][1];
            else if (col == 1) cp = table[kc][0];
        }
    }
    return cp;
}
