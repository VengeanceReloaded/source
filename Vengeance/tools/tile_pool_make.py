"""Make the list of the tile pool (the megatileset): every graphic of every tileset, usable on every map.

    python Vengeance\\tools\\tile_pool_make.py [--check]

Reads   Vengeance\\docs\\tilesets\\slots.tsv   every slot of every tileset, written by tileset_survey.py (run that
                                              first when tilesets changed)
        Vengeance\\docs\\tilesets\\pool.tsv    the pool as last made, for the numbers already given out
        Vengeance\\docs\\tilesets\\extra_slots.tsv  graphics of plain 1.13 that no row of V:R's table names, written
                                              by tile_pool_extra.py; the lines marked "taken" go into the pool like a
                                              tileset's own slots
        TileEngine\\TileDat.h                  1.13's list of tile types
Writes  Vengeance\\VRTilePoolList.h           how many types and tiles each block of the pool holds, 1.13's types in
                                              1.13's order
        Vengeance\\VRTilePoolData.inc         one line a pool type
        Vengeance\\docs\\tilesets\\pool.tsv

What the pool is (Vengeance\\VRTilePool.h says how the game uses it): a map keeps its tileset and its 120 slots. The
pool adds, inside each kind's run of slots, one more type for every different graphic any tileset has in a slot of
that kind. A pool type is read from the folder of the tileset it was found in (TILESETS\\<set>\\<file>, its structure
file beside it) and behaves like the slot it was found in, its "base type". A structure whose slot has a shadow slot
brings the shadow the game shows with it in that tileset, as a pool type of its own in the shadows' run.
Fences, road pieces and the two waters are single slots, not runs: each has a block right before its slot. A road
picture (the shapes the editor's road window shows) is in the pool once for each road it is the picture of, with
the number of that road's pieces beside it.

Numbers. Each pool type has a number of its own (the first column of pool.tsv) that never changes and is never given
to another graphic: map files and saved games name a pool tile by it. A graphic keeps its number as long as its
picture, its structure data, its block and (for a structure) its shadow stay the same. A pool type whose graphic has
gone from the data makes this script stop: maps may still use it. Give --retire <number> to keep the number
reserved and drop the type (a map using it then gets a ground tile there and a line in vr_tilepool.log).

--check writes nothing and says whether the files are up to date.
"""
import argparse
import collections
import csv
import io
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8", errors="replace")
HERE = os.path.dirname(os.path.abspath(__file__))
VR = os.path.dirname(HERE)                      # ...\Vengeance
SRC = os.path.dirname(VR)
DOCS = os.path.join(VR, "docs", "tilesets")

