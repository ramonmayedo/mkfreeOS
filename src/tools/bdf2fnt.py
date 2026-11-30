#!/usr/bin/env python3
# BDF -> mkfree .fnt converter.
#
# Formato mkfree .fnt (family 0x24, el que usa el loader existente en
# gui/basics/font.cpp y userland/terminal.cc):
#   - 256 bytes de header (SfontHeader, campos zero-padded al final).
#     off  0: u32   typeFile   = 0x00000045
#     off  4: char  magic[6]   = "MKFONT"
#     off 12: u32   family     = 0x00000024
#     off 16: u8    width
#     off 17: u8    height
#     off 20: u32   countChar  = 256
#     off 24: char  name[128]
#   - Glifos: para cada codigo 0..255, `height` filas de `byteXwidth` bytes.
#     byteXwidth = (width + 7) / 8. MSB de cada byte = pixel mas a la izquierda.
#
# Uso: bdf2fnt.py <input.bdf> <output.fnt> [<name>]

import struct, sys

def parse_bdf(path):
    fb_w = fb_h = fb_xoff = fb_yoff = 0
    glyphs = {}                          # encoding -> (bbx, hex_rows)
    with open(path, 'r', encoding='ascii', errors='replace') as f:
        lines = f.read().splitlines()
    i = 0
    n = len(lines)
    while i < n:
        line = lines[i]
        if line.startswith('FONTBOUNDINGBOX'):
            parts = line.split()
            fb_w, fb_h = int(parts[1]), int(parts[2])
            fb_xoff, fb_yoff = int(parts[3]), int(parts[4])
        elif line.startswith('STARTCHAR'):
            enc  = None
            bbx  = None
            rows = []
            in_bitmap = False
            while i < n and not lines[i].startswith('ENDCHAR'):
                l = lines[i]
                if l.startswith('ENCODING '):
                    enc = int(l.split()[1])
                elif l.startswith('BBX '):
                    parts = l.split()
                    bbx = (int(parts[1]), int(parts[2]),
                           int(parts[3]), int(parts[4]))
                elif l == 'BITMAP':
                    in_bitmap = True
                elif in_bitmap:
                    rows.append(l.strip())
                i += 1
            if enc is not None and 0 <= enc < 256 and bbx is not None:
                glyphs[enc] = (bbx, rows)
        i += 1
    return fb_w, fb_h, fb_xoff, fb_yoff, glyphs

def render_glyph(bbx, hex_rows, fb_w, fb_h, fb_xoff, fb_yoff):
    """Rasteriza la caja BBX del glifo dentro del canvas fixed fb_w x fb_h.
    Devuelve lista de fb_h enteros, cada uno con bit (fb_w-1) = pixel izquierdo."""
    canvas = [0] * fb_h
    if bbx is None:
        return canvas
    w, h, xoff, yoff = bbx
    # BDF: yoff es offset del baseline al bottom del BBX. La caja global tiene
    # baseline en y = fb_h + fb_yoff (contando desde arriba). El bottom del glifo
    # esta en baseline - yoff; el top esta en bottom - h.
    top  = (fb_h + fb_yoff) - (h + yoff)
    left = xoff - fb_xoff
    total_bits = ((w + 7) // 8) * 8    # bits por fila BDF (padded)
    for r, hex_row in enumerate(hex_rows):
        if not hex_row or r >= h:
            continue
        val = int(hex_row, 16)
        y = top + r
        if y < 0 or y >= fb_h:
            continue
        for i in range(w):
            if (val >> (total_bits - 1 - i)) & 1:
                col = left + i
                if 0 <= col < fb_w:
                    canvas[y] |= 1 << (fb_w - 1 - col)
    return canvas

def write_fnt(path, name, width, height, rasterized):
    header = bytearray(256)
    struct.pack_into('<I', header,  0, 0x45)     # typeFile
    header[4:10] = b'MKFONT'
    struct.pack_into('<I', header, 12, 0x24)     # family (0x24 -> bitmap loader)
    header[16] = width
    header[17] = height
    struct.pack_into('<I', header, 20, 256)      # countChar
    nb = name.encode('ascii', errors='replace')[:127]
    header[24:24+len(nb)] = nb

    byte_w = (width + 7) // 8
    body = bytearray()
    empty = [0] * height
    for enc in range(256):
        rows = rasterized.get(enc, empty)
        for r in rows:
            # MSB del glifo va en el byte mas significativo. Para width==8
            # (byte_w==1), un byte por fila con MSB-first. Para widths mayores
            # (16, 24), escribimos big-endian dentro de la fila.
            for b in range(byte_w):
                shift = (byte_w - 1 - b) * 8
                body.append((r >> shift) & 0xFF)

    with open(path, 'wb') as f:
        f.write(header)
        f.write(body)

def main(argv):
    if len(argv) < 3:
        print("uso: bdf2fnt.py <input.bdf> <output.fnt> [<name>]", file=sys.stderr)
        return 1
    bdf_path = argv[1]
    fnt_path = argv[2]
    name     = argv[3] if len(argv) > 3 else "Console"
    fb_w, fb_h, fb_xoff, fb_yoff, glyphs = parse_bdf(bdf_path)
    if fb_w == 0 or fb_h == 0:
        print(f"ERROR: FONTBOUNDINGBOX no encontrado en {bdf_path}", file=sys.stderr)
        return 1
    rasterized = {}
    for enc, (bbx, rows) in glyphs.items():
        rasterized[enc] = render_glyph(bbx, rows, fb_w, fb_h, fb_xoff, fb_yoff)
    write_fnt(fnt_path, name, fb_w, fb_h, rasterized)
    print(f"OK: {fnt_path}  {fb_w}x{fb_h}  {len(glyphs)} glifos Latin-1  name={name!r}")
    return 0

if __name__ == '__main__':
    sys.exit(main(sys.argv))
