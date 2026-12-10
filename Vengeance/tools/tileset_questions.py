"""Questions asked of the survey tables (run tileset_survey.py first), for the merged tileset question
(10 December 2026).

    python tileset_questions.py [<tables dir>]

Read-only: reads slots.tsv, maps.tsv and map_types.tsv, prints its answers and writes type_use.tsv and
questions.txt into the same folder.
"""
import collections
import contextlib
import csv
import io
import os
import re
import sys

D = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "docs", "tilesets")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")


def slot_identity():
    """How many slots a merged set needs under different rules of what counts as the same tile, and which sets have the functional graphics."""
    rows = list(csv.DictReader(open(D + r"\slots.tsv", encoding="utf-8"), delimiter="\t"))
    a = {(r["graphic (md5)"],) for r in rows}
    b = {(r["graphic (md5)"], r["structure file (md5)"]) for r in rows}
    c = {(r["graphic (md5)"], r["structure file (md5)"], r["kind"]) for r in rows}
    d = {(r["graphic (md5)"], r["structure file (md5)"], r["type name"]) for r in rows}
    print("graphics", len(a), "graphic+structure", len(b), "graphic+structure+kind", len(c), "graphic+structure+exact type", len(d))
    k = collections.Counter(x[2] for x in c)
    print(sorted(k.items(), key=lambda kv: -kv[1]))
    # tiles for graphic+structure+kind
    tiles = 0
    seen = {}
    for r in rows:
        key = (r["graphic (md5)"], r["structure file (md5)"], r["kind"])
        seen[key] = max(seen.get(key, 0), min(int(r["images"]), int(r["tiles the type holds"])))
    print("tiles", sum(seen.values()))
    # own slots per set
    own = collections.Counter(r["tileset"] for r in rows if r["from"] == "own")
    print("own slots per set: min %d max %d" % (min(own.values()), max(own.values())))
    # which sets have the functional graphics
    for name in ("sandbag.sti", "spot_1.sti", "deb_02.sti", "build_06.sti", "control.sti"):
        s = sorted({int(r["tileset"]) for r in rows if r["file"].lower() == name})
        t = sorted({r["type name"] for r in rows if r["file"].lower() == name})
        print(name, len(s), s, t)


def type_use():
    """How each type slot is used across the sets and the maps (written to type_use.tsv)."""
    slots = list(csv.DictReader(open(D + r"\slots.tsv", encoding="utf-8"), delimiter="\t"))
    mt = list(csv.DictReader(open(D + r"\map_types.tsv", encoding="utf-8"), delimiter="\t"))
    own = collections.defaultdict(set)      # type -> sets with own file
    file0 = {}
    for r in slots:
        if r["from"] == "own":
            own[r["type name"]].add(int(r["tileset"]))
        if r["tileset"] == "0":
            file0[r["type name"]] = r["file"]
    maps_using = collections.defaultdict(set)   # type -> maps using it
    maps_using_fb = collections.defaultdict(set)   # type -> maps using it through fallback (tileset 0's graphic)
    for r in mt:
        maps_using[r["type name"]].add(r["map"])
        if r["from"] == "tileset 0" or r["tileset"] == "0":
            maps_using_fb[r["type name"]].add(r["map"])
    types = []
    for r in slots:
        if r["type name"] not in types:
            types.append(r["type name"])
    print("type\tkind\ttileset 0 file\tsets with own file\tmaps using tileset 0's graphic\tmaps using the type")
    kinds = {r["type name"]: r["kind"] for r in slots}
    for t in types:
        print("%s\t%s\t%s\t%d\t%d\t%d" % (t, kinds[t], file0.get(t, ""), len(own[t]) - (1 if 0 in own[t] else 0), len(maps_using_fb[t]), len(maps_using[t])))


def functional():
    """Whether every set has an object slot (with its shadow slot) that none of its maps uses, for the functional tiles; and the SAM terminal's slot."""
    slots = list(csv.DictReader(open(D + r"\slots.tsv", encoding="utf-8"), delimiter="\t"))
    mt = list(csv.DictReader(open(D + r"\map_types.tsv", encoding="utf-8"), delimiter="\t"))
    maps = list(csv.DictReader(open(D + r"\maps.tsv", encoding="utf-8"), delimiter="\t"))
    by = collections.defaultdict(dict)
    for r in slots:
        by[int(r["tileset"])][r["type name"]] = r
    used = collections.defaultdict(set)   # set -> types used by its maps
    for r in mt:
        used[int(r["tileset"])].add(r["type name"])
    nmaps = collections.Counter(int(m["tileset"]) for m in maps)
    PAIRS = [("FIRSTOSTRUCT","FIRSTSHADOW"),("SECONDOSTRUCT","SECONDSHADOW"),("THIRDOSTRUCT","THIRDSHADOW"),("FOURTHOSTRUCT","FOURTHSHADOW"),
             ("FIFTHOSTRUCT","FIFTHSHADOW"),("SIXTHOSTRUCT","SIXTHSHADOW"),("SEVENTHOSTRUCT","SEVENTHSHADOW"),("EIGHTOSTRUCT","EIGHTSHADOW"),
             ("NINTHOSTRUCT","NINTHOSTRUCTSHADOW"),("TENTHOSTRUCT","TENTHOSTRUCTSHADOW"),("FIRSTVEHICLE","FIRSTVEHICLESHADOW"),
             ("SECONDVEHICLE","SECONDVEHICLESHADOW"),("FIRSTLARGEEXPDEBRIS","FIRSTLARGEEXPDEBRISSHADOW"),("SECONDLARGEEXPDEBRIS","SECONDLARGEEXPDEBRISSHADOW")]
    IS = ["FIRSTISTRUCT","SECONDISTRUCT","THRIDISTRUCT","FOURTHISTRUCT","FIFTHISTRUCT","SIXTHISTRUCT","SEVENTHISTRUCT","EIGHTISTRUCT"]
    def has(s, name):
        return [t for t, r in by[s].items() if r["file"].lower() == name]
    nofree = []
    for s in sorted(by):
        lack = [n for n in ("sandbag.sti", "spot_1.sti") if not has(s, n)]
        if not lack:
            continue
        free = [a for a, b in PAIRS if a not in used[s] and b not in used[s] and by[s][a]["file"].lower() not in ("sandbag.sti", "spot_1.sti")]
        if len(free) < len(lack):
            nofree.append(s)
        print("set %2d (%2d maps) lacks %-24s free object pairs: %d %s" % (s, nmaps[s], ",".join(lack), len(free), ",".join(free[:4])))
    print("sets without enough free pairs:", nofree)
    print()
    for s in sorted(by):
        r = by[s]["EIGHTISTRUCT"]
        c = has(s, "control.sti")
        if s in (48, 49) or c:
            print("set %d: EIGHTISTRUCT = %s (%s), used by its maps: %s; control.sti at %s; maps: %s" % (
                s, r["file"], r["from"], "EIGHTISTRUCT" in used[s], c, [m["map"] for m in maps if int(m["tileset"]) == s]))
    free48 = [t for t in IS if t not in used[48]]
    print("set 48 interior slots unused by its maps:", free48, [by[48][t]["file"] for t in free48])
    for n in ("deb_02.sti", "build_06.sti"):
        print(n, "missing in sets", [s for s in sorted(by) if not has(s, n)])


