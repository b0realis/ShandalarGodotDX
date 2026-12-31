#!/usr/bin/env python3
"""get_pictures.py: the card pictures for ShandalarGodotDX. Run it once on a computer:

    python3 get_pictures.py

It downloads the 897 pictures from Scryfall (about 90 MB, a few minutes) and makes art.bin (6 MB) next to this script,
which is where the game looks. Stopped halfway? Run it again: it goes on where it was.
Already have the pictures as card_name.jpg files?  python3 get_pictures.py --from FOLDER

It needs Python 3 and Pillow (python3 -m pip install pillow).
The pictures belong to their artists: art.bin is for your own device, please don't share it."""
import argparse, json, os, re, struct, sys, time, unicodedata
import urllib.error, urllib.parse, urllib.request
from concurrent.futures import ThreadPoolExecutor
try: from PIL import Image, ImageEnhance
except ImportError: sys.exit("This needs Pillow. Install it with:  python3 -m pip install pillow")
HERE = os.path.dirname(os.path.abspath(__file__)); SW, SH, LW, LH = 40, 26, 128, 92
ASK = ["set:" + s for s in "2ed 4ed arn atq leg drk past phpr".split()] + ['!"Nalathni Dragon"']     # the 1997 game; the first answer with a card gives its picture
LEFT_OUT = {"Chaos Orb", "Falling Star", "Shahrazad", "Word of Command"}                              # in those sets, but never in the game

def get(url, tries=4):
    for k in range(tries):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "card-picture-tool/1.0", "Accept": "*/*"}), timeout=60) as r: return r.read()
        except urllib.error.HTTPError as e:
            if e.code != 429 and e.code < 500: raise
            err = e
        except OSError as e:
            if "CERTIFICATE" in str(e): sys.exit("Python can't check the site's certificate. Bring Python and its certificates up to date, then try again.\n" + str(e))
            err = e
        time.sleep(3 * (k + 1))
    raise err
def plain(n): return unicodedata.normalize("NFKD", n).encode("ascii", "ignore").decode().lower()
def slug(n): return re.sub(r"[^a-z0-9]+", "_", plain(n).replace("'", "")).strip("_")
def pool():
    """Every card's name and where its picture is."""
    seen = {}
    for q in ASK:
        url = "https://api.scryfall.com/cards/search?" + urllib.parse.urlencode({"q": q, "unique": "cards"})
        while url:
            page = json.loads(get(url)); time.sleep(.12); url = page.get("next_page") if page.get("has_more") else None
            for c in page["data"]:
                if (c.get("image_uris") or {}).get("art_crop") and c["name"] not in LEFT_OUT: seen.setdefault(c["name"], c["image_uris"]["art_crop"])
    return seen
def download(folder):
    os.makedirs(folder, exist_ok=True); print("Asking Scryfall for the list of cards..."); cards = pool(); files = {n: os.path.join(folder, slug(n) + ".jpg") for n in cards}
    todo = [n for n in cards if not os.path.exists(files[n])]; bad = []; print(f"{len(cards)} cards, {len(todo)} pictures to download")
    def one(n):
        try:
            b = get(cards[n])
            if not (b.startswith(b"\xff\xd8") and b.rstrip(b"\0").endswith(b"\xff\xd9")): raise ValueError("not a whole picture")
            with open(files[n] + ".part", "wb") as f: f.write(b)
            os.replace(files[n] + ".part", files[n])
        except (OSError, ValueError) as e: bad.append(n); print(f"\n{n}: {e}")
    with ThreadPoolExecutor(4) as ex:
        for k, _ in enumerate(ex.map(one, todo), 1):
            if k % 10 == 0 or k == len(todo): print(f"\r{k} of {len(todo)}", end="", flush=True)
    print(); return files, bad
def own(folder):
    """The pictures of a folder, by the names in data/cards.txt."""
    names = [l.split("|")[0] for l in open(os.path.join(HERE, "..", "data", "cards.txt"), encoding="utf-8") if l[0] != "#" and "|" in l and " token" not in " " + l.split("|")[4]]
    out = {}
    for n in names:      # ' and accented letters are written in more than one way
        for s in (slug(n), slug(n.replace("'", "_")), re.sub(r"[^a-z0-9]+", "_", n.lower()).strip("_")):
            if os.path.exists(os.path.join(folder, s + ".jpg")): out[n] = os.path.join(folder, s + ".jpg"); break
    return out, [n for n in names if n not in out]
def pack(im, w, h, pal=None):
    r = max(w / im.width, h / im.height)
    im = im.resize((round(im.width * r + .5), round(im.height * r + .5)), Image.LANCZOS)
    l, t = (im.width - w) // 2, (im.height - h) // 3
    im = im.crop((l, t, l + w, t + h)); q = im.quantize(16, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG) if pal is None else im.quantize(palette=pal, dither=Image.FLOYDSTEINBERG)
    b = q.tobytes(); return q, bytes(b[i] | b[i + 1] << 4 for i in range(0, w * h, 2))
def make(files, out):
    """Every picture in 16 colors, small (40 x 26) and large (128 x 92)."""
    n = 0; body = b""
    for name, p in files.items():
        if not os.path.exists(p): continue
        im = ImageEnhance.Contrast(ImageEnhance.Color(Image.open(p).convert("RGB")).enhance(1.35)).enhance(1.15)
        q, big = pack(im, LW, LH); pal = (q.getpalette() + [0] * 48)[:48]; _, small = pack(im, SW, SH, q)
        body += name.encode()[:39].ljust(40, b"\0") + bytes(pal) + small + big; n += 1
    with open(out + ".part", "wb") as f: f.write(b"SRA1" + struct.pack("<I", n) + body)
    os.replace(out + ".part", out); print(f"{out}: {n} pictures, {len(body) // 1024} KB")
def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("--from", dest="src", metavar="FOLDER", help="use these pictures, download nothing"); a.add_argument("--out", default=os.path.join(HERE, "art.bin"), help="the file to make (art.bin next to this script)")
    a.add_argument("--keep", default=os.path.join(HERE, "pictures"), metavar="FOLDER", help="where the downloads are kept (pictures); you may delete it afterwards"); a = a.parse_args()
    try: files, bad = own(a.src) if a.src else download(a.keep)
    except OSError as e: sys.exit(f"That did not work: {e}")
    if not bad or a.src: make(files, a.out)
    if bad: print("No picture for:", ", ".join(bad)); sys.exit(1 if a.src else f"{len(bad)} did not arrive. Run it again to get them.")
if __name__ == "__main__": main()