# A block of pool types stands in the list right before the named 1.13 type (the last of its run, so that tests for
# the run, written with the run's first and last name or with a LAST... name, cover the block). "bases": the 1.13
# slots whose graphics go into the block. "shadows": the block of the shadows that belong to the block's structures.
BLOCKS = [
    # block (stands before)  first tile of that type  bases
    ("SEVENTHTEXTURE", "SEVENTHTEXTURE1", ["FIRSTTEXTURE", "SECONDTEXTURE", "THIRDTEXTURE", "FOURTHTEXTURE",
                                           "FIFTHTEXTURE", "SIXTHTEXTURE", "SEVENTHTEXTURE"], None),
    ("REGWATERTEXTURE", "REGWATERTEXTURE1", ["REGWATERTEXTURE"], None),
    ("DEEPWATERTEXTURE", "DEEPWATERTEXTURE1", ["DEEPWATERTEXTURE"], None),
    ("EIGHTOSTRUCT", "EIGHTOSTRUCT1", ["FIRSTOSTRUCT", "SECONDOSTRUCT", "THIRDOSTRUCT", "FOURTHOSTRUCT",
                                       "FIFTHOSTRUCT", "SIXTHOSTRUCT", "SEVENTHOSTRUCT", "EIGHTOSTRUCT",
                                       "NINTHOSTRUCT", "TENTHOSTRUCT", "FIRSTVEHICLE", "SECONDVEHICLE",
                                       "FIRSTLARGEEXPDEBRIS", "SECONDLARGEEXPDEBRIS"], "EIGHTSHADOW"),
    ("SECONDFULLSTRUCT", "SECONDFULLSTRUCT1", ["FIRSTFULLSTRUCT", "SECONDFULLSTRUCT"], "SECONDFULLSHADOW"),
    ("EIGHTSHADOW", "EIGHTSHADOW1", [], None),
    ("SECONDFULLSHADOW", "SECONDFULLSHADOW1", [], None),
    ("FOURTHWALL", "FOURTHWALL1", ["FIRSTWALL", "SECONDWALL", "THIRDWALL", "FOURTHWALL"], None),
    ("FOURTHDOOR", "FOURTHDOOR1", ["FIRSTDOOR", "SECONDDOOR", "THIRDDOOR", "FOURTHDOOR"], "FOURTHDOORSHADOW"),
    ("FOURTHDOORSHADOW", "FOURTHDOORSH1", [], None),
    ("ROADPIECES", "ROADPIECES001", ["ROADPIECES"], None),
    ("FOURTHDECORATIONS", "FOURTHDECORATIONS1", ["FIRSTDECORATIONS", "SECONDDECORATIONS", "THIRDDECORATIONS",
                                                 "FOURTHDECORATIONS"], None),
    ("FOURTHWALLDECAL", "FOURTHWALLDECAL1", ["FIRSTWALLDECAL", "SECONDWALLDECAL", "THIRDWALLDECAL",
                                             "FOURTHWALLDECAL", "FIFTHWALLDECAL", "SIXTHWALLDECAL",
                                             "SEVENTHWALLDECAL", "EIGTHWALLDECAL"], None),
    ("FOURTHFLOOR", "FOURTHFLOOR1", ["FIRSTFLOOR", "SECONDFLOOR", "THIRDFLOOR", "FOURTHFLOOR"], None),
    ("FOURTHROOF", "FOURTHROOF1", ["FIRSTROOF", "SECONDROOF", "THIRDROOF", "FOURTHROOF"], None),
    ("SECONDSLANTROOF", "SECONDSLANTROOF1", ["FIRSTSLANTROOF", "SECONDSLANTROOF"], None),
    ("SECONDONROOF", "SECONDONROOF1", ["FIRSTONROOF", "SECONDONROOF"], None),
    ("FOURTHISTRUCT", "FOURTHISTRUCT1", ["FIRSTISTRUCT", "SECONDISTRUCT", "THRIDISTRUCT", "FOURTHISTRUCT",
                                         "FIFTHISTRUCT", "SIXTHISTRUCT", "SEVENTHISTRUCT", "EIGHTISTRUCT"], None),
    # the road pictures stand after FIRSTROAD, the one 1.13 type of the roads' run, so the block is named by the type
    # that follows it
    ("DEBRISROCKS", "DEBRISROCKS1", ["FIRSTROAD"], None),
    ("DEBRISMISC", "DEBRISMISC1", ["DEBRISROCKS", "DEBRISWOOD", "DEBRISWEEDS", "DEBRISGRASS", "DEBRISSAND",
                                   "DEBRISMISC", "DEBRIS2MISC", "ANOTHERDEBRIS"], None),
    ("FENCESTRUCT", "FENCESTRUCT1", ["FENCESTRUCT"], "FENCESHADOW"),
    ("FENCESHADOW", "FENCESHADOW1", [], None),
]

# slots left out: what stands in them is not what the slot is for
LEFT_OUT = {
    (1, "REGWATERTEXTURE"): "the caves' pit pieces (pit_1.sti) stand in the water slot; as pool water they would be water",
}

# A road is two slots. FIRSTROAD holds the pictures of whole road shapes: the map editor's road window shows them,
# and a picked shape is laid out of single tiles from ROADPIECES. A pool road picture is therefore one tileset's
# FIRSTROAD graphic together with the ROADPIECES graphic that tileset lays it with; the same picture file with
# another tileset's pieces is another pool type. The pieces are pool types of their own.
ROAD_PICTURES = "FIRSTROAD"
ROAD_PIECES = "ROADPIECES"

