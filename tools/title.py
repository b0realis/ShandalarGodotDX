#!/usr/bin/env python3
"""title.py: draws the title picture (the dragon, the name, the DX) and the icon.
Writes src/title.h and package/icon.png; with a file name it saves the picture there too. Needs Pillow, numpy and scipy,
so both are kept in the repository and building the game does not need this script.

Everything is drawn four times too large, made round by its distance from the edge, lit from the moon,
and brought down to 320 x 240 and a small palette. The fire keeps palette places of its own: the game turns them, so it burns."""
from draw import *

# ---------------------------------------------------------------- the night
g = np.clip((np.arange(H) - 20) / 205, 0, 1)[:, None] ** 1.35 * np.ones((1, W)); n = len(RAMPS["sky"])
img[:] = BASE["sky"] + np.clip(np.floor(g * n + DITHER * 1.0), 0, n - 1).astype(int)
MOON = (96, 92, 50)
r = np.hypot(XX - MOON[0], YY - MOON[1])
glow = small(np.clip(1 - (r - MOON[2]) / 26, 0, 1)); lift = np.floor(glow * 2.2 + DITHER * 1.1).clip(0, 2).astype(int); img[:] = np.minimum(img + lift, BASE["sky"] + n - 1)
cr = np.zeros(XX.shape)
for x, y, q in ((70, 70, 9), (120, 62, 7), (128, 100, 12), (84, 126, 8), (60, 104, 6), (104, 48, 5)): cr = np.maximum(cr, np.clip(1.4 - np.hypot(XX - x, YY - y) / q, 0, 1) * .3)
put(r <= MOON[2], .92 - np.clip((XX - MOON[0] + MOON[1] - YY) / -140, 0, .4) - cr, "moon", None)
for x0, hgt, k in ((0, 34, 0), (0, 20, 1)):    # far mountains
    xs = np.arange(W); y = 226 - hgt - 9 * np.sin(xs / 17 + k * 2) - 6 * np.abs(((xs + k * 13) % 34) - 17) / 17 * 2 - 5 * np.sin(xs / 7.3 + k)
    for x in xs: img[int(y[x]):, x] = BASE["rock"] + (2 if k == 0 else 1)

# ---------------------------------------------------------------- the dragon
def wing(sh, el, wr, tips, tail, deep):
    for i, t in enumerate(tips):             # the skin between two fingers
        u = tips[i + 1] if i + 1 < len(tips) else tail
        mid = ((t[0] + u[0]) / 2 * .72 + wr[0] * .28, (t[1] + u[1]) / 2 * .72 + wr[1] * .28)
        edge = curve([t, mid, u], 12); root = [wr] if i + 1 < len(tips) else [el, wr]
        m = poly(*root, *edge) if i + 1 < len(tips) else poly(wr, *edge, sh, el)
        ax, ay = t[0] - wr[0], t[1] - wr[1]; L = np.hypot(ax, ay); across = np.abs((XX - wr[0]) * ay - (YY - wr[1]) * ax) / L
        along = np.hypot(XX - wr[0], YY - wr[1]) / L
        put(m, np.clip(deep + .30 - across / 46 + .22 * along + .05 * np.sin(across * 1.3), 0.02, .98), "wing")
    for t in tips:
        c = ((wr[0] + t[0]) / 2 + (t[1] - wr[1]) * .06, (wr[1] + t[1]) / 2 - (t[0] - wr[0]) * .06)
        m, a, x = tube([(*wr, 2.6), (*c, 1.7), (*t, .7)]); put(m, .55 + deep * .5 - x * .3, "scale")
    m, a, x = tube([(*sh, 7), (*el, 4.5), (*wr, 3.2)]); put(m, .5 + deep * .5 - x * .35, "scale")
    m, a, x = tube([(*wr, 2.4), (wr[0] + 1, wr[1] - 6, 1.6), (wr[0] + 5, wr[1] - 11, .5)]); put(m, .8 - x * .2, "bone")
wing((74, 172), (108, 138), (136, 62), [(196, 96), (184, 140), (160, 176)], (100, 196), -.02)
wing((44, 176), (16, 132), (30, 56), [(-34, 84), (-26, 136), (-4, 176)], (24, 206), .10)

def scales(a, x, step=5.5, k=6):            # round scales in rows, each row half a scale over, a dark line around each
    q = np.arcsin(np.clip(x, -1, 1)) / np.pi * k
    row = np.floor(a / step); v = (q + (row % 2) * .5) % 1 - .5; u = (a / step) % 1; e = np.sqrt(np.maximum(0, 1 - (2 * v) ** 2)) * .92
    return np.where(np.abs(u - e) < .17, -.24, np.where(u < e, .08, -.04))
