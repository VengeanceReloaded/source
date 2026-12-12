"""Read-only survey of V:R's tilesets and maps, for the merged tileset question (10 December 2026).

    python tileset_survey.py [<out dir>] [<vfs config>]

Reads the tileset table (Ja2Set.dat.xml), the tile graphics (TILESETS\\<n>\\*.sti), their structure files (.jsd) and
every map (MAPS\\*.dat) as the game resolves them through the data layers of a stock-test VFS config (default
vfs_config.VengeanceFixed.ini: vanilla libraries, 1.13, V:R's folders, Fixes on top; stock-test's vfstree.exe decides
which copy wins, this script only reads). The type list and the tiles each type may hold are read from 1.13's
TileEngine/TileDat.h and TileDat.cpp in this checkout. Writes nothing outside <out dir>
(default: Vengeance/docs/tilesets next to this script's folder).

Tables written (tab separated):
  slots.tsv        every tileset x every map-saved type: the file used, whose it is (own or tileset 0), images, size
  graphics.tsv     every distinct graphic by content: names, sets, type slots, images, size, structure variants
  kinds.tsv        per kind of type (walls, roofs, ...): slots in the list, distinct graphics, most used by one set
  conflicts.tsv    same graphic with different structure data, same name with different content
  maps.tsv         every map: tileset, size, layer, types used, own and fallback, tiles out of range
  map_types.tsv    every map x type used: file, own/fallback, elements, highest subindex
  summary.md       the totals in words
"""
import collections
import hashlib
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
VR = os.path.dirname(os.path.dirname(HERE))
TEST = r"C:\Vengeance\stock-test"
sys.path.insert(0, os.path.join(TEST, "tools"))
sys.dont_write_bytecode = True
import fixlib as L  # noqa: E402  (read-only helpers: vfstree listing, library reader)

sys.stdout.reconfigure(encoding="utf-8", errors="replace")


# ---------------------------------------------------------------------------------------------------------------
# the type list and the tiles per type, from 1.13's source
def type_list():
    text = open(os.path.join(VR, "TileEngine", "TileDat.h"), encoding="latin-1").read()
    body = text[text.index("enum TileTypeDefines"):]
    body = body[body.index("{") + 1:body.index("};")]
    # 1.13's types in 1.13's order: the lines V:R added for the tile pool's blocks (VR_POOL_TYPES) are passed by, the
    # tileset table and the map files count without them
    body = "\n".join(line for line in body.splitlines() if "VR_" not in line)
    body = re.sub(r"//[^\n]*", "", body)
    names = [re.sub(r"\s*=.*", "", n.strip()) for n in body.split(",") if n.strip()]
    return [n for n in names if n != "NUMBEROFTILETYPES"]


def tiles_per_type(types):
    text = open(os.path.join(VR, "TileEngine", "TileDat.cpp"), encoding="latin-1").read()
    body = text[text.index("gNumTilesPerType[ NUMBEROFTILETYPES ] ="):]
    body = body[body.index("{") + 1:body.index("};")]
    body = re.sub(r"//[^\n]*", "", body)
    out = []
    for expr in [e.strip() for e in body.split(",") if e.strip()]:
        m = re.match(r"^(\w+?)(\d+)\s*-\s*(\w+?)(\d+)\s*\+\s*1$", expr)
        if m:
            out.append(int(m.group(2)) - int(m.group(4)) + 1)
        elif expr == "1":
            out.append(1)
        elif expr.startswith("SPECIALTILE"):
            out.append(-1)          # a UI type, never in a map; not needed here
        else:
            raise SystemExit("cannot read tiles per type: " + expr)
    return out + [0] * (len(types) - len(out))


TYPES = type_list()
PER_TYPE = tiles_per_type(TYPES)
SAVED = TYPES.index("FIRSTSWITCHES") + 1          # types a map can hold: 0 .. FIRSTSWITCHES