def blocks():
    """Whether the tiles of neighbouring sectors would fit the slots of one map (pairs and 2 x 2 blocks of surface sectors)."""
    slots = {(r["tileset"], r["type name"]): r for r in csv.DictReader(open(D + r"\slots.tsv", encoding="utf-8"), delimiter="\t")}
    mt = list(csv.DictReader(open(D + r"\map_types.tsv", encoding="utf-8"), delimiter="\t"))
    CAP = collections.OrderedDict([("ground texture", 7), ("water", 2), ("object", 14), ("tree", 2), ("wall", 4), ("door", 4), ("floor", 4),
        ("flat roof", 4), ("slanted roof", 2), ("on roof", 2), ("decoration", 4), ("wall decal", 8), ("interior", 9), ("ground debris", 8),
        ("fence", 1), ("road", 2), ("animated object", 1)])
    def group(t, kind):
        if t in ("REGWATERTEXTURE", "DEEPWATERTEXTURE"): return "water"
        if kind in ("object", "vehicle", "blast debris") and t not in ("FIRSTEXPLDEBRIS", "SECONDEXPLDEBRIS", "ANIOSTRUCT"): return "object"
        if t == "ANIOSTRUCT": return "animated object"
        if kind == "object (tree)": return "tree"
        if kind in ("interior furniture", "interior (cave)"): return "interior"
        return kind if kind in CAP else None
    use = collections.defaultdict(lambda: collections.defaultdict(set))
    for r in mt:
        s = slots.get((r["tileset"], r["type name"]))
        if not s: continue
        g = group(r["type name"], s["kind"])
        if g: use[r["map"]][g].add(s["graphic (md5)"])
    surface = {}
    for m in use:
        k = re.match(r"^MAPS/([A-P])(\d+)\.DAT$", m)
        if k: surface[(ord(k.group(1)) - 65, int(k.group(2)))] = m
    print("surface maps:", len(surface))
    # single maps
    worst = collections.Counter()
    for m in use:
        for g, hs in use[m].items(): worst[g] = max(worst[g], len(hs))
    print("most distinct graphics one map uses, per group (cap):", ", ".join("%s %d (%d)" % (g, worst[g], c) for g, c in CAP.items()))
    fit = total = 0
    over = collections.Counter()
    for (y, x), m in sorted(surface.items()):
        blk = [surface.get((y + dy, x + dx)) for dy in (0, 1) for dx in (0, 1)]
        if None in blk: continue
        total += 1
        ok = True
        for g, c in CAP.items():
            n = len(set().union(*[use[b][g] for b in blk]))
            if n > c:
                ok = False; over[g] += 1
        fit += ok
    print("2x2 blocks of surface sectors: %d; whose tiles fit one map's slots: %d" % (total, fit))
    print("groups that overflow, in how many blocks:", dict(over))
    # pairs
    fit = total = 0
    over = collections.Counter()
    for (y, x), m in sorted(surface.items()):
        for dy, dx in ((0, 1), (1, 0)):
            b = surface.get((y + dy, x + dx))
            if not b: continue
            total += 1
            ok = True
            for g, c in CAP.items():
                if len(use[m][g] | use[b][g]) > c:
                    ok = False; over[g] += 1
            fit += ok
    print("pairs of neighbouring surface sectors: %d; fit: %d; overflow by group: %s" % (total, fit, dict(over)))


def main():
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        type_use()
    open(os.path.join(D, "type_use.tsv"), "w", encoding="utf-8", newline="\n").write(buf.getvalue())
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        for fn in (slot_identity, functional, blocks):
            print("== " + fn.__doc__)
            fn()
            print()
    open(os.path.join(D, "questions.txt"), "w", encoding="utf-8", newline="\n").write(buf.getvalue())
    print(buf.getvalue())


if __name__ == "__main__":
    main()
