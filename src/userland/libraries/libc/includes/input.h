#ifndef INPUT_H
#define INPUT_H

//Layout del evento de mouse leido de dev/input/mouse0. Sync con
//kernel/drivers/ps2/mouse/PS2MouseDriver.h::MouseMap — cualquier cambio
//aqui debe reflejarse alli.
struct SmouseMap {
    int dx;
    int dy;
    int dz;
    unsigned char buttons;
} __attribute__((packed));

//SYNC WITH kernel/contracts/devices/InputEvent.h — layout de 16 bytes en
//toda arch. Es lo que KeyboardObject::read expone desde /dev/input/keyboard.
struct InputEvent {
    unsigned int type;      //INPUT_KEY_PRESS / INPUT_KEY_RELEASE / INPUT_MOUSE_*
    unsigned int device;    //INPUT_DEV_KEYBOARD / INPUT_DEV_MOUSE
    unsigned int code;      //KeyCode (teclado), boton (mouse), axis id (gamepad)
    unsigned int value;     //KeyModifier bitfield (teclado), dx/presion/eje (otros)
};

enum {
    INPUT_DEV_KEYBOARD = 1,
    INPUT_DEV_MOUSE    = 2,
};

enum {
    INPUT_KEY_PRESS    = 1,
    INPUT_KEY_RELEASE  = 2,
    INPUT_MOUSE_MOVE   = 3,
    INPUT_MOUSE_BUTTON = 4,
    INPUT_MOUSE_WHEEL  = 5,
};

//SYNC WITH kernel/contracts/devices/KeyCode.h — mismo orden y mismos valores
//que el enum del kernel. Reordenar rompe el wire de /dev/input/keyboard.
enum KeyCode {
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

    //Navegacion (requieren 0xE0 en PS/2 Set 1 — hoy KEY_NONE por MVP)
    KEY_INSERT, KEY_HOME, KEY_PAGE_UP,
    KEY_DELETE, KEY_END, KEY_PAGE_DOWN,
    KEY_UP, KEY_LEFT, KEY_DOWN, KEY_RIGHT,

    //Keypad
    KEY_NUM_LOCK,
    KEY_KP_DIVIDE, KEY_KP_MULTIPLY, KEY_KP_MINUS, KEY_KP_PLUS, KEY_KP_ENTER,
    KEY_KP_0, KEY_KP_1, KEY_KP_2, KEY_KP_3, KEY_KP_4,
    KEY_KP_5, KEY_KP_6, KEY_KP_7, KEY_KP_8, KEY_KP_9,
    KEY_KP_PERIOD,

    //ABI-append zone — nuevas keys al final. SYNC WITH kernel.
    KEY_INTL_BACKSLASH,
    KEY_PREV_TRACK,
    KEY_NEXT_TRACK,
    KEY_MUTE,
    KEY_PLAY_PAUSE,
    KEY_STOP,
    KEY_VOLUME_DOWN,
    KEY_VOLUME_UP,
    KEY_CALCULATOR,
    KEY_BROWSER_HOME,
    KEY_POWER,
    KEY_SLEEP,
    KEY_WAKE,

    KEY_COUNT
};

//Bitfield que va en InputEvent.value para eventos INPUT_KEY_PRESS/RELEASE.
//Snapshot del estado de los modificadores DESPUES de aplicar el evento actual.
//SYNC WITH kernel/contracts/devices/KeyCode.h.
enum KeyModifier {
    MOD_NONE   = 0,
    MOD_SHIFT  = 1 << 0,
    MOD_CTRL   = 1 << 1,
    MOD_ALT    = 1 << 2,
    MOD_ALTGR  = 1 << 3,
    MOD_META   = 1 << 4,
    MOD_CAPS   = 1 << 5,
    MOD_NUM    = 1 << 6,
    MOD_SCROLL = 1 << 7,
};

#endif