def kind_of(name):
    rules = (
        (r"TEXTURE$", "ground texture"), (r"^FIRSTCLIFF", "cliff"), (r"FULLSTRUCT$", "object (tree)"),
        (r"FULLSHADOW$", "object shadow (tree)"), (r"OSTRUCTSHADOW$", "object shadow"), (r"OSTRUCT$", "object"),
        (r"DOORSHADOW$", "door shadow"), (r"VEHICLESHADOW$", "vehicle shadow"), (r"DEBRISSTRUCTSHADOW$", "wreck shadow"),
        (r"EXPDEBRISSHADOW$", "blast debris shadow"), (r"^FENCESHADOW$", "fence shadow"), (r"SHADOW$", "object shadow"),
        (r"WALLDECAL$", "wall decal"), (r"WALL$", "wall"), (r"DOOR$", "door"), (r"DECORATIONS$", "decoration"),
        (r"FLOOR$", "floor"), (r"SLANTROOF$", "slanted roof"), (r"HIGHROOF$", "high roof"), (r"ONROOF$", "on roof"),
        (r"ROOF$", "flat roof"), (r"CISTRUCT$", "interior (cave)"), (r"ISTRUCT$", "interior furniture"),
        (r"^FIRSTROAD$|^ROADPIECES$", "road"), (r"^DEBRIS(ROCKS|WOOD|WEEDS|GRASS|SAND|MISC)$|^DEBRIS2MISC$|^ANOTHERDEBRIS$",
                                               "ground debris"),
        (r"VEHICLE$", "vehicle"), (r"DEBRISSTRUCT$", "wreck"), (r"EXPLDEBRIS$|LARGEEXPDEBRIS$", "blast debris"),
        (r"BLOOD$", "blood"), (r"^FENCESTRUCT$", "fence"), (r"^ANIOSTRUCT$", "animated object"),
        (r"^FIRSTSWITCHES$", "switches"), (r"^SLANTROOFCEILING$|^MOCKFLOOR$|^FOURTHWINDOW$", "other"),
    )
    for pat, kind in rules:
        if re.search(pat, name):
            return kind
    return "other"


# ---------------------------------------------------------------------------------------------------------------
def sti_info(b):
    """(images, width x height of the largest image, has per-image extra data) of an .sti file."""
    if b[:4] != b"STCI":
        return None
    flags = struct.unpack_from("<I", b, 16)[0]
    if not flags & 0x0008:                       # not indexed (8 bit with sub images)
        return {"images": 1, "indexed": False, "aux": False, "anim": 0, "multi": 0}
    n = struct.unpack_from("<H", b, 28)[0]
    app = struct.unpack_from("<I", b, 48)[0]
    info = {"images": n, "indexed": True, "aux": app == n * 16, "anim": 0, "multi": 0}
    if info["aux"] and app:
        aux = b[len(b) - app:]
        for i in range(n):
            wall, ntiles, loc, _u1, _u2, _u3, cur, frames, fl = struct.unpack_from("<BBHBBBBBB", aux, i * 16)
            if fl & 0x02:
                info["anim"] += 1
            if ntiles > 1:
                info["multi"] += 1
    return info


def jsd_info(b):
    if b[:4] != b"JSD\0" and b[:3] != b"JSD":
        return None
    n_images, n_stored = struct.unpack_from("<HH", b, 4)
    return {"images": n_images, "stored": n_stored}


def md5(b):
    return hashlib.md5(b).hexdigest()


