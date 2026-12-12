"""Put tiles of the tile pool (the megatileset, Vengeance\\VRTilePool.h) on a map file, without the map editor.

    python Vengeance\\tools\\map_pool_place.py <map in> <map out> <layer>:<tile>:<pool number>:<picture> [...]
    python Vengeance\\tools\\map_pool_place.py <map> --list

    layer        land, object, struct, shadow, roof or onroof
    tile         the tile's number on the map (row * columns + column)
    pool number  the pool type's own number, the first column of Vengeance\\docs\\tilesets\\pool.tsv
    picture      which picture of the graphic, counted from 1 (what the map editor calls the sub index)

First use (12 December 2026): the control terminal of V:R's fifth SAM on N16's map, which never had one (Andrzej:
"N16 - yeah, we could."; asked where it stands: "North building"):

    python Vengeance\\tools\\map_pool_place.py <n16.dat> <out n16.dat> struct:5984:404:4

What it does. A map file names a tile by one byte for its type and one for its picture (the object layer: two bytes
for the picture). A pool tile is written with the type byte 255, and the pool types' numbers stand at the very end of
the file, after everything 1.13 writes: one UINT16 for each such tile in the order the tiles stand in the file (layer
by layer: land, object, struct, shadow, roof, onroof; inside a layer tile by tile), then a UINT32 with their count,
then the eight bytes VRPOOL01 (VRTilePoolMapSaveEnd / VRTilePoolMapLoadBegin). This script adds the tile as the last
one of its layer on that map tile, raises the tile's count for the layer and writes the end piece anew. Nothing else
in the file moves or changes: the other parts of a map hold no places in the file.

It can be run again: a tile that already stands there (same layer, map tile, pool number and picture) is left alone,
so running it on its own output gives the same file byte for byte. It never re-saves a map through the game, so the
map keeps its format, its size and everything the editor would rewrite.

It does not check that a structure finds room (that the tiles its structure data covers are free): the game does
when it loads the map, and leaves a tile out that does not fit. Check with a test run (VRTest.h: samterminal for the
terminal) or with the map editor's -VRTILEDUMP.

--list writes the pool tiles a map holds and changes nothing.
"""
import csv
import hashlib
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
POOL_TSV = os.path.join(os.path.dirname(HERE), "docs", "tilesets", "pool.tsv")

LAYERS = ("land", "object", "struct", "shadow", "roof", "onroof")
POOL_TYPE = 255
MARK = b"VRPOOL01"


def stop(text):
    raise SystemExit("map_pool_place: " + text)


def read_pool():
    pool = {}
    with open(POOL_TSV, encoding="utf-8", newline="") as f:
        for row in csv.DictReader(f, delimiter="\t"):
            pool[int(row["number"])] = row
    return pool


def step_of(layer):
    return 3 if layer == 1 else 2


def counts_of(c):
    """How many tiles each of the six layers holds on one map tile, from its four count bytes (SaveWorld)."""
    return [c[0] & 15, c[1] & 15, c[1] >> 4, c[2] & 15, c[2] >> 4, c[3] & 15]


def set_count(c, layer, n):
    c = bytearray(c)
    if layer == 0:
        c[0] = (c[0] & 0xF0) | n
    elif layer == 1:
        c[1] = (c[1] & 0xF0) | n
    elif layer == 2:
        c[1] = (c[1] & 0x0F) | (n << 4)
    elif layer == 3:
        c[2] = (c[2] & 0xF0) | n
    elif layer == 4:
        c[2] = (c[2] & 0x0F) | (n << 4)
    else:
        c[3] = (c[3] & 0xF0) | n
    return bytes(c)


def parse(b):
    """The head, the tiles of the six layers and the rest of a map file (LoadWorld, TileEngine/worlddef.cpp)."""
    major = struct.unpack_from("<f", b, 0)[0]
    minor = b[4]
    if not 7.0 <= major <= 8.0:
        stop("map format %.2f/%d: this script reads formats 7 and 8 (maps with their own rows and columns)" % (major, minor))
    rows, cols = struct.unpack_from("<ii", b, 5)
    size = rows * cols
    o = 13 + 12 + 2 * size                  # flags, tileset, soldier size; a height for every tile
    m = {"head": b[:o], "rows": rows, "cols": cols, "tileset": struct.unpack_from("<i", b, 17)[0]}
    m["counts"] = [b[o + 4 * i:o + 4 * i + 4] for i in range(size)]
    o += 4 * size
    m["layers"] = []
    for layer in range(6):
        st, per = step_of(layer), []
        for i in range(size):
            n = counts_of(m["counts"][i])[layer]
            per.append([b[o + k * st:o + (k + 1) * st] for k in range(n)])
            o += n * st
        m["layers"].append(per)
    if o > len(b):
        stop("the tiles run past the end of the file: not a map this script can read")
    # the end piece
    numbers = []
    end = len(b)
    if b.endswith(MARK):
        n = struct.unpack_from("<I", b, len(b) - len(MARK) - 4)[0]
        end = len(b) - len(MARK) - 4 - 2 * n
        if end < o:
            stop("the end piece names %d pool tiles, more than the file can hold" % n)
        numbers = list(struct.unpack_from("<%dH" % n, b, end))
    m["rest"] = b[o:end]
    # give every tile of type 255 its pool number, in file order
    k = 0
    m["pool"] = {}
    for layer in range(6):
        for i in range(size):
            for j, el in enumerate(m["layers"][layer][i]):
                if el[0] == POOL_TYPE:
                    if k >= len(numbers):
                        stop("a tile of type 255 without a pool number at the file's end (layer %s, map tile %d)" % (LAYERS[layer], i))
                    m["pool"][(layer, i, j)] = numbers[k]
                    k += 1
    if k != len(numbers):
        stop("the end piece names %d pool tiles, the map holds %d" % (len(numbers), k))
    return m


