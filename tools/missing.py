"""missing.py CARDS_DIR [set]: the cards of the pool that data/cards.txt does not hold yet, on one line each."""
import json, sys
have = {l.split("|")[0] for l in open("data/cards.txt") if "|" in l and l[0] != "#"}
for s in "2ed 4ed arn atq leg drk past phpr".split():
    if len(sys.argv) > 2 and sys.argv[2] != s: continue
    for c in json.load(open(f"{sys.argv[1]}/{s}.json")):
        if c["name"] in have: continue
        have.add(c["name"])
        o = (c.get("oracle_text") or "").replace("\n", " / ").replace(c["name"], "~").replace("until end of turn", "EOT").replace("creature", "cr").replace("target", "tgt").replace("damage", "dmg").replace("beginning of", "bgn").replace("battlefield", "bf").replace("Enchant", "Ench").replace("control", "ctl").replace("{", "").replace("}", "")
        t = c["type_line"].replace("Creature", "C").replace("Artifact", "A").replace("Enchantment", "E").replace("Instant", "I").replace("Sorcery", "S").replace(" — ", ":")
        print(f'{c["name"]}|{c.get("mana_cost","").replace("{","").replace("}","")}|{t}|{c.get("power") or ""}/{c.get("toughness") or ""}|{o}')
