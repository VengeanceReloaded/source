"""Compare two runs of the map editor's -VRTILEDUMP (Vengeance/VRMapBatch.h, runner tile_dump.ps1).

usage: python tile_dump_compare.py <reports\\tiledump\\before> <reports\\tiledump\\after>

A line of tiledump.log is a map's fingerprints (what it draws in each tile layer, its structures, its ground, the
cost of its steps) and, after a "|", what is not part of them: milliseconds since the map before, the tiles in the
list, megabytes of address space still free. The fingerprints must be the same in both runs for every map; the rest
is summed up as the cost of the newer build. For a map that differs and has its tiles written out in words in both
runs (vr_tiledump_<map>.txt), the first differing lines are shown. Exit code 0: every map the same; 1: not.
"""
import os
import re
import sys


def read(folder):
    maps, extra, placed = {}, {}, []
    with open(os.path.join(folder, "tiledump.log"), encoding="latin-1") as fh:
        for line in fh:
            line = line.rstrip("\r\n")
            if not line:
                continue
            if line.startswith("PLACED\t"):
                placed.append(line)
                continue
            finger, _, rest = line.partition("\t| ")
            name = finger.split("\t", 1)[0].upper()
            if name.startswith("VRCOMMON_"):        # a copy made by the run itself, with the common tiles put in
                placed.append(line)
                continue
            maps[name] = finger.split("\t")[1:]
            m = re.match(r"(\d+) ms\t(\d+) tiles in the list\t(\d+) MB free", rest)
            extra[name] = tuple(int(x) for x in m.groups()) if m else None
    return maps, extra, placed


def main():
    a_dir, b_dir = sys.argv[1], sys.argv[2]
    a, ax, _pa = read(a_dir)
    b, bx, placed = read(b_dir)
    only_a = sorted(set(a) - set(b))
    only_b = sorted(set(b) - set(a))
    differ = []
    for name in sorted(set(a) & set(b)):
        if a[name] != b[name]:
            parts = [x.split(" ")[0] for x, y in zip(a[name], b[name]) if x != y]
            differ.append((name, parts))
    same = len(set(a) & set(b)) - len(differ)
    print("maps: %d in the first run, %d in the second; %d the same, %d differ, %d only in the first, %d only in "
          "the second" % (len(a), len(b), same, len(differ), len(only_a), len(only_b)))
    for name in only_a:
        print("  only in the first: %s" % name)
    for name in only_b:
        print("  only in the second: %s" % name)
    for name, parts in differ:
        print("  DIFFERS %s: %s" % (name, ", ".join(parts)))
        fa = os.path.join(a_dir, "vr_tiledump_%s.txt" % name)
        fb = os.path.join(b_dir, "vr_tiledump_%s.txt" % name)
        if os.path.exists(fa) and os.path.exists(fb):
            la = open(fa, encoding="latin-1").read().splitlines()
            lb = open(fb, encoding="latin-1").read().splitlines()
            sa, sb = set(la), set(lb)
            gone = [x for x in la if x not in sb][:10]
            new = [x for x in lb if x not in sa][:10]
            for x in gone:
                print("      first only:  %s" % x)
            for x in new:
                print("      second only: %s" % x)

    for line in placed:
        print("  second run, common tiles put into a map: %s" % line.replace("\t", " | "))

    def cost(x):
        rows = [v for v in x.values() if v]
        if not rows:
            return None
        ms = sorted(v[0] for v in rows if v[0])
        return (sum(ms), ms[len(ms) // 2] if ms else 0, max(v[1] for v in rows), min(v[2] for v in rows))

    for label, x, folder in (("first", ax, a_dir), ("second", bx, b_dir)):
        c = cost(x)
        if c:
            print("%s run: %d ms for all maps but the first (loading and fingerprinting), median %d ms a map; largest "
                  "tile list %d tiles; least free address space %d MB" % ((label,) + c))
        run = os.path.join(folder, "run.txt")
        if os.path.exists(run):
            print("   " + open(run, encoding="utf-8", errors="replace").read().strip().replace("\n", "; "))
    return 1 if (differ or only_a or only_b) else 0


if __name__ == "__main__":
    sys.exit(main())
