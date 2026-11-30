#ifndef KPATH_H
#define KPATH_H
#include "../../defines/types.h"

//Vista sin allocar de un path "first<sep>rest". first apunta al inicio y dura
//firstLen bytes (no null-terminated). second apunta justo despues del separador
//y sigue null-terminated hasta el final del path original.
struct PathParts {
    const char* first;
    u32         firstLen;
    const char* second;
};

//Trocea "first<separator>rest" en PathParts. Retorna false si path es null o no
//contiene separator. No modifica path ni allocan memoria.
bool splitPath(const char* path, char separator, PathParts& out);

#include "kstring.h"

//Tokeniza un path en hasta MAX_PARTS segmentos separados por '/'.
//Sin allocacion dinamica; copia tokens en buffers internos.
//  "cat/dev/info" → ["cat","dev","info"], trailing=false
//  "cat/"         → ["cat"],              trailing=true
//  ""             → [],                   empty()=true
class KPath {
public:
    static const u32 MAX_PARTS = 8;
    static const u32 MAX_TOKEN = 32;

    explicit KPath(const char* path);

    u32         count()                       const { return n_; }
    bool        empty()                       const { return n_ == 0; }
    bool        hasPart(u32 index)            const { return index < n_; }
    const char* part(u32 i)                   const { return hasPart(i) ? parts_[i] : ""; }
    bool        partIs(u32 i, const char* s)  const;
    bool        rootIs(const char* s)         const { return partIs(0, s); }
    bool        trailingSlash()               const { return trailing_; }

private:
    char parts_[MAX_PARTS][MAX_TOKEN + 1];
    u32  n_;
    bool trailing_;
};

#endif
