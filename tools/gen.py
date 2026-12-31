#!/usr/bin/env python3
"""gen.py: src/gen.h (the pixel fonts and the card table) from the X11 "fixed" fonts, which are public domain."""
import gzip, io, sys
from PIL import PcfFontFile
def font(name, w, h):
    f = PcfFontFile.PcfFontFile(io.BytesIO(gzip.open(f"/usr/share/fonts/X11/misc/{name}.pcf.gz").read()))
    out = []
    for c in range(32, 256):
        g = f.glyph[c] if c < 127 or c > 159 else None; rows = [0] * h
        if g:
            (dw, _), (x0, y0, x1, y1), _, im = g
            base = h - (2 if h < 12 else 3)
            for y in range(im.height):
                for x in range(im.width):
                    yy, xx = base + y0 + y, x0 + x
                    if im.getpixel((x, y)) and 0 <= yy < h and 0 <= xx < w: rows[yy] |= 1 << xx
        out.append(rows)
    return "{" + ",".join("{" + ",".join(map(str, r)) + "}" for r in out) + "}"
with open("src/gen.h", "w") as o:
    o.write("/* Made by tools/gen.py: do not edit. Fonts: X11 misc-fixed, public domain. */\n#include <stdint.h>\n")
    o.write(f"static const uint8_t F6[224][10]={font('6x10-ISO8859-1',6,10)};\nstatic const uint8_t F8[224][13]={font('8x13B-ISO8859-1',8,13)};\n")
with open("src/gen_cards.h", "w") as o:
    t = open("data/cards.txt", encoding="utf-8").read()
    o.write("/* Made by tools/gen.py from data/cards.txt */\nstatic char CARDS[]={" + ",".join(str(b) for b in t.encode()) + ",0};\n")