# The pool type holds as many tiles as the file has pictures, where that is fewer than the slot may hold: the six
# road piece files have 312 of 400, and the editor's road shapes name pieces 1 to 312.
TILES_AS_THE_FILE_HAS = {"ROADPIECES"}

# the shadow slot of a structure slot (TileEngine\TileDat.cpp, gForwardShadowBuddys)
SHADOW_OF = {}
for a, b in zip(["FIRST", "SECOND", "THIRD", "FOURTH", "FIFTH", "SIXTH", "SEVENTH", "EIGHT"],
                ["FIRST", "SECOND", "THIRD", "FOURTH", "FIFTH", "SIXTH", "SEVENTH", "EIGHT"]):
    SHADOW_OF[a + "OSTRUCT"] = b + "SHADOW"
for a in ["FIRST", "SECOND", "THIRD", "FOURTH"]:
    SHADOW_OF[a + "FULLSTRUCT"] = a + "FULLSHADOW"
    SHADOW_OF[a + "DOOR"] = a + "DOORSHADOW"
SHADOW_OF.update({"FENCESTRUCT": "FENCESHADOW", "FIRSTVEHICLE": "FIRSTVEHICLESHADOW",
                  "SECONDVEHICLE": "SECONDVEHICLESHADOW", "NINTHOSTRUCT": "NINTHOSTRUCTSHADOW",
                  "TENTHOSTRUCT": "TENTHOSTRUCTSHADOW", "FIRSTLARGEEXPDEBRIS": "FIRSTLARGEEXPDEBRISSHADOW",
                  "SECONDLARGEEXPDEBRIS": "SECONDLARGEEXPDEBRISSHADOW"})

COLUMNS = ["number", "block", "role", "base type", "tiles", "tileset", "file", "graphic (md5)",
           "structure file (md5)", "partner", "sets that have it", "retired"]


def types_of_113():
    """1.13's tile types in 1.13's order: the enum without the lines V:R added."""
    text = io.open(os.path.join(SRC, "TileEngine", "TileDat.h"), encoding="latin-1").read()
    body = re.search(r"enum TileTypeDefines\s*\{(.*?)\};", text, re.S).group(1)
    names = []
    for line in body.splitlines():
        line = line.split("//")[0]
        if "VR_" in line:
            continue
        for word in line.split(","):
            word = word.split("=")[0].strip()
            if word:
                names.append(word)
    assert names[0] == "FIRSTTEXTURE" and names[-1] == "NUMBEROFTILETYPES", names[:3]
    return names[:-1]


