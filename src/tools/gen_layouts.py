#!/usr/bin/env python3
# Genera us.klm y es.klm — layouts en formato char32_t indexados por KeyCode
# (mismo enum que library/includes/input.h y kernel/contracts/devices/KeyCode.h).
# Solo teclas printable tienen codepoint; el resto (Enter, arrows, F-keys,
# modificadores) devuelven KEY_NONE = 0xFFFFFFFF (son KeyEvents, no CharacterEvents).

import struct, os

LayoutNormal, LayoutShift, LayoutCtrl, LayoutAltGr = 0, 1, 2, 3
LayoutModifierCount = 4
KEY_NONE_CP = 0xFFFFFFFF   #codepoint sentinel para "sin caracter"

#Espejo del enum KeyCode.h — orden y valores idénticos. Reordenar rompe
#el wire de /dev/input/keyboard.
KEY_NONE = 0
KEY_ESC  = 1
KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6 = 2, 3, 4, 5, 6, 7
KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_F12 = 8, 9, 10, 11, 12, 13
KEY_PRINT_SCREEN, KEY_SCROLL_LOCK, KEY_PAUSE = 14, 15, 16
KEY_BACKTICK = 17
KEY_1, KEY_2, KEY_3, KEY_4, KEY_5 = 18, 19, 20, 21, 22
KEY_6, KEY_7, KEY_8, KEY_9, KEY_0 = 23, 24, 25, 26, 27
KEY_MINUS, KEY_EQUAL, KEY_BACKSPACE = 28, 29, 30
KEY_TAB = 31
KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T = 32, 33, 34, 35, 36
KEY_Y, KEY_U, KEY_I, KEY_O, KEY_P = 37, 38, 39, 40, 41
KEY_LEFT_BRACKET, KEY_RIGHT_BRACKET, KEY_BACKSLASH = 42, 43, 44
KEY_CAPS_LOCK = 45
KEY_A, KEY_S, KEY_D, KEY_F, KEY_G = 46, 47, 48, 49, 50
KEY_H, KEY_J, KEY_K, KEY_L = 51, 52, 53, 54
KEY_SEMICOLON, KEY_APOSTROPHE, KEY_ENTER = 55, 56, 57
KEY_LEFT_SHIFT = 58
KEY_Z, KEY_X, KEY_C, KEY_V, KEY_B, KEY_N, KEY_M = 59, 60, 61, 62, 63, 64, 65
KEY_COMMA, KEY_PERIOD, KEY_SLASH, KEY_RIGHT_SHIFT = 66, 67, 68, 69
KEY_LEFT_CTRL, KEY_LEFT_GUI, KEY_LEFT_ALT = 70, 71, 72
KEY_SPACE = 73
KEY_RIGHT_ALT, KEY_RIGHT_GUI, KEY_MENU, KEY_RIGHT_CTRL = 74, 75, 76, 77
KEY_INSERT, KEY_HOME, KEY_PAGE_UP = 78, 79, 80
KEY_DELETE, KEY_END, KEY_PAGE_DOWN = 81, 82, 83
KEY_UP, KEY_LEFT, KEY_DOWN, KEY_RIGHT = 84, 85, 86, 87
KEY_NUM_LOCK = 88
KEY_KP_DIVIDE, KEY_KP_MULTIPLY, KEY_KP_MINUS = 89, 90, 91
KEY_KP_PLUS, KEY_KP_ENTER = 92, 93
KEY_KP_0, KEY_KP_1, KEY_KP_2, KEY_KP_3, KEY_KP_4 = 94, 95, 96, 97, 98
KEY_KP_5, KEY_KP_6, KEY_KP_7, KEY_KP_8, KEY_KP_9 = 99, 100, 101, 102, 103
KEY_KP_PERIOD = 104
#ABI-append zone — nuevas al final. SYNC WITH KeyCode.h.
KEY_INTL_BACKSLASH = 105   #ISO 102: < > | en ES
KEY_PREV_TRACK = 106
KEY_NEXT_TRACK = 107
KEY_MUTE = 108
KEY_PLAY_PAUSE = 109
KEY_STOP = 110
KEY_VOLUME_DOWN = 111
KEY_VOLUME_UP = 112
KEY_CALCULATOR = 113
KEY_BROWSER_HOME = 114
KEY_POWER = 115
KEY_SLEEP = 116
KEY_WAKE = 117
KEY_COUNT = 118   #match con el header

