#include "kpath.h"
#include "kstring.h"

bool splitPath(const char* path, char separator, PathParts& out) {
    if (!path) return false;
    const char* p = path;
    while (*p && *p != separator) p++;
    if (*p != separator) return false;
    out.first    = path;
    out.firstLen = (u32)(p - path);
    out.second   = p + 1;
    return true;
}

KPath::KPath(const char* path) : n_(0), trailing_(false) {
    if (!path || !*path) return;
    while (*path && n_ < MAX_PARTS) {
        u32 i = 0;
        while (*path && *path != '/' && i < MAX_TOKEN)
            parts_[n_][i++] = *path++;
        parts_[n_++][i] = 0;
        if (*path == '/') {
            path++;
            if (!*path) { trailing_ = true; break; }
        }
    }
}

bool KPath::partIs(u32 i, const char* s) const {
    if (!hasPart(i)) return false;
    return KString::equals(parts_[i], s);
}