def body(p, belly=.30, step=7, k=6):
    m, a, x = tube(p); nz = np.sqrt(1 - np.minimum(x ** 2, .999)); s = shade(m, 14)
    put(m, np.clip(.12 + s * .72 + scales(a, x, step, k) * (.4 + nz), 0, .99), "scale")
    b = m & (x > belly) & (a > 84); u = (a / (step * 1.15)) % 1
    put(b, np.clip(.30 + .62 * np.sqrt(np.maximum(0, 1 - ((x - .55) / .62) ** 2)) - np.where(u < .24, .42, 0), 0, .99), "belly", None)
    return a, x
# the tail comes round in front of the rock
NECK = [(6, 236, 36), (44, 206, 31), (70, 172, 21), (71, 138, 14.5), (66, 112, 12), (76, 90, 11), (98, 84, 11)]
sp = np.array(curve(NECK, 22))              # the crest first: it stands behind the neck
L = np.r_[0, np.cumsum(np.hypot(*np.diff(sp[:, :2], axis=0).T))]
for d in np.arange(24, L[-1] - 6, 10.5):
    i = np.searchsorted(L, d); t = sp[min(i + 2, len(sp) - 1), :2] - sp[i - 2, :2]; t /= np.hypot(*t); nrm = np.array([t[1], -t[0]]); q = sp[i, :2] + nrm * (sp[i, 2] - 2); hh = 5 + sp[i, 2] * .28
    a, b, c = q - t * 5, q + t * 4, q + nrm * hh - t * 5; put(poly(tuple(a), tuple(b), tuple(c)), .55 + ((XX - q[0]) * t[0] + (YY - q[1]) * t[1]) * .06, "bone")
body(NECK)

# the head: horns, jaw, maw, skull
def horn(p): 
    m, a, x = tube(p); put(m, np.clip(.72 - x * .34 - np.where((a / 4.2) % 1 < .3, .2, 0), 0, .99), "bone")
horn([(104, 74, 4), (90, 62, 3.4), (76, 58, 2.4), (62, 60, .5)])
def lit(m, r=7, add=.12, mul=.86): put(m, np.clip(add + shade(m, r) * mul, 0, .99), "scale")
lit(poly("s", (92, 92), (86, 104), (74, 110), (90, 113), (102, 106)), 4)                    # cheek frill
put(poly((108, 90), (156, 90), (150, 106), (140, 116), (112, 108)), np.clip((XX - 104) / 60, 0, .95), "maw")
put(poly("s", (116, 107), (132, 106), (146, 102), (152, 98), (147, 107), (132, 112)), .75 + 0 * XX, "ember")        # tongue
lit(poly("s", (100, 92), (112, 104), (128, 113), (143, 116), (151, 111), (152, 116), (147, 122), (130, 121), (112, 115), (98, 105)), 5)
for x, y, h_ in ((150, 113, 9), (143, 116, 6), (136, 115, 5), (129, 113, 4)): put(poly((x - 2, y), (x + 2, y), (x + 1, y - h_)), .85 + 0 * XX, "bone")
for x, y, h_ in ((157, 91, 11), (150, 93, 6), (143, 94, 7), (136, 95, 5), (129, 96, 5), (122, 97, 4)): put(poly((x - 2.4, y - 1), (x + 2, y - 1), (x - .5, y + h_)), .9 + 0 * XX, "bone")
lit(poly("s", (90, 84), (96, 72), (110, 67), (121, 70), (132, 77), (146, 77), (153, 74), (160, 78), (163, 87), (159, 93), (146, 94), (130, 97), (116, 101), (102, 100), (92, 96)), 9)
lit(poly("s", (106, 75), (114, 67), (124, 71), (131, 78), (124, 78), (114, 77)), 3.4, .25)   # the brow
horn([(107, 71, 4.6), (94, 56, 4), (80, 48, 2.8), (62, 46, .5)])
put(poly((114, 79), (127, 80.5), (121, 85), (116, 84)), np.clip((XX - 110) / 16, .3, .95), "gold")      # the eye
for x, y in ((121, 80), (121, 81), (121, 82), (121, 83)): img[y, x] = BASE["ink"]
put(poly("s", (152, 80), (157, 79), (158, 82), (154, 83)), 0 * XX, "maw", None)
for (a, b), c in (((133, 86), 1), ((139, 85), 1), ((145, 84), 1), ((130, 90), 1), ((108, 90), 1), ((112, 94), 1), ((104, 86), 1), ((100, 91), 1)): img[b, a:a + 3] = BASE["scale"] + c + 1

