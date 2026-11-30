#include "gicon.h"
#include "puff.h"
#include "templates.h"
#include <memory.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

//--- structs del formato ICO --------------------------------------------------

struct IcoHeader {
    u16 reserved;   // 0
    u16 type;       // 1 = ICO
    u16 count;
} __attribute__((packed));

struct IcoDirEntry {
    u8  width;          // 0 = 256
    u8  height;         // 0 = 256
    u8  colorCount;
    u8  reserved;
    u16 planes;
    u16 bitCount;
    u32 bytesInRes;
    u32 imageOffset;
} __attribute__((packed));

struct BmpInfoHeader {
    u32 size;           // 40
    int width;
    int height;         // = alto_real × 2 (XOR mask + AND mask)
    u16 planes;
    u16 bitCount;
    u32 compression;    // 0 = BI_RGB
    u32 sizeImage;
    int xPelsPerMeter;
    int yPelsPerMeter;
    u32 clrUsed;
    u32 clrImportant;
} __attribute__((packed));

//--- structs de color (mismo layout que Scolor32 en png.h) -------------------
// .r = byte0 (Blue lógico en ARGB8888), .g = byte1 (Green), .b = byte2 (Red), .a = byte3 (Alpha)
struct Pixel32 {
    u8 r, g, b, a;
};

//--- lector PNG desde buffer en memoria --------------------------------------

struct PngBuf {
    const u8* data;
    int       pos;
    int       size;
};

static bool pbRead(PngBuf* pb, void* dst, int n) {
    if (pb->pos + n > pb->size) return false;
    memcpy(dst, pb->data + pb->pos, n);
    pb->pos += n;
    return true;
}

static bool pbSkip(PngBuf* pb, int n) {
    if (pb->pos + n > pb->size) return false;
    pb->pos += n;
    return true;
}

static int pngLittToBig(int v) {
    return (int)(((u32)v >> 24) | (((u32)v >> 8) & 0xFF00) |
                 (((u32)v << 8) & 0xFF0000) | ((u32)v << 24));
}

static int pngPaeth(int a, int b, int c) {
    int p  = a + b - c;
    int pa = p > a ? p - a : a - p;
    int pb = p > b ? p - b : b - p;
    int pc = p > c ? p - c : c - p;
    if (pa <= pb && pa <= pc) return a;
    if (pb <= pc) return b;
    return c;
}

// Descodifica RGBA (PNG) y escribe en GgraphicsBitmap en formato ARGB8888
static bool pngDecodeRGBA(const u8* raw, int w, int h, GgraphicsBitmap* bm) {
    const char* src = (const char*)raw;
    Pixel32 blank = {0, 0, 0, 0};

    for (int i = 0; i < h; i++) {
        int tipo = (u8)src[0];
        src++;
        const Pixel32* from = (const Pixel32*)src;
        Pixel32* to = (Pixel32*)bm->getLine(i);

        if (tipo == 0) {
            for (int j = 0; j < w; j++) {
                to[j].r = from[j].b;  // PNG R → byte Blue
                to[j].g = from[j].g;
                to[j].b = from[j].r;  // PNG B → byte Red
                to[j].a = from[j].a;
            }
        } else if (tipo == 1) {
            Pixel32 left = blank;
            to[0].r = from[0].b; to[0].g = from[0].g; to[0].b = from[0].r; to[0].a = from[0].a;
            for (int j = 1; j < w; j++) {
                left = to[j-1];
                to[j].r = from[j].b + left.r;
                to[j].g = from[j].g + left.g;
                to[j].b = from[j].r + left.b;
                to[j].a = from[j].a + left.a;
            }
        } else if (tipo == 2) {
            Pixel32* up = (i > 0) ? (Pixel32*)bm->getLine(i-1) : 0;
            for (int j = 0; j < w; j++) {
                Pixel32 u2 = up ? up[j] : blank;
                to[j].r = from[j].b + u2.r;
                to[j].g = from[j].g + u2.g;
                to[j].b = from[j].r + u2.b;
                to[j].a = from[j].a + u2.a;
            }
        } else if (tipo == 3) {
            Pixel32* up = (i > 0) ? (Pixel32*)bm->getLine(i-1) : 0;
            Pixel32 left = blank;
            for (int j = 0; j < w; j++) {
                Pixel32 u2 = (up && i > 0) ? up[j] : blank;
                if (j > 0) left = to[j-1];
                to[j].r = from[j].b + (left.r + u2.r) / 2;
                to[j].g = from[j].g + (left.g + u2.g) / 2;
                to[j].b = from[j].r + (left.b + u2.b) / 2;
                to[j].a = from[j].a + (left.a + u2.a) / 2;
            }
        } else if (tipo == 4) {
            Pixel32* up = (i > 0) ? (Pixel32*)bm->getLine(i-1) : 0;
            Pixel32 left = blank, upleft = blank;
            for (int j = 0; j < w; j++) {
                Pixel32 u2 = (up && i > 0) ? up[j] : blank;
                if (j > 0 && i > 0 && up) upleft = up[j-1];
                if (j > 0) left = to[j-1];
                to[j].r = from[j].b + pngPaeth(left.r, u2.r, upleft.r);
                to[j].g = from[j].g + pngPaeth(left.g, u2.g, upleft.g);
                to[j].b = from[j].r + pngPaeth(left.b, u2.b, upleft.b);
                to[j].a = from[j].a + pngPaeth(left.a, u2.a, upleft.a);
                upleft  = u2;
            }
        } else {
            return false;  // filtro desconocido
        }
        src += w * 4;
    }
    return true;
}

