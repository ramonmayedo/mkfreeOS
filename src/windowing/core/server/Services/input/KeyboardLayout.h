#ifndef KEYBOARDLAYOUT_H
#define KEYBOARDLAYOUT_H
#include <input.h>

//Layout .klm cargado en memoria — indexado por KeyCode + columna de modifier.
//Traduce (KeyCode, KeyModifier bitfield) → codepoint Unicode. Fallback
//KEY_NONE_CP (0xFFFFFFFF) para teclas que no producen carácter en ese estado.
//
//Formato .klm en disco: char32_t[KEY_COUNT][4] little-endian, 1680 bytes hoy.
class KeyboardLayout {
public:
    static const unsigned int KEY_NONE_CP = 0xFFFFFFFFu;

    KeyboardLayout();
    //Carga un .klm binario. Retorna true si OK; false si file no existe o
    //tamano invalido — en cuyo caso la tabla queda toda KEY_NONE_CP.
    bool load(const char* path);
    //Traduce KeyCode + modifier bitfield → codepoint Unicode (o KEY_NONE_CP).
    unsigned int translate(unsigned int keycode, unsigned int modifiers) const;
private:
    unsigned int table[KEY_COUNT][4];
};

#endif
