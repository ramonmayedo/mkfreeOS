#ifndef KEYCODE_H
#define KEYCODE_H
#include "../../defines/types.h"

//KeyCode fisico — SIN idioma, SIN caracter. El driver PS/2 (u otros) emite
//esto en InputEvent.code para eventos INPUT_KEY_PRESS/RELEASE. La traduccion
//a Unicode la hace el consumidor (WindowServer) usando archivos .klm.
enum KeyCode : u32 {
    KEY_NONE = 0,

    //Fila F
    KEY_ESC,
    KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6,
    KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_F12,
    KEY_PRINT_SCREEN, KEY_SCROLL_LOCK, KEY_PAUSE,

    //Fila numeros/simbolos
    KEY_BACKTICK,
    KEY_1, KEY_2, KEY_3, KEY_4, KEY_5,
    KEY_6, KEY_7, KEY_8, KEY_9, KEY_0,
    KEY_MINUS, KEY_EQUAL, KEY_BACKSPACE,

    //Fila QWERTY
    KEY_TAB,
    KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T,
    KEY_Y, KEY_U, KEY_I, KEY_O, KEY_P,
    KEY_LEFT_BRACKET, KEY_RIGHT_BRACKET, KEY_BACKSLASH,

    //Fila ASDF
    KEY_CAPS_LOCK,
    KEY_A, KEY_S, KEY_D, KEY_F, KEY_G,
    KEY_H, KEY_J, KEY_K, KEY_L,
    KEY_SEMICOLON, KEY_APOSTROPHE, KEY_ENTER,

    //Fila ZXCV
    KEY_LEFT_SHIFT,
    KEY_Z, KEY_X, KEY_C, KEY_V, KEY_B,
    KEY_N, KEY_M,
    KEY_COMMA, KEY_PERIOD, KEY_SLASH, KEY_RIGHT_SHIFT,

    //Fila mods + espacio
    KEY_LEFT_CTRL, KEY_LEFT_GUI, KEY_LEFT_ALT,
    KEY_SPACE,
    KEY_RIGHT_ALT, KEY_RIGHT_GUI, KEY_MENU, KEY_RIGHT_CTRL,

    //Navegacion (requieren 0xE0 en PS/2 Set 1 — hoy mapeadas a KEY_NONE por el
    //decoder MVP que no procesa 0xE0. Se pondran cuando exista el state machine).
    KEY_INSERT, KEY_HOME, KEY_PAGE_UP,
    KEY_DELETE, KEY_END, KEY_PAGE_DOWN,
    KEY_UP, KEY_LEFT, KEY_DOWN, KEY_RIGHT,

    //Keypad
    KEY_NUM_LOCK,
    KEY_KP_DIVIDE, KEY_KP_MULTIPLY, KEY_KP_MINUS, KEY_KP_PLUS, KEY_KP_ENTER,
    KEY_KP_0, KEY_KP_1, KEY_KP_2, KEY_KP_3, KEY_KP_4,
    KEY_KP_5, KEY_KP_6, KEY_KP_7, KEY_KP_8, KEY_KP_9,
    KEY_KP_PERIOD,

    //ABI-append zone — nuevas keys al final para no desplazar valores previos
    //(compatibilidad de wire + .klm files antiguos).
    KEY_INTL_BACKSLASH,   //ISO 102: tecla entre LEFT_SHIFT y Z (< > | en ES)
    //Multimedia (todas extendidas 0xE0 <byte>)
    KEY_PREV_TRACK,
    KEY_NEXT_TRACK,
    KEY_MUTE,
    KEY_PLAY_PAUSE,
    KEY_STOP,
    KEY_VOLUME_DOWN,
    KEY_VOLUME_UP,
    //Browser / System
    KEY_CALCULATOR,
    KEY_BROWSER_HOME,
    KEY_POWER,
    KEY_SLEEP,
    KEY_WAKE,

    KEY_COUNT
};

//Bitfield que va en InputEvent.value para eventos INPUT_KEY_PRESS/RELEASE.
//Snapshot del estado de los modificadores DESPUES de aplicar el evento actual.
enum KeyModifier : u32 {
    MOD_NONE      = 0,
    MOD_SHIFT     = 1u << 0,   //cualquier Shift
    MOD_CTRL      = 1u << 1,   //cualquier Ctrl
    MOD_ALT       = 1u << 2,   //Alt izquierdo
    MOD_ALTGR     = 1u << 3,   //Alt derecho (AltGr)
    MOD_META      = 1u << 4,   //Win / Cmd (cualquiera de los dos GUI)
    MOD_CAPS      = 1u << 5,   //Caps Lock activo (toggle)
    MOD_NUM       = 1u << 6,   //Num Lock activo (toggle)
    MOD_SCROLL    = 1u << 7,   //Scroll Lock activo (toggle)
};

#endif