// Parsea PNG completo desde un buffer en memoria (solo RGBA/RGB)
static GgraphicsBitmap* loadPngFromBuffer(const u8* data, int size) {
    static const u8 pngSig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    PngBuf pb = {data, 0, size};

    u8 sig[8];
    if (!pbRead(&pb, sig, 8)) return 0;
    if (memcmp(sig, pngSig, 8) != 0) return 0;

    int w = 0, h = 0, channels = 0;
    GgraphicsBitmap* bm = 0;

    for (int iter = 0; iter < 20; iter++) {
        int  rawSize;
        char name[4];
        if (!pbRead(&pb, &rawSize, 4)) break;
        if (!pbRead(&pb, name,    4)) break;
        int chunkSize = pngLittToBig(rawSize);

        if (memcmp(name, "IHDR", 4) == 0) {
            int rw, rh;
            pbRead(&pb, &rw, 4); pbRead(&pb, &rh, 4);
            w = pngLittToBig(rw); h = pngLittToBig(rh);
            u8 bitDepth, colorType, comp, filter, interlace;
            pbRead(&pb, &bitDepth,  1);
            pbRead(&pb, &colorType, 1);
            pbRead(&pb, &comp,      1);
            pbRead(&pb, &filter,    1);
            pbRead(&pb, &interlace, 1);
            if (interlace != 0) return 0;
            channels = (colorType == 6) ? 4 : (colorType == 2) ? 3 : 0;
            if (channels == 0) return 0;
            pbSkip(&pb, 4);  // CRC

        } else if (memcmp(name, "IDAT", 4) == 0) {
            // descomprimir con puff (salta los 2 bytes del header zlib)
            const u8* compData = data + pb.pos + 2;
            unsigned long destLen = (unsigned long)(h + 1) * w * channels;
            unsigned long srcLen  = (unsigned long)(chunkSize - 6);
            u8* decompBuf = new u8[destLen];
            int err = puff(decompBuf, &destLen, compData, &srcLen);
            pbSkip(&pb, chunkSize);  // avanzar chunk completo
            pbSkip(&pb, 4);           // CRC
            if (err != 0) { delete[] decompBuf; return 0; }

            bm = new GgraphicsBitmap(w, h);
            bool ok = (channels == 4)
                        ? pngDecodeRGBA(decompBuf, w, h, bm)
                        : false;  // 24bpp PNG en ICO es raro; solo RGBA soportado
            delete[] decompBuf;
            if (!ok) { delete bm; return 0; }
            break;

        } else {
            pbSkip(&pb, chunkSize + 4);  // datos + CRC
        }
        if (chunkSize == 0) break;
    }
    return bm;
}

//=== GIcon ===================================================================

GIcon::GIcon() {}

GIcon::~GIcon() {
    for (int i = 0; i < _frames.count(); i++) {
        GIconFrame* f = _frames.getItem(i);
        delete f->bitmap;
        delete f;
    }
}

