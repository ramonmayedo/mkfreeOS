#!/usr/bin/env python3
"""
gen_folder_ico.py — Genera folder.ico con colores del tema mkfreeOS.
Produce frames 16x16, 24x24, 32x32 y 48x48 en formato ICO (BMP 32bpp).
Output: src/root/system/icons/folder.ico
"""

import struct
import os

# --- Colores del tema (R, G, B, A) -------------------------------------------
# Fuente: widget/core/theme.cpp
TRANSPARENT = (0,   0,   0,   0  )
BORDER      = (74,  96,  112, 255)   # scrollbar.thumbPressed
BODY        = (176, 200, 224, 255)   # listView.rowSelected
TAB         = (145, 175, 205, 255)   # cuerpo de la pestana, tono medio
HIGHLIGHT   = (216, 228, 240, 255)   # listView.rowHover (fila superior interior)
SHADOW      = (120, 145, 168, 255)   # fila inferior interior


def draw_folder(S):
    """Dibuja una carpeta de S×S. Retorna lista de tuplas (R,G,B,A)."""
    px = [TRANSPARENT] * (S * S)

    def fill(x0, y0, x1, y1, color):
        """Rellena [x0,x1) x [y0,y1) clipeando al cuadro S×S."""
        for y in range(max(0, y0), min(S, y1)):
            for x in range(max(0, x0), min(S, x1)):
                px[y * S + x] = color

    m  = 1                           # margen exterior transparente (1 px)
    tw = max(3, S * 5 // 16 + 1)    # ancho del tab  (~30% del ancho)
    th = max(2, S * 2 // 16 + 1)    # alto del tab   (~12% del alto)

    # Cuerpo: rect [bx, by] .. [bx2, by2) (exclusivo en x2,y2)
    bx,  by  = m,    m + th
    bx2, by2 = S - m, S - m

    # Pestana (tab): rect [tx, ty] .. [tx2, ty2)
    tx,  ty  = m,    m
    tx2, ty2 = m + tw, m + th

    # 1. Cuerpo: borde exterior, luego relleno, luego highlight/sombra
    fill(bx,     by,     bx2,     by2,     BORDER)
    fill(bx + 1, by + 1, bx2 - 1, by2 - 1, BODY)
    fill(bx + 1, by + 1, bx2 - 1, by  + 2, HIGHLIGHT)  # fila superior interior
    fill(bx + 1, by2 - 2, bx2 - 1, by2 - 1, SHADOW)    # fila inferior interior

    # 2. Pestana: borde, luego interior
    #    El interior baja hasta ty2+1 (inclusive en ty2=by) para que la pestana
    #    "abra" sobre el borde superior del cuerpo sin dejar separacion visible.
    fill(tx,     ty,     tx2,     ty2,     BORDER)
    fill(tx + 1, ty + 1, tx2 - 1, ty2 + 1, TAB)

    return px


def make_bmp_frame(S, pixels):
    """
    Ensambla el bloque BMP de un frame ICO (BITMAPINFOHEADER + pixeles + AND mask).
    Pixeles en orden bottom-up, formato BGRA (32 bpp).
    """
    bih = struct.pack('<IiiHHIIiiII',
        40,      # biSize
        S,       # biWidth
        S * 2,   # biHeight: S*2 porque incluye XOR mask + AND mask
        1,       # biPlanes
        32,      # biBitCount
        0,       # biCompression (BI_RGB)
        0,       # biSizeImage
        0, 0,    # biXPelsPerMeter, biYPelsPerMeter
        0, 0,    # biClrUsed, biClrImportant
    )

    # Datos BGRA, filas de abajo a arriba
    data = bytearray()
    for row in range(S - 1, -1, -1):
        for col in range(S):
            r, g, b, a = pixels[row * S + col]
            data += bytes([b, g, r, a])

    # AND mask: 1 bit/pixel, filas paddeadas a multiplo de 4 bytes, todo ceros
    row_bytes = ((S + 31) // 32) * 4
    and_mask  = bytes(row_bytes * S)

    return bih + bytes(data) + and_mask


def generate_ico(sizes, output_path):
    """Genera el archivo ICO con los tamaños pedidos."""
    os.makedirs(os.path.dirname(output_path), exist_ok=True)

    frames = [(s, make_bmp_frame(s, draw_folder(s))) for s in sizes]

    # ICONDIR (6 bytes)
    header = struct.pack('<HHH', 0, 1, len(frames))

    # Calcular offsets de cada frame
    dir_size    = 6 + 16 * len(frames)
    data_offset = dir_size
    entries     = bytearray()
    for s, bmp in frames:
        entries += struct.pack('<BBBBHHII',
            s if s < 256 else 0,   # bWidth  (0 = 256)
            s if s < 256 else 0,   # bHeight
            0,                     # bColorCount (0 para 32bpp)
            0,                     # bReserved
            1,                     # wPlanes
            32,                    # wBitCount
            len(bmp),              # dwBytesInRes
            data_offset,           # dwImageOffset
        )
        data_offset += len(bmp)

    with open(output_path, 'wb') as f:
        f.write(header)
        f.write(entries)
        for _, bmp in frames:
            f.write(bmp)

    total = os.path.getsize(output_path)
    print(f"Generado: {output_path}")
    print(f"  Total: {total} bytes, {len(frames)} frames")
    for s, bmp in frames:
        print(f"  {s:3d}x{s:<3d}  {len(bmp):5d} bytes")


if __name__ == '__main__':
    src_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
    out     = os.path.normpath(os.path.join(src_dir, 'root', 'system', 'icons', 'folder.ico'))
    generate_ico([16, 24, 32, 48], out)