def write(m):
    out = bytearray(m["head"])
    out += b"".join(m["counts"])
    numbers = []
    for layer in range(6):
        for i, els in enumerate(m["layers"][layer]):
            for j, el in enumerate(els):
                out += el
                if el[0] == POOL_TYPE:
                    numbers.append(m["pool"][(layer, i, j)])
    out += m["rest"]
    if numbers:
        out += struct.pack("<%dH" % len(numbers), *numbers) + struct.pack("<I", len(numbers)) + MARK
    return bytes(out)


def picture_of(layer, el):
    return el[1] if step_of(layer) == 2 else struct.unpack_from("<H", el, 1)[0]


def main():
    args = sys.argv[1:]
    if len(args) == 2 and args[1] == "--list":
        b = open(args[0], "rb").read()
        m = parse(b)
        pool = read_pool()
        print("%s: %d x %d, tileset %d, %d pool tiles" % (args[0], m["rows"], m["cols"], m["tileset"], len(m["pool"])))
        for (layer, i, j), number in sorted(m["pool"].items()):
            row = pool.get(number, {})
            print("  %s:%d:%d:%d   %s of tileset %s" % (LAYERS[layer], i, number, picture_of(layer, m["layers"][layer][i][j]),
                                                    row.get("file", "?"), row.get("tileset", "?")))
        return
    if len(args) < 3:
        stop("usage: map_pool_place.py <map in> <map out> <layer>:<tile>:<pool number>:<picture> [...]   or   <map> --list")
    src, dst, places = args[0], args[1], args[2:]
    b = open(src, "rb").read()
    m = parse(b)
    if write(m) != b:
        stop("%s does not come back byte for byte when written unchanged: not touched" % src)
    pool = read_pool()
    size = m["rows"] * m["cols"]
    added = 0
    for p in places:
        try:
            lname, tile, number, picture = p.split(":")
            layer, tile, number, picture = LAYERS.index(lname), int(tile), int(number), int(picture)
        except ValueError:
            stop("'%s' is not <layer>:<tile>:<pool number>:<picture> with a layer of %s" % (p, ", ".join(LAYERS)))
        row = pool.get(number)
        if row is None:
            stop("%s: the pool has no type %d (pool.tsv)" % (p, number))
        if row.get("retired"):
            stop("%s: pool type %d is retired" % (p, number))
        if not 0 <= tile < size:
            stop("%s: the map has tiles 0 to %d" % (p, size - 1))
        if not 1 <= picture <= int(row["tiles"]):
            stop("%s: pool type %d (%s) has pictures 1 to %s" % (p, number, row["file"], row["tiles"]))
        if step_of(layer) == 2 and picture > 255:
            stop("%s: this layer holds picture numbers up to 255" % p)
        els = m["layers"][layer][tile]
        what = "%s of tileset %s, pool type %d, picture %d, in the %s layer of map tile %d (row %d, column %d)" % (
            row["file"], row["tileset"], number, picture, lname, tile, tile // m["cols"], tile % m["cols"])
        if any(el[0] == POOL_TYPE and m["pool"][(layer, tile, j)] == number and picture_of(layer, el) == picture
               for j, el in enumerate(els)):
            print("already there: " + what)
            continue
        if len(els) >= 15:
            stop("%s: the map tile already holds 15 tiles in this layer" % p)
        el = bytes([POOL_TYPE, picture]) if step_of(layer) == 2 else bytes([POOL_TYPE]) + struct.pack("<H", picture)
        m["pool"][(layer, tile, len(els))] = number
        els.append(el)
        m["counts"][tile] = set_count(m["counts"][tile], layer, len(els))
        print("added: " + what + (" (the layer held %d there before)" % (len(els) - 1)))
        added += 1
    out = write(m)
    check = parse(out)
    if check["pool"] != m["pool"] or check["rest"] != m["rest"]:
        stop("the written map does not read back as meant: nothing written")
    os.makedirs(os.path.dirname(os.path.abspath(dst)), exist_ok=True)
    with open(dst, "wb") as f:
        f.write(out)
    print("%s: %d bytes, md5 %s" % (src, len(b), hashlib.md5(b).hexdigest()))
    print("%s: %d bytes, md5 %s, %d added, %d pool tiles in all" % (dst, len(out), hashlib.md5(out).hexdigest(), added, len(m["pool"])))


if __name__ == "__main__":
    main()