bool GIcon::load(const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) return false;

    IcoHeader hdr;
    if (fread(&hdr, sizeof(hdr), 1, f) != 1) { fclose(f); return false; }
    if (hdr.reserved != 0 || hdr.type != 1)  { fclose(f); return false; }

    int n = hdr.count;
    IcoDirEntry* entries = new IcoDirEntry[n];
    if (fread(entries, sizeof(IcoDirEntry), n, f) != (size_t)n) {
        delete[] entries; fclose(f); return false;
    }

    static const u8 pngSig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};

    for (int i = 0; i < n; i++) {
        IcoDirEntry& e = entries[i];
        int w = e.width  ? e.width  : 256;
        int h = e.height ? e.height : 256;

        fseek(f, (long)e.imageOffset, SEEK_SET);
        u8 sig[8] = {0};
        fread(sig, 8, 1, f);

        GIconFrame* frame = new GIconFrame();
        frame->width  = w;
        frame->height = h;
        frame->bpp    = 0;
        frame->bitmap = 0;

        bool ok;
        if (memcmp(sig, pngSig, 8) == 0)
            ok = parsePngFrame(f, (long)e.imageOffset, (int)e.bytesInRes, frame);
        else
            ok = parseBmpFrame(f, (long)e.imageOffset, (int)e.bytesInRes, frame);

        if (ok && frame->bitmap) {
            _frames.add(frame);
        } else {
            delete frame;
        }
    }

    delete[] entries;
    fclose(f);
    return _frames.count() > 0;
}

bool GIcon::parseBmpFrame(FILE* f, long offset, int /*dataSize*/, GIconFrame* out) {
    fseek(f, offset, SEEK_SET);
    BmpInfoHeader bih;
    if (fread(&bih, sizeof(bih), 1, f) != 1) return false;
    if (bih.size < 40) return false;

    int w = bih.width;
    int h = bih.height / 2;  // height incluye XOR + AND mask
    if (w <= 0 || h <= 0)  return false;

    GgraphicsBitmap* bm = new GgraphicsBitmap(w, h);

    if (bih.bitCount == 32) {
        int rowBytes = w * 4;
        u8* rowBuf   = new u8[rowBytes];
        for (int row = h - 1; row >= 0; row--) {
            fread(rowBuf, rowBytes, 1, f);
            memcpy(bm->getLine(row), rowBuf, rowBytes);
        }
        delete[] rowBuf;

        // ICO antiguo: alpha=0 en todos → asumir opaco
        Pixel32* px = (Pixel32*)bm->getGraphicsBitmap();
        bool hasAlpha = false;
        for (int i = 0; i < w * h && !hasAlpha; i++)
            if (px[i].a != 0) hasAlpha = true;
        if (!hasAlpha)
            for (int i = 0; i < w * h; i++) px[i].a = 0xFF;

    } else if (bih.bitCount == 24) {
        int rowStride = (w * 3 + 3) & ~3;
        u8* rowBuf    = new u8[rowStride];
        for (int row = h - 1; row >= 0; row--) {
            fread(rowBuf, rowStride, 1, f);
            Pixel32* dst = (Pixel32*)bm->getLine(row);
            for (int j = 0; j < w; j++) {
                dst[j].r = rowBuf[j * 3 + 0];  // B del BMP
                dst[j].g = rowBuf[j * 3 + 1];  // G del BMP
                dst[j].b = rowBuf[j * 3 + 2];  // R del BMP
                dst[j].a = 0xFF;
            }
        }
        delete[] rowBuf;
    } else {
        delete bm;
        return false;  // bpp no soportado (1, 4, 8 bpp)
    }

    out->bitmap = bm;
    out->bpp    = bih.bitCount;
    return true;
}

bool GIcon::parsePngFrame(FILE* f, long offset, int dataSize, GIconFrame* out) {
    fseek(f, offset, SEEK_SET);
    u8* raw = new u8[dataSize];
    if (fread(raw, dataSize, 1, f) != 1) { delete[] raw; return false; }

    GgraphicsBitmap* bm = loadPngFromBuffer(raw, dataSize);
    delete[] raw;
    if (!bm) return false;

    out->bitmap = bm;
    out->bpp    = 32;
    return true;
}

GgraphicsBitmap* GIcon::getBitmap(int width, int height) const {
    if (_frames.count() == 0) return 0;

    GIconFrame* best = 0;
    for (int i = 0; i < _frames.count(); i++) {
        GIconFrame* f = _frames.getItem(i);

        // Coincidencia exacta
        if (f->width == width && f->height == height)
            return f->bitmap;

        if (!best) { best = f; continue; }

        // Preferir el más pequeño >= tamaño pedido
        bool fFits    = (f->width    >= width);
        bool bestFits = (best->width >= width);

        if (fFits && bestFits)
            best = (f->width < best->width) ? f : best;
        else if (fFits)
            best = f;
        else if (!bestFits)
            best = (f->width > best->width) ? f : best;
    }
    return best ? best->bitmap : 0;
}