def main():
    out = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(VR, "Vengeance", "docs", "tilesets")
    config = sys.argv[2] if len(sys.argv) > 2 else "vfs_config.VengeanceFixed.ini"
    os.makedirs(out, exist_ok=True)
    listing = L.run_vfstree(TEST, config)

    cache = {}

    def load(vpath):
        key = vpath.replace("\\", "/").upper()
        if key not in cache:
            hit = listing.get(key)
            if hit:
                real = hit[2] if os.path.isabs(hit[2]) or hit[2][1:2] == ":" else os.path.join(TEST, hit[2])
                cache[key] = (L.read_bytes(real), hit[1])
            else:
                cache[key] = (None, None)
        return cache[key]

    # the tileset table the game reads
    xml, xml_layer = load("Ja2Set.dat.xml")
    xml = xml.decode("utf-8", errors="replace")
    sets = []
    for m in re.finditer(r'<Tileset index="(\d+)">(.*?)</Tileset>', xml, re.S):
        files = {int(i): f.strip() for i, f in re.findall(r'<file index="(\d+)">([^<]*)</file>', m.group(2))}
        name = re.search(r"<Name>([^<]*)</Name>", m.group(2)).group(1)
        amb = int(re.search(r"<AmbientID>(\d+)</AmbientID>", m.group(2)).group(1))
        sets.append({"id": int(m.group(1)), "name": name, "ambient": amb, "files": files})
    sets.sort(key=lambda s: s["id"])
    assert [s["id"] for s in sets] == list(range(len(sets)))

    # ----- every set x every saved type
    graphics = {}                 # content hash -> record
    names = collections.defaultdict(set)        # file name -> content hashes
    slot = {}                     # (set, type) -> dict
    missing = []
    for s in sets:
        for t in range(SAVED):
            fname = s["files"].get(t, "")
            own = bool(fname)
            src_set = s["id"]
            if not own:
                fname = sets[0]["files"].get(t, "")
                src_set = 0
            if not fname:
                slot[(s["id"], t)] = None
                continue
            vp = "TILESETS/%d/%s" % (src_set, fname)
            b, layer = load(vp)
            if b is None:
                missing.append((s["id"], t, vp))
                slot[(s["id"], t)] = None
                continue
            h = md5(b)
            jb, jlayer = load(vp[:vp.rindex(".")] + ".jsd")
            jh = md5(jb) if jb is not None else ""
            g = graphics.get(h)
            if g is None:
                info = sti_info(b) or {"images": 0, "indexed": False, "aux": False, "anim": 0, "multi": 0}
                g = graphics[h] = dict(info, hash=h, size=len(b), names=set(), sets=set(), types=set(), own_sets=set(),
                                       jsd={}, layers=set())
            g["names"].add(fname.lower())
            g["layers"].add(layer)
            g["sets"].add(s["id"])
            if own:
                g["own_sets"].add(s["id"])
            g["types"].add(t)
            g["jsd"].setdefault(jh, {"size": len(jb) if jb else 0, "sets": set(),
                                     "info": jsd_info(jb) if jb else None})["sets"].add(src_set)
            names[fname.lower()].add(h)
            slot[(s["id"], t)] = {"file": fname, "own": own, "hash": h, "jsd": jh, "layer": layer, "src": src_set}

    with open(os.path.join(out, "slots.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("tileset\tset name\ttype\ttype name\tkind\tfile\tfrom\tdata layer\timages\ttiles the type holds\t"
                 "bytes\tgraphic (md5)\tstructure file (md5)\n")
        for s in sets:
            for t in range(SAVED):
                r = slot[(s["id"], t)]
                if r is None:
                    continue
                g = graphics[r["hash"]]
                fh.write("%d\t%s\t%d\t%s\t%s\t%s\t%s\t%s\t%d\t%d\t%d\t%s\t%s\n" % (
                    s["id"], s["name"], t, TYPES[t], kind_of(TYPES[t]), r["file"], "own" if r["own"] else "tileset 0",
                    r["layer"], g["images"], PER_TYPE[t], g["size"], r["hash"], r["jsd"]))

    # ----- distinct graphics
    def tiles_used(g):          # tiles the game can show of this graphic: cut at the type's limit (largest slot used)
        return min(g["images"], max(PER_TYPE[t] for t in g["types"]))

    with open(os.path.join(out, "graphics.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("graphic (md5)\tnames\tkinds\ttypes\tsets (own)\tsets (all, with fallback)\timages\ttiles shown\t"
                 "animated images\tmulti-tile images\tbytes\tstructure variants\tstructure files (md5:sets)\n")
        for g in sorted(graphics.values(), key=lambda g: (sorted(g["types"])[0], sorted(g["names"])[0])):
            fh.write("%s\t%s\t%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n" % (
                g["hash"], ",".join(sorted(g["names"])), ",".join(sorted({kind_of(TYPES[t]) for t in g["types"]})),
                ",".join(TYPES[t] for t in sorted(g["types"])), ",".join(map(str, sorted(g["own_sets"]))),
                len(g["sets"]), g["images"], tiles_used(g), g["anim"], g["multi"], g["size"], len(g["jsd"]),
                " ".join("%s:%s" % (j or "none", ",".join(map(str, sorted(v["sets"])))) for j, v in g["jsd"].items())))

    # ----- per kind
    kinds = collections.OrderedDict()
    for t in range(SAVED):
        k = kinds.setdefault(kind_of(TYPES[t]), {"types": [], "graphics": set(), "per_set": collections.Counter()})
        k["types"].append(t)
    for s in sets:
        seen = collections.defaultdict(set)
        for t in range(SAVED):
            r = slot[(s["id"], t)]
            if r:
                kinds[kind_of(TYPES[t])]["graphics"].add(r["hash"])
                seen[kind_of(TYPES[t])].add(r["hash"])
        for k, hs in seen.items():
            kinds[k]["per_set"][s["id"]] = len(hs)
    with open(os.path.join(out, "kinds.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("kind\ttype slots in the list\ttiles one slot holds\tdistinct graphics in all sets\t"
                 "most distinct in one set\ttiles of all distinct graphics\tbytes\n")
        for k, v in kinds.items():
            gs = [graphics[h] for h in v["graphics"]]
            fh.write("%s\t%d\t%s\t%d\t%d\t%d\t%d\n" % (
                k, len(v["types"]), "/".join(sorted({str(PER_TYPE[t]) for t in v["types"]}, key=int)), len(gs),
                max(v["per_set"].values()) if v["per_set"] else 0,
                sum(min(g["images"], max(PER_TYPE[t] for t in g["types"] if kind_of(TYPES[t]) == k)) for g in gs),
                sum(g["size"] for g in gs)))

    # ----- conflicts
    multi_jsd = [g for g in graphics.values() if len(g["jsd"]) > 1]
    multi_name = {n: hs for n, hs in names.items() if len(hs) > 1}
    multi_kind = [g for g in graphics.values() if len({kind_of(TYPES[t]) for t in g["types"]}) > 1]
    with open(os.path.join(out, "conflicts.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("case\tname(s)\tdetail\n")
        for g in sorted(multi_jsd, key=lambda g: sorted(g["names"])):
            fh.write("same graphic, different structure data\t%s\t%s\n" % (
                ",".join(sorted(g["names"])),
                "; ".join("%s (%d bytes) in sets %s" % (j[:8] or "no file", v["size"], ",".join(map(str, sorted(v["sets"]))))
                          for j, v in g["jsd"].items())))
        for n, hs in sorted(multi_name.items()):
            fh.write("same name, different graphic\t%s\t%s\n" % (
                n, "; ".join("%s: %d images, %d bytes, sets %s" % (
                    h[:8], graphics[h]["images"], graphics[h]["size"], ",".join(map(str, sorted(graphics[h]["own_sets"]))) or "0 (fallback)")
                    for h in sorted(hs))))
        for g in sorted(multi_kind, key=lambda g: sorted(g["names"])):
            fh.write("same graphic in type slots of different kinds\t%s\t%s\n" % (
                ",".join(sorted(g["names"])), ",".join(TYPES[t] for t in sorted(g["types"]))))
        for sid, t, vp in missing:
            fh.write("file named by the table is missing\t%s\ttileset %d, type %s\n" % (vp, sid, TYPES[t]))

    # ----- maps
    map_rows, map_type_rows = [], []
    used_graphics = collections.Counter()           # graphic hash -> maps using it
    used_tiles = set()                              # (graphic hash, subindex)
    fallback_maps = 0
    per_set_maps = collections.Counter()
    maps = sorted(k for k in listing if k.startswith("MAPS/") and k.endswith(".DAT"))
    bad = []
    for key in maps:
        b, layer = load(key)
        try:
            ver = struct.unpack_from("<f", b, 0)[0]
            minor = b[4]
            rows = cols = 160
            o = 5
            if ver >= 7.0:
                rows, cols = struct.unpack_from("<ii", b, 5)
                o += 8
            size = rows * cols
            flags, tileset = struct.unpack_from("<ii", b, o)
            o += 12
            o += 2 * size
            c = b[o:o + 4 * size]
            o += 4 * size
            use = {}                    # type -> [elements, max sub, set of subs]
            for layer_no in range(6):
                step = 3 if layer_no == 1 else 2
                if layer_no == 0:
                    cnts = [c[4 * i] & 0x0F for i in range(size)]
                elif layer_no == 1:
                    cnts = [c[4 * i + 1] & 0x0F for i in range(size)]
                elif layer_no == 2:
                    cnts = [c[4 * i + 1] >> 4 for i in range(size)]
                elif layer_no == 3:
                    cnts = [c[4 * i + 2] & 0x0F for i in range(size)]
                elif layer_no == 4:
                    cnts = [c[4 * i + 2] >> 4 for i in range(size)]
                else:
                    cnts = [c[4 * i + 3] & 0x0F for i in range(size)]
                total = sum(cnts)
                seg = b[o:o + total * step]
                o += total * step
                for k in range(total):
                    t = seg[k * step]
                    sub = seg[k * step + 1] | (seg[k * step + 2] << 8) if step == 3 else seg[k * step + 1]
                    u = use.get(t)
                    if u is None:
                        u = use[t] = [0, 0, set(), set()]
                    u[0] += 1
                    u[2].add(sub)
                    u[3].add(layer_no)
        except Exception as e:  # noqa: BLE001
            bad.append((key, repr(e)))
            continue
        if tileset < 0 or tileset >= len(sets):
            bad.append((key, "tileset %d not in the table" % tileset))
            continue
        per_set_maps[tileset] += 1
        own_types = fb_types = out_of_range = unknown = 0
        fb_names = []
        for t, (n, _mx, subs, layers) in sorted(use.items()):
            r = slot.get((tileset, t)) if t < SAVED else None
            if r is None:
                unknown += 1
                map_type_rows.append((key, tileset, t, TYPES[t] if t < len(TYPES) else "?", "(no graphic)", "", n,
                                      max(subs), len(subs), 0))
                continue
            g = graphics[r["hash"]]
            limit = min(g["images"], PER_TYPE[t])
            over = sum(1 for sub in subs if sub < 1 or sub > limit)
            out_of_range += over
            if r["own"]:
                own_types += 1
            else:
                fb_types += 1
                fb_names.append(TYPES[t])
            used_graphics[r["hash"]] += 1
            for sub in subs:
                used_tiles.add((r["hash"], sub))
            map_type_rows.append((key, tileset, t, TYPES[t], r["file"], "own" if r["own"] else "tileset 0", n, max(subs),
                                  len(subs), over))
        if fb_types:
            fallback_maps += 1
        map_rows.append((key, layer, "%g.%d" % (ver, minor), rows, cols, tileset, sets[tileset]["name"], len(use),
                         own_types, fb_types, unknown, out_of_range, sum(u[0] for u in use.values()),
                         sum(len(u[2]) for u in use.values())))

    with open(os.path.join(out, "maps.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("map\tdata layer\tformat\trows\tcols\ttileset\tset name\ttypes used\tof the set's own\t"
                 "from tileset 0\twithout a graphic\tdistinct tiles out of range\telements\tdistinct tiles\n")
        for r in map_rows:
            fh.write("\t".join(map(str, r)) + "\n")
    with open(os.path.join(out, "map_types.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("map\ttileset\ttype\ttype name\tfile\tfrom\telements\thighest subindex\tdistinct tiles\t"
                 "distinct tiles out of range\n")
        for r in map_type_rows:
            fh.write("\t".join(map(str, r)) + "\n")

    # ----- totals
    all_g = list(graphics.values())
    tot_tiles = sum(tiles_used(g) for g in all_g)
    tot_images = sum(g["images"] for g in all_g)
    tot_bytes = sum(g["size"] for g in all_g)
    jsd_distinct = {j for g in all_g for j in g["jsd"] if j}
    jsd_bytes = {}
    for g in all_g:
        for j, v in g["jsd"].items():
            if j:
                jsd_bytes[j] = v["size"]
    # what one tileset loads today: its saved types (own or fallback)
    per_set = []
    for s in sets:
        hs = {slot[(s["id"], t)]["hash"] for t in range(SAVED) if slot[(s["id"], t)]}
        per_set.append((s["id"], len(hs), sum(graphics[h]["size"] for h in hs),
                        sum(1 for t in range(SAVED) if slot[(s["id"], t)] and slot[(s["id"], t)]["own"])))
    unused = [g for g in all_g if g["hash"] not in used_graphics]
    # item and UI tiles that share the tile index with the map tiles
    saved_tiles = sum(PER_TYPE[t] for t in range(SAVED))
    ini = open(os.path.join(TEST, "Fixes", "Ja2_Options.INI"), encoding="latin-1").read()
    num_p = int(re.search(r"(?m)^\s*NUM_P_ITEMS\s*=\s*(\d+)", ini).group(1))
    p4 = TYPES.index("P4ITEMS")
    before_p4 = sum(abs(PER_TYPE[t]) if PER_TYPE[t] > 0 else 0 for t in range(p4))
    special = 0
    text = open(os.path.join(VR, "TileEngine", "TileDat.h"), encoding="latin-1").read()
    enum = text[text.index("enum TileDefines"):text.index("NUMBEROFTILES")]
    enum = re.sub(r"//[^\n]*", "", enum)
    ids = [x.strip() for x in enum[enum.index("{") + 1:].split(",") if x.strip()]
    i0 = next(i for i, x in enumerate(ids) if x.startswith("SPECIALTILE_MAPEXIT"))
    i1 = next(i for i, x in enumerate(ids) if x.startswith("SPECIALTILE_COVER_5"))
    special = i1 - i0 + 1
    db_now = before_p4 + special + (num_p - 3) * 5000
    not_map = db_now - saved_tiles

    lines = []
    w = lines.append
    w("# V:R's tilesets and maps, measured (tileset_survey.py)")
    w("")
    w("Stack: `%s` (tileset table from the layer \"%s\"). Types a map can hold: %d (0 to FIRSTSWITCHES), "
      "holding %d tiles in all." % (config, xml_layer, SAVED, saved_tiles))
    w("")
    w("## Tilesets")
    w("")
    w("- Tilesets in the table: %d." % len(sets))
    w("- Slots filled by a set's own file: %d of %d (the rest fall back to tileset 0)." % (
        sum(p[3] for p in per_set), len(sets) * SAVED))
    w("- Distinct graphics by content: **%d** (distinct file names: %d). Images in them: %d; tiles the game can "
      "show of them (cut at each type's limit): **%d**." % (len(all_g), len(names), tot_images, tot_tiles))
    w("- Their size: **%.1f MB** on disk; structure files: %d distinct, %.1f MB." % (
        tot_bytes / 1048576.0, len(jsd_distinct), sum(jsd_bytes.values()) / 1048576.0))
    w("- One tileset today loads between %d and %d graphics, %.1f to %.1f MB (median %.1f MB)." % (
        min(p[1] for p in per_set), max(p[1] for p in per_set), min(p[2] for p in per_set) / 1048576.0,
        max(p[2] for p in per_set) / 1048576.0, sorted(p[2] for p in per_set)[len(per_set) // 2] / 1048576.0))
    w("- Same graphic with different structure data in different sets: %d. Same name with different graphic: %d names. "
      "Same graphic in type slots of different kinds: %d. Files named by the table and missing: %d." % (
          len(multi_jsd), len(multi_name), len(multi_kind), len(missing)))
    w("- Tile index today: %d tiles in the database with NUM_P_ITEMS = %d (%d of them item, pointer and other "
      "non-map tiles). A merged set's %d map tiles plus those: **%d**, against 65,535 (and 64,000 is the code's "
      "\"no tile\" value)." % (db_now, num_p, not_map, tot_tiles, tot_tiles + not_map))
    w("")
    w("| kind | type slots | tiles per slot | distinct graphics | most in one set | tiles | MB |")
    w("|---|---|---|---|---|---|---|")
    for k, v in kinds.items():
        gs = [graphics[h] for h in v["graphics"]]
        w("| %s | %d | %s | %d | %d | %d | %.1f |" % (
            k, len(v["types"]), "/".join(sorted({str(PER_TYPE[t]) for t in v["types"]}, key=int)), len(gs),
            max(v["per_set"].values()) if v["per_set"] else 0,
            sum(min(g["images"], max(PER_TYPE[t] for t in g["types"] if kind_of(TYPES[t]) == k)) for g in gs),
            sum(g["size"] for g in gs) / 1048576.0))
    w("")
    w("## Maps")
    w("")
    w("- Maps read: %d (unreadable: %d)." % (len(map_rows), len(bad)))
    w("- Tilesets used by at least one map: %d of %d; unused: %s." % (
        len(per_set_maps), len(sets), ", ".join(str(s["id"]) for s in sets if s["id"] not in per_set_maps) or "none"))
    w("- Maps that use at least one tile whose type their tileset leaves to tileset 0: %d of %d." % (
        fallback_maps, len(map_rows)))
    w("- Maps with tiles outside their graphic (a subindex above the images or the type's limit): %d; with a type "
      "that has no graphic at all: %d." % (sum(1 for r in map_rows if r[11]), sum(1 for r in map_rows if r[10])))
    w("- Distinct graphics used by maps: %d of %d; never used by any map: %d (%.1f MB). Distinct tiles used: %d." % (
        len(used_graphics), len(all_g), len(unused), sum(g["size"] for g in unused) / 1048576.0, len(used_tiles)))
    w("- Most types used by one map: %d; most distinct tiles: %d." % (
        max(r[7] for r in map_rows), max(r[13] for r in map_rows)))
    by_layer = collections.Counter(r[1] for r in map_rows)
    w("- Maps by the data layer that supplies them: %s." % ", ".join("%s %d" % kv for kv in by_layer.most_common()))
    if bad:
        w("")
        w("Unreadable maps: " + "; ".join("%s (%s)" % b_ for b_ in bad))
    open(os.path.join(out, "summary.md"), "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")
    print("\n".join(lines))


if __name__ == "__main__":
    main()
