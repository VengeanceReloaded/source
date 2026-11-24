# Summarise a profileid_analysis.cmd build log: every place where a ProfileID is converted to a narrower type.
# usage: python profileid_report.py <build.log> [--lines]
import re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")
log = open(sys.argv[1], encoding="utf-8", errors="replace").read()
show_lines = "--lines" in sys.argv
pat = re.compile(r"^(?P<file>[A-Za-z]:[^\n(]+)\((?P<line>\d+)(?:,\d+)?\)\s*:\s*warning C42(?:44|42):\s*(?P<msg>[^\n]*'ProfileID'[^\n]*)$", re.M)
seen, by_file = set(), collections.defaultdict(list)
for m in pat.finditer(log):
    key = (m["file"].lower(), int(m["line"]))
    if key in seen:
        continue
    seen.add(key)
    by_file[m["file"]].append((int(m["line"]), m["msg"]))
errors = len(re.findall(r"\): (?:fatal )?error ", log))
print(f"{len(seen)} places in {len(by_file)} files still narrow a ProfileID; compile errors in the log: {errors}")
for f in sorted(by_file, key=lambda f: -len(by_file[f])):
    print(f"{len(by_file[f]):5d}  {f}")
    if show_lines:
        for line, msg in sorted(by_file[f]):
            print(f"         {line}: {msg}")
