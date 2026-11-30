#ifndef PS2KEYBOARDDECODER_H
#define PS2KEYBOARDDECODER_H
#include "../../../defines/types.h"
#include "../../../contracts/devices/InputEvent.h"

//Decodifica bytes crudos del port 0x60 (PS/2 Set 1) a InputEvent con KeyCode
//fisico + KeyModifier bitfield. Sin tabla ASCII — la traduccion a Unicode la
//hace el consumidor (WindowServer) usando archivos .klm.
class PS2KeyboardDecoder {
public:
    PS2KeyboardDecoder();
    bool decode(u8 raw, InputEvent& out);
private:
    u32  modifiers;   //estado actual de MOD_SHIFT/CTRL/ALT/ALTGR/META + toggles
    bool extended;    //true tras recibir 0xE0; el siguiente byte usa tabla extendida
};
#endif