# ---------------------------------------------------------------- the rock and the claws
xs = np.arange(W); top = 214 - 9 * np.exp(-((xs - 92) / 40.) ** 2) + 3 * np.sin(xs / 5.1) + 2 * np.sin(xs / 2.3) + np.clip((xs - 130) / 14, 0, 9)
rock = YY > np.interp(XX[0], xs, top)[None, :]; put(rock, np.clip(.75 - (YY - np.interp(XX[0], xs, top)[None, :]) / 16 + .12 * np.sin(XX / 3 + YY / 2), 0, .99), "rock")
m, a, x = tube([(58, 190, 12), (84, 186, 9), (96, 198, 6.5), (104, 207, 6)]); was = img.copy(); put(m, np.clip(.16 + shade(m, 8) * .75 + scales(a, x, 6, 5) * .8, 0, .99), "scale")
melt = small(np.hypot(XX - 53, YY - 190)) + DITHER * 5 < 19; img[melt] = was[melt]          # the shoulder grows out of the body
for dx, dy, k in ((-11, 1, 0), (-2, 3, 0), (8, 1, 0)):
    m, a, x = tube([(104, 207, 5), (106 + dx * 1.1, 209 + dy, 3.6), (109 + dx * 1.7, 213 + dy, 2.8)]); put(m, .68 - x * .3, "scale")
    m, a, x = tube([(109 + dx * 1.7, 213 + dy, 2.4), (112 + dx * 1.8, 217 + dy, 1.7), (112 + dx * 1.8, 223 + dy, .4)]); put(m, .85 - x * .2, "bone")

# ---------------------------------------------------------------- the fire: eight places of its own
fire = np.zeros(XX.shape)
sx, sy = 156, 103; u = (XX - sx) / 164; cy = sy - 6 * u + 3.0 * np.sin(XX / 11) * u; hw = 3 + 34 * np.clip(u, 0, 1) ** .72
noise = sum(np.sin(XX * a + YY * b + c) * w for a, b, c, w in ((.21, .17, 0, .16), (-.13, .33, 2, .15), (.37, -.29, 4, .11), (.09, .52, 1, .10), (.55, .41, 3, .07)))
v = 1 - np.abs(YY - cy) / hw + noise * (.35 + u) ; v = np.where((u > -.03), v, 0)
f = small(np.clip(v, 0, 1.3)); f = np.clip(f * 1.05 * NFIRE - .6 + DITHER * .8, -1, NFIRE - 1); on = f >= 0; img[on] = (FIRE0 + np.floor(f)).astype(int)[on]
# the upper fang and the lip stay in front of the fire
def front(m, t, r): put(m, t, r)
front(poly((154.6, 90), (159, 90), (156.5, 102)), .9 + 0 * XX, "bone"); front(poly((148, 113), (152, 113), (151, 104)), .85 + 0 * XX, "bone")

# ---------------------------------------------------------------- the name, written with a broad pen
AB = {
    "S": (8.6, [["c", (7.4, .9), (4.6, .1), (1.9, 1.7), (2.6, 4.1), (6.2, 5.8), (6.9, 8.2), (4.4, 10), (.9, 8.9)]]),
    "G": (9.4, [["c", (8, 1.4), (5.2, .1), (2.0, 2), (1.2, 5.6), (2.8, 9.2), (5.8, 9.9), (8, 8.6)], [(8, 8.8), (8, 5.4)], [(5.4, 5.6), (8.4, 5.2)]]),
    "h": (7.6, [[(1.4, -.4), (1.4, 9.7)], ["c", (1.6, 5), (4, 3.3), (5.9, 4.6), (6, 7), (5.8, 9.7)]]),
    "a": (7.4, [["c", (5.7, 4), (3, 3.5), (1.1, 6), (1.6, 9), (3.6, 9.6), (5.7, 7.6)], [(5.8, 3.6), (5.8, 9.1), (6.6, 9.7)]]),
    "n": (7.6, [[(1.4, 3.6), (1.4, 9.7)], ["c", (1.6, 5), (4, 3.3), (5.9, 4.6), (6, 7), (5.8, 9.7)]]),
    "d": (7.6, [["c", (5.8, 4.4), (3, 3.5), (1.1, 6), (1.6, 9), (3.6, 9.8), (5.9, 8.2)], [(5.9, -.4), (5.9, 9.4)]]),
    "l": (4.0, [[(1.6, -.4), (1.6, 8.8), (2.6, 9.7)]]),
    "r": (5.9, [[(1.4, 3.6), (1.4, 9.7)], ["c", (1.6, 5.2), (3.4, 3.6), (5.2, 4.1)]]),
    "o": (7.4, [["c", (3.6, 3.6), (1.2, 5.2), (1.4, 8.4), (3.6, 9.8), (5.9, 8.2), (5.9, 5), (3.6, 3.6)]]),
    "t": (5.4, [[(2.2, .9), (2.2, 8.6), (3.8, 9.7)], [(.6, 3.9), (4.4, 3.7)]]),
}
WORD = "ShandalarGodot"; s = 2.96; x = (W - sum(AB[c][0] for c in WORD) * s) / 2 + 1; m = np.zeros(XX.shape, bool); y0 = 9
for c in WORD: m |= pen(AB[c][1], x, y0, s); x += AB[c][0] * s
on = small(m.astype(float)) >= .5
for r_ in (3, 2): img[binary_dilation(on, iterations=r_)] = BASE["ink"] if r_ == 3 else BASE["ember"]
img[binary_dilation(on, iterations=1)] = BASE["ink"]
put(m, np.clip(1.02 - (YY - y0) / (10 * s) * .72 + (shade(m, 2.2) - .6) * .75, 0.12, .99), "gold", "ink", .7)