def read_slots():
    rows = list(csv.DictReader(io.open(os.path.join(DOCS, "slots.tsv"), encoding="utf-8"), delimiter="\t"))
    by = {}
    for r in rows:
        by[(int(r["tileset"]), r["type name"])] = r
    return by


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--retire", type=int, action="append", default=[])
    args = ap.parse_args()

    names113 = types_of_113()
    number113 = {n: i for i, n in enumerate(names113)}
    slots = read_slots()
    sets = sorted({s for s, _ in slots})
    block_of_base = {}
    for block, _tile, bases, _sh in BLOCKS:
        for b in bases:
            assert b in number113, b
            assert b not in block_of_base, b
            block_of_base[b] = block
    shadow_block = {block: sh for block, _t, _b, sh in BLOCKS}

    def resolved(s, tname):
        r = slots[(s, tname)]
        return (s if r["from"] == "own" else 0), r

    def owns(s, tname):
        r = slots[(s, tname)]
        return r["from"] == "own" and bool(r["file"])

    # what is in the data now: key -> entry
    found = collections.OrderedDict()
    for s in sets:
        for tname in names113[:number113["FIRSTSWITCHES"] + 1]:
            if tname not in block_of_base:
                continue
            if (s, tname) in LEFT_OUT:
                continue
            from_set, road = s, None
            if tname == ROAD_PICTURES:
                # every tileset with a road of its own, be it the pictures or the pieces
                if not owns(s, ROAD_PICTURES) and not owns(s, ROAD_PIECES):
                    continue
                from_set, r = resolved(s, ROAD_PICTURES)
                road = resolved(s, ROAD_PIECES)[1]["graphic (md5)"]
                if not r["file"] or not road:
                    continue
            else:
                r = slots[(s, tname)]
                if not owns(s, tname):
                    continue
            block = block_of_base[tname]
            tiles = int(r["tiles the type holds"])
            if tname in TILES_AS_THE_FILE_HAS:
                tiles = min(tiles, int(r["images"]))
            shadow = None
            if shadow_block[block]:
                sh_set, sh = resolved(s, SHADOW_OF[tname])
                shadow = (sh_set, sh["file"], sh["graphic (md5)"])
            key = (block, r["graphic (md5)"], r["structure file (md5)"], shadow[2] if shadow else road or "")
            e = found.get(key)
            if e is None:
                e = found[key] = {"block": block, "base": tname, "tiles": tiles, "set": from_set, "file": r["file"],
                                  "md5": r["graphic (md5)"], "jsd": r["structure file (md5)"], "shadow": shadow,
                                  "road": road, "sets": []}
            elif tiles > e["tiles"]:
                e["base"], e["tiles"] = tname, tiles
            e["sets"].append(s)

    # graphics of plain 1.13's tilesets that V:R's table does not name (tile_pool_extra.py)
    extra_path = os.path.join(DOCS, "extra_slots.tsv")
    extra_taken = extra_left = 0
    if os.path.exists(extra_path):
        for r in csv.DictReader(io.open(extra_path, encoding="utf-8"), delimiter="\t"):
            tname = r["type name"]
            if r["taken"] != "taken":
                continue
            if tname not in block_of_base or tname in (ROAD_PICTURES, ROAD_PIECES):
                extra_left += 1
                continue
            block = block_of_base[tname]
            shadow = None
            if shadow_block[block]:
                shadow = (int(r["shadow tileset"]), r["shadow file"], r["shadow (md5)"])
            key = (block, r["graphic (md5)"], r["structure file (md5)"], shadow[2] if shadow else "")
            e = found.get(key)
            if e is None:
                e = found[key] = {"block": block, "base": tname, "tiles": int(r["tiles the type holds"]),
                                  "set": int(r["tileset"]), "file": r["file"], "md5": r["graphic (md5)"],
                                  "jsd": r["structure file (md5)"], "shadow": shadow, "road": None, "sets": []}
                extra_taken += 1
            e["sets"].append("1.13's %s" % r["tileset"])

    # the numbers already given out
    old_path = os.path.join(DOCS, "pool.tsv")
    old = []
    if os.path.exists(old_path):
        old = list(csv.DictReader(io.open(old_path, encoding="utf-8"), delimiter="\t"))
    old_number = {}
    retired = {}
    highest = 0
    for r in old:
        n = int(r["number"])
        highest = max(highest, n)
        if r["retired"]:
            retired[n] = r
            continue
        if r["role"] == "shadow":
            continue
        partner = None
        if r["partner"]:
            partner = next(x for x in old if x["number"] == r["partner"])
        key = (r["block"], r["graphic (md5)"], r["structure file (md5)"], partner["graphic (md5)"] if partner else "")
        old_number[key] = (n, int(r["partner"]) if r["partner"] and r["role"] == "structure" else None)

    gone = [k for k in old_number if k not in found and old_number[k][0] not in args.retire]
    if gone:
        for k in gone:
            r = next(x for x in old if int(x["number"]) == old_number[k][0])
            print("GONE from the data: pool type %s, %s from tileset %s, block %s" % (r["number"], r["file"], r["tileset"], r["block"]))
        print("Nothing written. Put the files back, or give --retire <number> for each.")
        return 2
    for k in list(old_number):
        if k not in found:
            n, p = old_number.pop(k)
            for x in (n, p):
                if x is not None:
                    row = dict(next(y for y in old if int(y["number"]) == x))
                    row["retired"] = "yes"
                    retired[x] = row

    # records, block by block, in the order of the tileset they were first found in and of the base type
    records = []            # dicts with COLUMNS' keys
    per_block = collections.OrderedDict((b[0], []) for b in BLOCKS)
    new = 0
    for key, e in found.items():
        if key in old_number:
            n, p = old_number[key]
        else:
            highest += 1
            n = highest
            p = None
            if e["shadow"]:
                highest += 1
                p = highest
            new += 1
        e["number"], e["partner"] = n, p
    pieces_number = {e["md5"]: e["number"] for e in found.values() if e["base"] == ROAD_PIECES}
    order = sorted(found.values(), key=lambda e: (e["set"], number113[e["base"]], e["file"].lower(), e["number"]))
    for e in order:
        row = {"number": e["number"], "block": e["block"],
               "role": "structure" if e["shadow"] else "road picture" if e["road"] else "single",
               "base type": e["base"], "tiles": e["tiles"], "tileset": e["set"], "file": e["file"],
               "graphic (md5)": e["md5"], "structure file (md5)": e["jsd"],
               "partner": e["partner"] if e["partner"] else pieces_number[e["road"]] if e["road"] else "",
               "sets that have it": ",".join(map(str, e["sets"])), "retired": ""}
        per_block[e["block"]].append(row)
        if e["shadow"]:
            sh_set, sh_file, sh_md5 = e["shadow"]
            srow = {"number": e["partner"], "block": shadow_block[e["block"]], "role": "shadow",
                    "base type": SHADOW_OF[e["base"]], "tiles": e["tiles"], "tileset": sh_set, "file": sh_file,
                    "graphic (md5)": sh_md5, "structure file (md5)": "", "partner": e["number"],
                    "sets that have it": "", "retired": ""}
            per_block[srow["block"]].append(srow)
    for block in per_block:
        records.extend(per_block[block])
    numbers = [r["number"] for r in records] + list(retired)
    assert len(numbers) == len(set(numbers)), "a number is used twice"

    # the three files
    out = []
    out.append("// Made by Vengeance\\tools\\tile_pool_make.py from docs\\tilesets\\slots.tsv; do not edit by hand.")
    out.append("// The tile pool's size, block by block (VRTilePool.h). Included by TileEngine\\TileDat.h: it must include")
    out.append("// nothing and define nothing but macros.")
    out.append("#ifndef VR_TILE_POOL_LIST_H")
    out.append("#define VR_TILE_POOL_LIST_H")
    out.append("")
    total_types = total_tiles = 0
    for block, _tile, _bases, _sh in BLOCKS:
        rows = per_block[block]
        tiles = sum(int(r["tiles"]) for r in rows)
        total_types += len(rows)
        total_tiles += tiles
        out.append("#define VR_POOL_COUNT_%s\t%d" % (block, len(rows)))
        out.append("#define VR_POOL_TILES_%s\t%d" % (block, tiles))
    out.append("")
    out.append("#define VR_POOL_TYPE_COUNT\t%d" % total_types)
    out.append("#define VR_POOL_TILE_COUNT\t%d" % total_tiles)
    out.append("#define VR_POOL_HIGHEST_NUMBER\t%d" % max(numbers + [0]))
    out.append("")
    out.append("// in the list of types, right before the 1.13 type X: the block's first and last type")
    out.append("#define VR_POOL_TYPES( X )\tVRPOOL_##X, VRPOOL_##X##_END = VRPOOL_##X + VR_POOL_COUNT_##X - 1,")
    out.append("// in the list of tiles, right before X's first tile: the block's first and last tile")
    out.append("#define VR_POOL_TILES( X )\tVRPOOL_##X##_TILE1, VRPOOL_##X##_TILEEND = VRPOOL_##X##_TILE1 + VR_POOL_TILES_##X - 1,")
    out.append("")
    out.append("// the blocks: B( the 1.13 type it stands before, that type's first tile )")
    out.append("#define VR_POOL_BLOCKS( B ) \\")
    out.append(" \\\n".join("\tB( %s, %s )" % (b[0], b[1]) for b in BLOCKS))
    out.append("")
    out.append("// 1.13's tile types in 1.13's order (%d): the numbers the tileset table and the map files count in" % len(names113))
    out.append("#define VR_113_TILE_TYPE_COUNT\t%d" % len(names113))
    out.append("#define VR_113_TILE_TYPES( T ) \\")
    lines = []
    for i in range(0, len(names113), 6):
        lines.append("\t" + " ".join("T( %s )" % n for n in names113[i:i + 6]))
    out.append(" \\\n".join(lines))
    out.append("")
    out.append("#endif")
    list_text = "\n".join(out) + "\n"

    inc = ["// Made by Vengeance\\tools\\tile_pool_make.py from docs\\tilesets\\slots.tsv; do not edit by hand.",
           "// VR_POOL_RECORD( number, block, base type, tileset the file is read from, file, partner's number or 0, tiles, 1 for a shadow,",
           "//                 a road picture's road pieces: that pool type's number, else 0 )",
           "// in the order of the list of types: block by block, and inside a block as the types stand."]
    for r in records:
        road = r["role"] == "road picture"
        inc.append("VR_POOL_RECORD( %d, %s, %s, %d, \"%s\", %d, %d, %d, %d )" % (
            r["number"], r["block"], r["base type"], int(r["tileset"]), r["file"],
            0 if road else int(r["partner"] or 0), int(r["tiles"]), 1 if r["role"] == "shadow" else 0,
            int(r["partner"]) if road else 0))
    inc_text = "\n".join(inc) + "\n"

    tsv = io.StringIO()
    w = csv.DictWriter(tsv, COLUMNS, delimiter="\t", lineterminator="\n")
    w.writeheader()
    for r in sorted(records + list(retired.values()), key=lambda r: int(r["number"])):
        w.writerow({c: r[c] for c in COLUMNS})
    tsv_text = tsv.getvalue()

    targets = [(os.path.join(VR, "VRTilePoolList.h"), list_text), (os.path.join(VR, "VRTilePoolData.inc"), inc_text),
               (old_path, tsv_text)]
    stale = []
    for path, text in targets:
        have = io.open(path, encoding="utf-8", newline="").read().replace("\r\n", "\n") if os.path.exists(path) else None
        if have != text:
            stale.append(path)
            if not args.check:
                io.open(path, "w", encoding="utf-8", newline="\n").write(text)

    print("pool: %d types (%d graphics with %d shadows), %d tiles; %d new, %d retired; highest number %d" % (
        total_types, len(found), sum(1 for r in records if r["role"] == "shadow"), total_tiles, new, len(retired),
        max(numbers + [0])))
    for block in per_block:
        rows = per_block[block]
        print("  before %-18s %4d types %6d tiles" % (block, len(rows), sum(int(r["tiles"]) for r in rows)))
    print("  from plain 1.13's tilesets (extra_slots.tsv): %d graphics; %d of a kind the pool does not hold" % (
        extra_taken, extra_left))
    pooled = set(block_of_base)
    left = collections.Counter()
    for (s, tname), r in slots.items():
        if r["from"] == "own" and r["file"] and tname not in pooled and tname not in SHADOW_OF.values():
            left[tname] += 1
    print("  slots not in the pool (own files of the sets, counted with repeats): " +
          ", ".join("%s %d" % kv for kv in sorted(left.items(), key=lambda kv: number113[kv[0]])))
    if args.check:
        print("up to date" if not stale else "NOT up to date: " + ", ".join(os.path.basename(p) for p in stale))
        return 1 if stale else 0
    print("written: " + (", ".join(os.path.basename(p) for p in stale) if stale else "nothing changed"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
