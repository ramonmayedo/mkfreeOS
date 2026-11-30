#include "PS2KeyboardDecoder.h"
#include "PS2ScancodeMap.h"
#include "../../../contracts/devices/KeyCode.h"

PS2KeyboardDecoder::PS2KeyboardDecoder() : modifiers(0), extended(false) {}

bool PS2KeyboardDecoder::decode(u8 rawCode, InputEvent& out) {
    if (rawCode == 0) return false;
    //Prefijo 0xE0 -> proximo byte es extended. 0xE1 (Pause) es una secuencia
    //multi-byte que no procesamos en MVP; limpiamos flags y consumimos.
    if (rawCode == 0xE0) { extended = true;  return false; }
    if (rawCode == 0xE1) { extended = false; return false; }

    bool release = (rawCode & 0x80) != 0;
    u8   sc      = rawCode & 0x7F;
    KeyCode kc   = extended ? ps2ScancodeToKeyExtended[sc]
                            : ps2ScancodeToKey[sc];
    extended = false;   //consumido — resetear siempre, incluso si el mapeo es KEY_NONE
    if (kc == KEY_NONE) return false;

    //Actualizar modifiers dinamicos (Shift/Ctrl/Alt/GUI) antes de emitir el
    //evento — el snapshot en out.value debe reflejar el estado post-cambio.
    u32 bit = 0;
    switch (kc) {
        case KEY_LEFT_SHIFT: case KEY_RIGHT_SHIFT: bit = MOD_SHIFT; break;
        case KEY_LEFT_CTRL:  case KEY_RIGHT_CTRL:  bit = MOD_CTRL;  break;
        case KEY_LEFT_ALT:                         bit = MOD_ALT;   break;
        case KEY_RIGHT_ALT:                        bit = MOD_ALTGR; break;
        case KEY_LEFT_GUI:   case KEY_RIGHT_GUI:   bit = MOD_META;  break;
        default: break;
    }
    if (bit) {
        if (release) modifiers &= ~bit;
        else         modifiers |=  bit;
    }
    //Toggles — solo cambian de estado en PRESS (ignorar el release para no
    //cancelar el toggle inmediatamente).
    if (!release) {
        if      (kc == KEY_CAPS_LOCK)   modifiers ^= MOD_CAPS;
        else if (kc == KEY_NUM_LOCK)    modifiers ^= MOD_NUM;
        else if (kc == KEY_SCROLL_LOCK) modifiers ^= MOD_SCROLL;
    }

    out.type   = release ? INPUT_KEY_RELEASE : INPUT_KEY_PRESS;
    out.device = INPUT_DEV_KEYBOARD;
    out.code   = (u32) kc;
    out.value  = modifiers;
    return true;
}