def make_layout(entries):
    m = [[KEY_NONE_CP]*LayoutModifierCount for _ in range(KEY_COUNT)]
    for kc, mods in entries.items():
        for i, cp in enumerate(mods):
            if cp is not None:
                m[kc][i] = cp
    buf = b''
    for kc in range(KEY_COUNT):
        for k in range(LayoutModifierCount):
            buf += struct.pack('<I', m[kc][k])
    return buf

def c(ch): return ord(ch)

# US English printable-only. Todo lo demas = KEY_NONE por default.
us = {
    KEY_1: [c('1'), c('!'), None, None],
    KEY_2: [c('2'), c('@'), None, None],
    KEY_3: [c('3'), c('#'), None, None],
    KEY_4: [c('4'), c('$'), None, None],
    KEY_5: [c('5'), c('%'), None, None],
    KEY_6: [c('6'), c('^'), None, None],
    KEY_7: [c('7'), c('&'), None, None],
    KEY_8: [c('8'), c('*'), None, None],
    KEY_9: [c('9'), c('('), None, None],
    KEY_0: [c('0'), c(')'), None, None],
    KEY_MINUS:          [c('-'), c('_'), None, None],
    KEY_EQUAL:          [c('='), c('+'), None, None],
    KEY_BACKSPACE:      [0x08, 0x08, 0x08, 0x08],   # BS
    KEY_TAB:            [0x09, 0x09, 0x09, 0x09],   # HT
    KEY_ENTER:          [0x0A, 0x0A, 0x0A, 0x0A],   # LF — coincide con KEY_ENTER de terminal_engine
    KEY_Q: [c('q'), c('Q'), None, None],
    KEY_W: [c('w'), c('W'), None, None],
    KEY_E: [c('e'), c('E'), None, None],
    KEY_R: [c('r'), c('R'), None, None],
    KEY_T: [c('t'), c('T'), None, None],
    KEY_Y: [c('y'), c('Y'), None, None],
    KEY_U: [c('u'), c('U'), None, None],
    KEY_I: [c('i'), c('I'), None, None],
    KEY_O: [c('o'), c('O'), None, None],
    KEY_P: [c('p'), c('P'), None, None],
    KEY_LEFT_BRACKET:   [c('['), c('{'), None, None],
    KEY_RIGHT_BRACKET:  [c(']'), c('}'), None, None],
    KEY_A: [c('a'), c('A'), None, None],
    KEY_S: [c('s'), c('S'), None, None],
    KEY_D: [c('d'), c('D'), None, None],
    KEY_F: [c('f'), c('F'), None, None],
    KEY_G: [c('g'), c('G'), None, None],
    KEY_H: [c('h'), c('H'), None, None],
    KEY_J: [c('j'), c('J'), None, None],
    KEY_K: [c('k'), c('K'), None, None],
    KEY_L: [c('l'), c('L'), None, None],
    KEY_SEMICOLON:      [c(';'), c(':'), None, None],
    KEY_APOSTROPHE:     [c(chr(0x27)), c('"'), None, None],   # ' "
    KEY_BACKTICK:       [c('`'), c('~'), None, None],
    KEY_BACKSLASH:      [c(chr(0x5C)), c('|'), None, None],   # \ |
    KEY_Z: [c('z'), c('Z'), None, None],
    KEY_X: [c('x'), c('X'), None, None],
    KEY_C: [c('c'), c('C'), None, None],
    KEY_V: [c('v'), c('V'), None, None],
    KEY_B: [c('b'), c('B'), None, None],
    KEY_N: [c('n'), c('N'), None, None],
    KEY_M: [c('m'), c('M'), None, None],
    KEY_COMMA:          [c(','), c('<'), None, None],
    KEY_PERIOD:         [c('.'), c('>'), None, None],
    KEY_SLASH:          [c('/'), c('?'), None, None],
    KEY_KP_MULTIPLY:    [c('*'), c('*'), c('*'), c('*')],
    KEY_SPACE:          [c(' '), c(' '), c(' '), c(' ')],
    #Numpad — ignora NumLock; siempre digitos. Universal, no depende del layout.
    KEY_KP_0:           [c('0'), c('0'), c('0'), c('0')],
    KEY_KP_1:           [c('1'), c('1'), c('1'), c('1')],
    KEY_KP_2:           [c('2'), c('2'), c('2'), c('2')],
    KEY_KP_3:           [c('3'), c('3'), c('3'), c('3')],
    KEY_KP_4:           [c('4'), c('4'), c('4'), c('4')],
    KEY_KP_5:           [c('5'), c('5'), c('5'), c('5')],
    KEY_KP_6:           [c('6'), c('6'), c('6'), c('6')],
    KEY_KP_7:           [c('7'), c('7'), c('7'), c('7')],
    KEY_KP_8:           [c('8'), c('8'), c('8'), c('8')],
    KEY_KP_9:           [c('9'), c('9'), c('9'), c('9')],
    KEY_KP_MINUS:       [c('-'), c('-'), c('-'), c('-')],
    KEY_KP_PLUS:        [c('+'), c('+'), c('+'), c('+')],
    KEY_KP_PERIOD:      [c('.'), c('.'), c('.'), c('.')],
    KEY_KP_ENTER:       [0x0A, 0x0A, 0x0A, 0x0A],
    KEY_KP_DIVIDE:      [c('/'), c('/'), c('/'), c('/')],   # extended 0xE0/0x35
    #ISO 102 en US: mismos codepoints que la barra invertida principal.
    KEY_INTL_BACKSLASH: [c(chr(0x5C)), c('|'), None, None],
}

