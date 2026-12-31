"""draw.py: the brushes that title.py and look.py share. Shapes are drawn four times too large, made round and lit,
and put on a picture of 320 x 240 with a small palette."""
import sys
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import distance_transform_edt, gaussian_filter, binary_closing, binary_dilation
W, H, Z = 320, 240, 4
rng = np.random.default_rng(1997)
YY, XX = np.mgrid[0:H * Z, 0:W * Z] / Z
BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16 - 0.47
DITHER = np.tile(BAYER, (H // 4, W // 4))
def rgb(h): return np.array([h >> 16 & 255, h >> 8 & 255, h & 255], float)
RAMPS = {                                   # dark to light
    "sky": [0x0c0a24, 0x14103a, 0x20184e, 0x32225e, 0x4c2c66, 0x703a64, 0x984c5c],
    "moon": [0xa89878, 0xd0c090, 0xf0e4b4, 0xfffae0],
    "scale": [0x1c0410, 0x3c0814, 0x681018, 0x98201c, 0xc83c24, 0xec6c34, 0xffac5c],
    "belly": [0x2c1410, 0x5c3018, 0x945c28, 0xc89040, 0xecc468, 0xfff0b0],
    "wing": [0x14061c, 0x280a28, 0x441030, 0x681c38, 0x903040],
    "bone": [0x30242c, 0x685448, 0xa89470, 0xdccca0, 0xfffce8],
    "rock": [0x08060e, 0x120e1c, 0x201a2e, 0x342a42],
    "gold": [0x502008, 0x984810, 0xd88020, 0xffbc38, 0xffe880, 0xfffff0],
    "steel": [0x081038, 0x103078, 0x2068c0, 0x58b0f0, 0xb8ecff, 0xffffff],
    "ember": [0x580820, 0xa81828, 0xe84030, 0xff8848, 0xffd8a0],
    "maw": [0x18040c, 0x480c18, 0x8c2430],
    "ink": [0x04030a],
    "roof": [0x3c1014, 0x6c1c1c, 0xa03028, 0xc84c3c, 0xe87858],
    "wall": [0x504438, 0x887860, 0xb8a888, 0xe0d4b4, 0xf8f0d8],
    "thatch": [0x40280c, 0x704c18, 0xa87828, 0xd0a444, 0xecd078],
    "leaf": [0x0c2414, 0x184020, 0x286030, 0x408840, 0x78b050],
    "bark": [0x1c1410, 0x3c2c20, 0x685038, 0x907050],
    "stone": [0x24242c, 0x484850, 0x74747c, 0xa4a4a8, 0xd4d4d0],
    "cw": [0x786840, 0xb8a868, 0xe8dca0, 0xfffcdc], "cu": [0x102858, 0x2048a0, 0x4080d8, 0x90c8f8],
    "cb": [0x140c18, 0x30243c, 0x584868, 0x8c7c9c], "cr": [0x500c10, 0x981c18, 0xd84828, 0xf89058],
    "cg": [0x0c3018, 0x186030, 0x309848, 0x80d070], "peak": [0x302820, 0x584838, 0x887458, 0xb8a480, 0xe8dcc0],
    "sea": [0x083c4c, 0x0c5864, 0x187880, 0x48a8a8], "grass": [0x3c5018, 0x647828, 0x98a040, 0xc8c468],
    "dusk": [0x282860, 0x483c78, 0x745088, 0xa86c8c, 0xdc9484, 0xf8c088],
}
NFIRE = 8
PAL, BASE = [], {}
for k, v in RAMPS.items(): BASE[k] = len(PAL); PAL += v
FIRE0 = len(PAL); PAL += [0x780c10, 0xb02010, 0xe04810, 0xf87818, 0xffa828, 0xffd048, 0xfff088, 0xffffe0]
img = np.zeros((H, W), np.uint8)            # the picture, in palette places

def poly(*pts):
    """A smooth closed shape when the first point is 's', else straight edges."""
    smooth = pts[0] == "s"
    if smooth: pts = curve(list(pts[1:]) + [pts[1]], closed=True)
    m = Image.new("1", (W * Z, H * Z)); ImageDraw.Draw(m).polygon([(x * Z, y * Z) for x, y in pts], fill=1)
    return np.array(m)
def curve(p, n=14, closed=False):
    p = [np.array(q, float) for q in p]; out = []
    for i in range(len(p) - 1):
        a = p[i - 1] if i else (p[-2] if closed else p[0]); b, c = p[i], p[i + 1]
        d = p[i + 2] if i + 2 < len(p) else (p[1] if closed else p[-1])
        for t in np.linspace(0, 1, n, endpoint=False):
            out.append(tuple(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t ** 2 + (3 * b - a - 3 * c + d) * t ** 3)))
    return out + [tuple(p[-1])]
def tube(p, n=22):
    """A tapered tube through (x, y, radius): its mask, how far along (pixels) and how far across (-1 to 1)."""
    q = np.array(curve(p, n)); best = np.full(XX.shape, 9.0); al = np.zeros(XX.shape); ac = np.zeros(XX.shape); s = 0
    for a, b in zip(q[:-1], q[1:]):
        d = b[:2] - a[:2]; L = np.hypot(*d)
        if L < 1e-6: continue
        R = max(a[2], b[2]) + 1
        x0, x1 = int(max(0, (min(a[0], b[0]) - R) * Z)), int(max(0, (max(a[0], b[0]) + R) * Z)); y0, y1 = int(max(0, (min(a[1], b[1]) - R) * Z)), int(max(0, (max(a[1], b[1]) + R) * Z))
        v = np.s_[y0:y1, x0:x1]; X, Y = XX[v], YY[v]
        if X.size:
            t = np.clip(((X - a[0]) * d[0] + (Y - a[1]) * d[1]) / L ** 2, 0, 1); r = a[2] + (b[2] - a[2]) * t
            dx, dy = X - a[0] - d[0] * t, Y - a[1] - d[1] * t; e = np.hypot(dx, dy) / np.maximum(r, .01)
            w = e < best[v]; best[v] = np.where(w, e, best[v]); al[v] = np.where(w, s + t * L, al[v])
            ac[v] = np.where(w, e * np.sign(d[0] * dy - d[1] * dx), ac[v])
        s += L
    return best <= 1, al, np.clip(ac, -1, 1)
LIGHT = np.array([.45, -.7, .55]); LIGHT /= np.linalg.norm(LIGHT)
def shade(mask, round_=6., light=LIGHT):
    """0 to 1: the mask blown up like a cushion, lit."""
    d = np.minimum(distance_transform_edt(mask) / Z, round_) / round_; h = gaussian_filter(np.sqrt(np.maximum(0, 1 - (1 - d) ** 2)) * round_, 1.6) 
    gy, gx = np.gradient(h, 1 / Z); n = np.sqrt(gx ** 2 + gy ** 2 + 1)
    return np.clip((-gx * light[0] - gy * light[1] + light[2]) / n, 0, 1)
def small(a): return a.reshape(H, Z, W, Z).mean((1, 3))
def put(mask, tone, ramp, outline="ink", dither=.55, edge=True):
    """Down to pixels: tone 0..1 along the ramp, with a dark line around."""
    m = small(mask.astype(float)); on = m >= .5; t = small(np.where(mask, tone, 0)) / np.maximum(m, .01); n = len(RAMPS[ramp])
    if outline:
        o = binary_dilation(on) & ~on; img[o] = BASE[outline]
    i = np.clip(np.floor(t * n + DITHER * dither), 0, n - 1).astype(int); img[on] = (BASE[ramp] + i)[on]
    return on
def dot(x, y, ramp, k): 
    if 0 <= x < W and 0 <= y < H: img[y, x] = BASE[ramp] + k

def pen(strokes, x, y, s, nib=2.5, ang=-.62):
    """Strokes on a grid 10 high; the pen is a slanted edge, so the lines swell and thin."""
    m = Image.new("1", (W * Z, H * Z)); d = ImageDraw.Draw(m); ax, ay = np.cos(ang) * nib * s / 2, np.sin(ang) * nib * s / 2; k = .42 * s / 2
    for st in strokes:
        c = curve(st[1:], 10) if st[0] == "c" else st
        P = [(x + px * s, y + py * s) for px, py in c]
        for (x0, y0), (x1, y1) in zip(P[:-1], P[1:]):
            for q in np.linspace(0, 1, 5):
                cx, cy = x0 + (x1 - x0) * q, y0 + (y1 - y0) * q
                d.polygon([((cx - ax) * Z, (cy - ay - k) * Z), ((cx + ax) * Z, (cy + ay - k) * Z), ((cx + ax) * Z, (cy + ay + k) * Z), ((cx - ax) * Z, (cy - ay + k) * Z)], fill=1)
            d.polygon([((x0 - ax) * Z, (y0 - ay) * Z), ((x0 + ax) * Z, (y0 + ay) * Z), ((x1 + ax) * Z, (y1 + ay) * Z), ((x1 - ax) * Z, (y1 - ay) * Z)], fill=1)
    return np.array(m)