# ---------------------------------------------------------------- DX: heavy, leaning, steel with a horizon
def lean(p, x, y, s, k=.26): return poly(*[(x + (px + (10 - py) * k) * s, y + py * s) for px, py in p])
dx, dy, s = 214, 47, 4.1
D_ = lean([(0, 0), (7, 0), (9.6, 2.4), (9.6, 7.6), (7, 10), (0, 10)], dx, dy, s) & ~lean([(3, 2.7), (5.8, 2.7), (6.7, 3.6), (6.7, 6.4), (5.8, 7.3), (3, 7.3)], dx, dy, s)
X_ = lean([(0, 0), (3.7, 0), (5.4, 2.9), (7.1, 0), (10.8, 0), (7.3, 5), (10.8, 10), (7.1, 10), (5.4, 7.1), (3.7, 10), (0, 10), (3.5, 5)], dx + 10.4 * s, dy, s)
m = D_ | X_; on = small(m.astype(float)) >= .5; big = binary_dilation(on, iterations=4); 
drop = np.zeros_like(on); drop[2:, 2:] = big[:-2, :-2]; img[drop | big | binary_closing(big, iterations=6)] = BASE["ink"]
rim = binary_dilation(on, iterations=3); img[rim] = BASE["steel"] + 5; img[binary_dilation(on, iterations=1)] = BASE["ink"]
q = (YY - dy) / (10 * s); tone = np.where(q < .52, .22 + q * 1.35, .30 + (q - .52) * .5); tone = np.where((q > .47) & (q < .53), .99, tone)
top_ = put(m & (q < .53), tone, "steel", None, .8); put(m & (q >= .53), .12 + (q - .53) * 1.9, "ember", None, .8)
edge = on & ~np.roll(on, 1, 0); img[edge] = BASE["steel"] + 5
def spark(x, y, n):
    for i in range(-n, n + 1): dot(x + i, y, "steel", 5 if abs(i) < n - 1 else 4); dot(x, y + i, "steel", 5 if abs(i) < n - 1 else 4)
    for i in (-1, 1): dot(x + i, y + i, "steel", 4); dot(x + i, y - i, "steel", 4)
spark(260, 48, 6); spark(22, 12, 4)

rgbp = np.array([rgb(c) for c in PAL], np.uint8); pic = Image.fromarray(rgbp[img])
if len(sys.argv) > 1: pic.save(sys.argv[1])
pic.crop((56, 40, 184, 168)).save("package/icon.png")
with open("src/title.h", "w") as o:
    run, i, f = [], 0, img.ravel()
    while i < f.size:
        j = i
        while j < f.size and f[j] == f[i] and j - i < 255: j += 1
        run += [j - i, int(f[i])]; i = j
    o.write(f"/* Made by tools/title.py: do not edit. The title picture as (length, color) pairs. */\n#define TFIRE {FIRE0}\n#define NFIRE {NFIRE}\n#define TSKY {len(RAMPS['sky'])}\n#define TSTEEL {BASE['steel']}\n#define TEMBER {BASE['ember']}\n")
    o.write("static const uint32_t TPAL[]={" + ",".join(map(hex, PAL)) + "};\nstatic const uint8_t TPIC[]={" + ",".join(map(str, run)) + "};\n")
    print(len(PAL), "colors,", len(run), "bytes")