# Spanish ES-ES printable-only. Layout fisico ES.
es = {
    KEY_1: [c('1'), c('!'), None, c('|')],
    KEY_2: [c('2'), c('"'), None, c('@')],
    KEY_3: [c('3'), 0x00B7, None, c('#')],          # ·
    KEY_4: [c('4'), c('$'), None, c('~')],
    KEY_5: [c('5'), c('%'), None, 0x20AC],          # €
    KEY_6: [c('6'), c('&'), None, 0x00AC],          # ¬
    KEY_7: [c('7'), c('/'), None, None],
    KEY_8: [c('8'), c('('), None, None],
    KEY_9: [c('9'), c(')'), None, None],
    KEY_0: [c('0'), c('='), None, None],
    KEY_MINUS:          [c(chr(0x27)), c('?'), None, c(chr(0x5C))],  # ' ? \
    KEY_EQUAL:          [0x00A1, 0x00BF, None, None],   # ¡ ¿
    KEY_BACKSPACE:      [0x08, 0x08, 0x08, 0x08],   # BS
    KEY_TAB:            [0x09, 0x09, 0x09, 0x09],   # HT
    KEY_ENTER:          [0x0A, 0x0A, 0x0A, 0x0A],   # LF — coincide con KEY_ENTER de terminal_engine
    KEY_Q: [c('q'), c('Q'), None, None],
    KEY_W: [c('w'), c('W'), None, None],
    KEY_E: [c('e'), c('E'), None, 0x20AC],          # e / E / — / €
    KEY_R: [c('r'), c('R'), None, None],
    KEY_T: [c('t'), c('T'), None, None],
    KEY_Y: [c('y'), c('Y'), None, None],
    KEY_U: [c('u'), c('U'), None, None],
    KEY_I: [c('i'), c('I'), None, None],
    KEY_O: [c('o'), c('O'), None, None],
    KEY_P: [c('p'), c('P'), None, None],
    KEY_LEFT_BRACKET:   [c('`'), c('^'), None, c('[')],   # ` / ^ / [
    KEY_RIGHT_BRACKET:  [c('+'), c('*'), None, c(']')],
    KEY_A: [c('a'), c('A'), None, None],
    KEY_S: [c('s'), c('S'), None, None],
    KEY_D: [c('d'), c('D'), None, None],
    KEY_F: [c('f'), c('F'), None, None],
    KEY_G: [c('g'), c('G'), None, None],
    KEY_H: [c('h'), c('H'), None, None],
    KEY_J: [c('j'), c('J'), None, None],
    KEY_K: [c('k'), c('K'), None, None],
    KEY_L: [c('l'), c('L'), None, None],
    KEY_SEMICOLON:      [0x00F1, 0x00D1, None, None],   # ñ Ñ
    KEY_APOSTROPHE:     [0x00B4, 0x00A8, None, c('{')], # ´ ¨ {
    KEY_BACKTICK:       [0x00BA, 0x00AA, None, c(chr(0x5C))],  # º ª \
    KEY_BACKSLASH:      [0x00E7, 0x00C7, None, c('}')], # ç Ç }
    KEY_Z: [c('z'), c('Z'), None, None],
    KEY_X: [c('x'), c('X'), None, None],
    KEY_C: [c('c'), c('C'), None, None],
    KEY_V: [c('v'), c('V'), None, None],
    KEY_B: [c('b'), c('B'), None, None],
    KEY_N: [c('n'), c('N'), None, None],
    KEY_M: [c('m'), c('M'), None, None],
    KEY_COMMA:          [c(','), c(';'), None, None],
    KEY_PERIOD:         [c('.'), c(':'), None, None],
    KEY_SLASH:          [c('-'), c('_'), None, None],
    KEY_KP_MULTIPLY:    [c('*'), c('*'), c('*'), c('*')],
    KEY_SPACE:          [c(' '), c(' '), c(' '), c(' ')],
    #Numpad — ignora NumLock; siempre digitos. Universal, no depende del layout.
    KEY_KP_0:           [c('0'), c('0'), c('0'), c('0')],
    KEY_KP_1:           [c('1'), c('1'), c('1'), c('1')],
    KEY_KP_2:           [c('2'), c('2'), c('2'), c('2')],
    KEY_KP_3:           [c('3'), c('3'), c('3'), c('3')],
    KEY_KP_4:           [c('4'), c('4'), c('4'), c('4')],
    KEY_KP_5:           [c('5'), c('5'), c('5'), c('5')],
    KEY_KP_6:           [c('6'), c('6'), c('6'), c('6')],
    KEY_KP_7:           [c('7'), c('7'), c('7'), c('7')],
    KEY_KP_8:           [c('8'), c('8'), c('8'), c('8')],
    KEY_KP_9:           [c('9'), c('9'), c('9'), c('9')],
    KEY_KP_MINUS:       [c('-'), c('-'), c('-'), c('-')],
    KEY_KP_PLUS:        [c('+'), c('+'), c('+'), c('+')],
    KEY_KP_PERIOD:      [c('.'), c('.'), c('.'), c('.')],
    KEY_KP_ENTER:       [0x0A, 0x0A, 0x0A, 0x0A],
    KEY_KP_DIVIDE:      [c('/'), c('/'), c('/'), c('/')],   # extended 0xE0/0x35
    #ISO 102 en ES: < > | (< sin mod, > con Shift, | con AltGr).
    KEY_INTL_BACKSLASH: [c('<'), c('>'), None, c('|')],
}

#Output: root/system/keyboard/layouts/ — árbol runtime del filesystem.
here = os.path.dirname(os.path.abspath(__file__))
outdir = os.path.normpath(os.path.join(here, '..', 'root', 'system', 'keyboard', 'layouts'))
os.makedirs(outdir, exist_ok=True)
for name, layout in [('us.klm', us), ('es.klm', es)]:
    path = os.path.join(outdir, name)
    with open(path, 'wb') as f:
        f.write(make_layout(layout))
    print(f'{path}: {os.path.getsize(path)} bytes')
