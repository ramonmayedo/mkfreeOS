#pragma once
#include "../../defines/types.h"
#include "../string/kconversion.h"

class StringBuilder {
public:
    StringBuilder(char* buffer, u32 capacity)
        : _buffer(buffer), _capacity(capacity), _length(0) {
        if (_capacity) _buffer[0] = 0;
    }

    bool append(char c) {
        if (_length + 1 >= _capacity) return false;
        _buffer[_length++] = c;
        _buffer[_length] = 0;
        return true;
    }

    bool append(const char* str) {
        while (*str) { if (!append(*str++)) return false; }
        return true;
    }

    bool append(const char* str, u32 len) {
        for (u32 i = 0; i < len; i++) if (!append(str[i])) return false;
        return true;
    }

    bool appendInt(s32 value) {
        char tmp[16]; KConversion conv;
        conv.IntToStrChar((int) value, tmp);
        return append(tmp);
    }

    bool appendUInt(u32 value) {
        char tmp[16]; KConversion conv;
        conv.IntToStrChar((int) value, tmp);
        return append(tmp);
    }

    bool appendHex(u32 value, int complete = 0) {
        char tmp[16]; KConversion conv;
        conv.IntToHexChar((int) value, tmp, complete);
        return append(tmp);
    }

    void clear() { _length = 0; if (_capacity) _buffer[0] = 0; }

    char* data()      { return _buffer; }
    u32   length()    const { return _length;   }
    u32   capacity()  const { return _capacity; }
    bool  full()      const { return _length + 1 >= _capacity; }
    char  lastChar()  const { return _length > 0 ? _buffer[_length - 1] : 0; }

private:
    char* _buffer;
    u32   _capacity;
    u32   _length;
};
