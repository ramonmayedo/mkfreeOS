#ifndef PS2MOUSEDECODER_H
#define PS2MOUSEDECODER_H
#include "../../../defines/types.h"
#include "../../../contracts/devices/InputEvent.h"

class PS2MouseDecoder {
public:
    PS2MouseDecoder();
    bool decode(u8 data, InputEvent& out);

    void setIntelliMouse(bool v) { _intelliMouse = v; }
    bool hasPendingWheel() const { return _hasDz; }
    int  pendingDz()       const { return _pendingDz; }
    void clearPendingWheel()     { _hasDz = false; }

private:
    u8   state, flags, buttons;
    int  dx, dy;
    int  _cx, _cy;       //dx/dy con sign-extend guardados del state 2
    bool _intelliMouse;
    bool _hasDz;
    int  _pendingDz;
};
#endif
