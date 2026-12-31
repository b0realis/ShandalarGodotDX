#!/usr/bin/env python3
"""art.py CARDART_FOLDER OUT: art.bin, every card's picture in 16 colors, small (40x26) and large (128x92).
The pictures belong to their artists: the file is for your own device and is never part of a download."""
import os, re, struct, sys, unicodedata
from PIL import Image, ImageEnhance
SW, SH, LW, LH = 40, 26, 128, 92
def slug(n):
    n = unicodedata.normalize("NFKD", n).encode("ascii", "ignore").decode().lower()
    return re.sub(r"[^a-z0-9]+", "_", n.replace("'", "")).strip("_")
def pack(im, w, h, pal=None):
    r = max(w / im.width, h / im.height)
    im = im.resize((round(im.width * r + .5), round(im.height * r + .5)), Image.LANCZOS)
    l, t = (im.width - w) // 2, (im.height - h) // 3
    im = im.crop((l, t, l + w, t + h)); q = im.quantize(16, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG) if pal is None else im.quantize(palette=pal, dither=Image.FLOYDSTEINBERG)
    b = q.tobytes(); return q, bytes(b[i] | b[i + 1] << 4 for i in range(0, w * h, 2))
src, out = sys.argv[1:3]; names = [l.split("|")[0] for l in open("data/cards.txt", encoding="utf-8") if l[0] != "#" and "|" in l]
n = miss = 0; body = b""
for name in names:
    p = f"{src}/{slug(name)}.jpg"
    if not os.path.exists(p): p = f"{src}/{slug(name.replace(chr(39), chr(95)))}.jpg"
    if not os.path.exists(p): p = f"{src}/" + re.sub(r"[^a-z0-9]+", "_", name.lower()).strip("_") + ".jpg"
    if not os.path.exists(p): miss += 1; print("no picture:", name); continue
    im = ImageEnhance.Contrast(ImageEnhance.Color(Image.open(p).convert("RGB")).enhance(1.35)).enhance(1.15)
    q, big = pack(im, LW, LH); pal = (q.getpalette() + [0] * 48)[:48]; _, small = pack(im, SW, SH, q)
    body += name.encode()[:39].ljust(40, b"\0") + bytes(pal) + small + big; n += 1
open(out, "wb").write(b"SRA1" + struct.pack("<I", n) + body); print(n, "pictures,", miss, "missing,", len(body) // 1024, "KB")
