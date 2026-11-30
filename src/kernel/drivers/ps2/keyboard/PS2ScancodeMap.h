#ifndef PS2SCANCODEMAP_H
#define PS2SCANCODEMAP_H
#include "../../../contracts/devices/KeyCode.h"

//PS/2 Scan Code Set 1 — base (sin prefijo 0xE0). Indexado por rawCode con
//bit 7 enmascarado (0x00..0x7F). Entradas no cubiertas = KEY_NONE.
extern const KeyCode ps2ScancodeToKey[128];

//PS/2 Scan Code Set 1 — extendido (con prefijo 0xE0). El decoder pone la
//flag `extended` al ver 0xE0 y en el siguiente byte usa esta tabla en vez
//de la base. Cubre flechas dedicadas, HOME/END, INSERT/DELETE, KP_ENTER,
//KP_DIVIDE, RIGHT_CTRL, RIGHT_ALT (AltGr), GUI (Win) y MENU. Sin esto los
//scancodes se colapsarian con las teclas del numpad.
extern const KeyCode ps2ScancodeToKeyExtended[128];

#endif
