#pragma once
#include "StringBuilder.h"

//Escritor JSON minimalista. Construido sobre StringBuilder.
//Header-only: sin .cc ni entrada en makefile.
class JsonWriter {
public:
    JsonWriter(char* buf, u32 max) : _sb(buf, max) {}

    void beginObject() { writeSep(); _sb.append('{'); }
    void endObject()   { _sb.append('}'); }
    void beginArray()  { writeSep(); _sb.append('['); }
    void endArray()    { _sb.append(']'); }

    //Escribe "key": — el valor lo aporta la llamada siguiente.
    void key(const char* k) {
        writeSep();
        _sb.append('"'); _sb.append(k); _sb.append('"');
        _sb.append(':');
    }

    //Escribe "key":"value" como una sola operacion.
    void string(const char* k, const char* v) {
        key(k);
        _sb.append('"'); _sb.append(v); _sb.append('"');
    }

    u32 length() const { return _sb.length(); }

private:
    //Coma antes de cada nuevo elemento, excepto tras '{', '[' o ':'.
    void writeSep() {
        char last = _sb.lastChar();
        if (last == 0 || last == '{' || last == '[' || last == ':') return;
        _sb.append(',');
    }

    StringBuilder _sb;
};
