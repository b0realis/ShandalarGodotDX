"""check.py CARDS_DIR: compares data/cards.txt with the main game's card data, and looks for effects without code."""
import json, re, sys
pool = {}
for s in "2ed 4ed arn atq leg drk past phpr".split():
    for c in json.load(open(f"{sys.argv[1]}/{s}.json")): pool.setdefault(c["name"], c)
mine, bad = {}, 0
for l in open("data/cards.txt", encoding="utf-8"):
    if "|" not in l or l[0] == "#": continue
    f = l.rstrip("\n").split("|")
    if len(f) != 7: print("FIELDS", len(f), l[:70]); bad += 1; continue
    if f[0] in mine: print("TWICE", f[0]); bad += 1
    mine[f[0]] = f
norm = lambda c: "".join(sorted(re.sub(r"\d", "", c))) + (re.sub(r"\D", "", c) or "0")
KW = {"Flying": "fly", "First strike": "first", "Trample": "trample", "Haste": "haste", "Vigilance": "vigil", "Defender": "def", "Banding": "band"}
for n, c in pool.items():
    if n not in mine: print("MISSING", n); bad += 1; continue
    f = mine[n]; t = c["type_line"]
    def say(w, a, b):
        global bad; bad += 1; print(f"{w:6} {n}: here {a!r}, there {b!r}")
    cost = (c.get("mana_cost") or "").replace("{", "").replace("}", "")
    if norm(f[1]) != norm(cost): say("COST", f[1], cost)
    want = {k for k, w in dict(A="Artifact", C="Creature", E="Enchantment", I="Instant", S="Sorcery", L="Land", G="Legendary", W="World").items() if w in t.split("—")[0]}
    have = set(re.match(r"[A-Z]*", f[2]).group())
    if want != have: say("TYPE", f[2], t)
    if "Creature" in t:
        pt = f'{c["power"]}/{c["toughness"]}'.replace("1+", "0+")
        if f[3] != pt and "*" not in pt: say("SIZE", f[3], pt)
        k = set(f[4].split())
        for w in c.get("keywords") or []:
            if w in KW and KW[w] not in k and KW[w] not in f[5]: say("KEYW", f[4], w)
        first = (c.get("oracle_text") or "").split("\n")[0]
        for w, s in KW.items():
            if s in k and w not in (c.get("keywords") or []): say("EXTRA", s, first[:60])
for n in mine:
    if n not in pool and "token" not in mine[n][4]: print("UNKNOWN", n); bad += 1
code = open("src/game.c").read() + open("src/ops.inc").read()
h = open("src/game.h").read()
def names(m): 
    i = h.index("#define " + m); return re.findall(r"X\((\w+)\)", re.match(r"(?:.*\\\n)*.*\n", h[i:]).group())
def used(rx): return {m for f in mine.values() for m in re.findall(rx, f[5])}
tags = used(r"(?:^|;)s (\w+)")
for t in sorted(tags):
    if not re.search(rf"\b(?:S_)?{t}\b", code): print("TAG WITHOUT CODE", t); bad += 1
ops = {w for f in mine.values() for p in f[5].split(";") for w in p.split()}
for o in names("OPS"):
    if o in ops and not re.search(rf"\bO_{o}\b", code): print("EFFECT WITHOUT CODE", o); bad += 1
print(f"{len(pool)} cards, {len(mine)} lines, {bad} differences")
