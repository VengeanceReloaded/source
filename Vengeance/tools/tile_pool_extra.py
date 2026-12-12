"""Graphics of plain 1.13's tilesets that no row of V:R's tileset table names, for the tile pool.

    python Vengeance\\tools\\tile_pool_extra.py [--check]

Andrzej, 12 December 2026, told that 63 graphics of 1.13 are in no V:R tileset and so not in the tile pool (the snow
and mining tilesets, whose numbers V:R uses for tilesets of its own, and vanilla pictures V:R's table no longer
names), and asked "Add 1.13's snow and mining tiles to the pool?": "Yes, add them".

Reads   plain 1.13's tileset table and graphics through stock-test's vfs_config.StockControl.ini (vanilla libraries
        and 1.13's data alone)
        V:R's graphics through vfs_config.VengeanceFixed.ini, and Vengeance\\docs\\tilesets\\slots.tsv (what V:R's
        table names, written by tileset_survey.py)
Writes  Vengeance\\docs\\tilesets\\extra_slots.tsv   one line for every slot of a 1.13 tileset whose graphic V:R's
                                                    table names nowhere; tile_pool_make.py takes the lines marked
                                                    "taken" into the pool beside V:R's own slots

A graphic is taken when the game can read it in V:R's data: TILESETS\\<set>\\<file> gives, through V:R's layers, the
very file 1.13 has there (the 1.13 layer and the vanilla libraries lie under V:R's folders), and so does the shadow
1.13 shows with it. Where a V:R file of the same name lies over it, the line says "covered" and it is not taken: it
would need a copy under another name in the data. The structure file is the one V:R's layers give beside the
picture; the line says so when that differs from 1.13's.

--check writes nothing and says whether extra_slots.tsv is up to date. Nothing else is written anywhere.
"""
import argparse
import csv
import io
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import tileset_survey as S  # noqa: E402  (the type list, the tiles a type holds, the readers)
import tile_pool_make as P  # noqa: E402  (which slot has which shadow slot)

L = S.L
DOCS = os.path.join(S.VR, "Vengeance", "docs", "tilesets")
COLUMNS = ["tileset", "set name in 1.13", "type name", "file", "images", "tiles the type holds", "graphic (md5)",
           "structure file (md5)", "shadow tileset", "shadow file", "shadow (md5)", "where from", "taken", "note"]


def reader(config):
    listing = L.run_vfstree(S.TEST, config)
    cache = {}

    def load(vpath):
        key = vpath.replace("\\", "/").upper()
        if key not in cache:
            hit = listing.get(key)
            if hit:
                real = hit[2] if os.path.isabs(hit[2]) or hit[2][1:2] == ":" else os.path.join(S.TEST, hit[2])
                cache[key] = (L.read_bytes(real), hit[1])
            else:
                cache[key] = (None, None)
        return cache[key]
    return load


