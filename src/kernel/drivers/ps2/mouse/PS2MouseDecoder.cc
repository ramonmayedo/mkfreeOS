#include "PS2MouseDecoder.h"

PS2MouseDecoder::PS2MouseDecoder()
    : state(0), flags(0), buttons(0), dx(0), dy(0),
      _cx(0), _cy(0), _intelliMouse(false), _hasDz(false), _pendingDz(0) {}

bool PS2MouseDecoder::decode(u8 data, InputEvent& out) {
    switch (state) {
        case 0: flags = data; buttons = data & 0x7; state++; return false;
        case 1: dx = data;    state++; return false;
        case 2: {
            dy = data;
            int x = dx, y = dy;
            if (x && (flags & 0x10)) x -= 0x100;
            if (y && (flags & 0x20)) y -= 0x100;
            if ((flags & 0x40) || (flags & 0x80)) { x = 0; y = 0; }
            _cx = x; _cy = y;
            if (_intelliMouse) { state = 3; return false; }
            state = 0;
            out = { INPUT_MOUSE_MOVE, INPUT_DEV_MOUSE, buttons,
                    ((u32)(x & 0xFFFF) << 16) | (u32)(y & 0xFFFF) };
            return true;
        }
        case 3: {
            // 4° byte IntelliMouse: bits[3:0] = Z-axis (4-bit signed)
            int dz = (int)(data & 0x0F);
            if (dz & 0x08) dz -= 16;
            _hasDz    = (dz != 0);
            _pendingDz = dz;
            state = 0;
            out = { INPUT_MOUSE_MOVE, INPUT_DEV_MOUSE, buttons,
                    ((u32)(_cx & 0xFFFF) << 16) | (u32)(_cy & 0xFFFF) };
            return true;
        }
    }
    return false;
}