def table(load):
    xml = load("Ja2Set.dat.xml")[0].decode("utf-8", errors="replace")
    sets = []
    for m in re.finditer(r'<Tileset index="(\d+)">(.*?)</Tileset>', xml, re.S):
        files = {int(i): f.strip() for i, f in re.findall(r'<file index="(\d+)">([^<]*)</file>', m.group(2))}
        name = re.search(r"<Name>([^<]*)</Name>", m.group(2)).group(1).replace("&amp;", "&")
        sets.append({"id": int(m.group(1)), "name": name, "files": files})
    sets.sort(key=lambda s: s["id"])
    return sets


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()

    stock = reader("vfs_config.StockControl.ini")
    ours = reader("vfs_config.VengeanceFixed.ini")
    sets113 = table(stock)
    sets_vr = table(ours)
    type_number = {n: i for i, n in enumerate(S.TYPES)}

    # every graphic V:R's table names, in a slot of its own or through tileset 0
    have = set()
    for r in csv.DictReader(io.open(os.path.join(DOCS, "slots.tsv"), encoding="utf-8", newline=""), delimiter="\t"):
        if (r["tileset"] or "").strip().isdigit():
            have.add(r["graphic (md5)"])

    def md5_of(load, vpath):
        b = load(vpath)[0]
        return (S.md5(b), b) if b is not None else ("", None)

    rows = []
    for s in sets113:
        for t in range(S.SAVED):
            fname = s["files"].get(t, "")
            if not fname:
                continue
            vp = "TILESETS/%d/%s" % (s["id"], fname)
            h, b = md5_of(stock, vp)
            if not h or h in have:
                continue
            tname = S.TYPES[t]
            if tname in P.SHADOW_OF.values():
                continue                    # a shadow comes with its structure
            info = S.sti_info(b) or {"images": 0}
            same_number = s["id"] < len(sets_vr) and sets_vr[s["id"]]["name"] != s["name"]
            row = {"tileset": s["id"], "set name in 1.13": s["name"], "type name": tname, "file": fname,
                   "images": info["images"], "tiles the type holds": S.PER_TYPE[t], "graphic (md5)": h,
                   "structure file (md5)": "", "shadow tileset": "", "shadow file": "", "shadow (md5)": "",
                   "where from": "a 1.13 tileset whose number V:R uses for another" if same_number
                   else "a slot V:R's table gives to another file" if s["id"] < len(sets_vr)
                   else "a 1.13 tileset V:R's table does not have",
                   "taken": "taken", "note": ""}
            notes = []
            ours_h = md5_of(ours, vp)[0]
            if ours_h != h:
                row["taken"] = "covered" if ours_h else "not in V:R's data"
                notes.append("V:R's data has another file of this name here" if ours_h else "the file is not in V:R's data")
            jsd = vp[:vp.rindex(".")] + ".jsd"
            j113, jvr = md5_of(stock, jsd)[0], md5_of(ours, jsd)[0]
            row["structure file (md5)"] = jvr
            if j113 != jvr:
                notes.append("V:R's data gives another structure file than 1.13's")
            if tname in P.SHADOW_OF:
                st = type_number[P.SHADOW_OF[tname]]
                sh_set, sh_file = s["id"], s["files"].get(st, "")
                if not sh_file:
                    sh_set, sh_file = 0, sets113[0]["files"].get(st, "")
                if sh_file:
                    sp = "TILESETS/%d/%s" % (sh_set, sh_file)
                    sh113, shvr = md5_of(stock, sp)[0], md5_of(ours, sp)[0]
                    row["shadow tileset"], row["shadow file"], row["shadow (md5)"] = sh_set, sh_file, sh113
                    if sh113 != shvr and row["taken"] == "taken":
                        row["taken"] = "shadow covered"
                        notes.append("V:R's data has another file under the shadow's name")
            row["note"] = "; ".join(notes)
            rows.append(row)

    out = io.StringIO()
    w = csv.DictWriter(out, COLUMNS, delimiter="\t", lineterminator="\n")
    w.writeheader()
    for r in rows:
        w.writerow(r)
    text = out.getvalue()
    path = os.path.join(DOCS, "extra_slots.tsv")
    old = io.open(path, encoding="utf-8", newline="").read().replace("\r\n", "\n") if os.path.exists(path) else None

    graphics = {}
    for r in rows:
        graphics.setdefault(r["graphic (md5)"], r)
    taken = [r for r in graphics.values() if r["taken"] == "taken"]
    print("slots of 1.13 whose graphic V:R's table names nowhere: %d, different graphics: %d, taken: %d" % (
        len(rows), len(graphics), len(taken)))
    for r in graphics.values():
        if r["taken"] != "taken":
            print("  not taken: TILESETS\\%s\\%s (%s): %s" % (r["tileset"], r["file"], r["type name"], r["note"]))
    if args.check:
        print("up to date" if old == text else "NOT up to date: extra_slots.tsv")
        return 0 if old == text else 1
    if old != text:
        io.open(path, "w", encoding="utf-8", newline="\n").write(text)
    print("written: extra_slots.tsv" if old != text else "written: nothing changed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
