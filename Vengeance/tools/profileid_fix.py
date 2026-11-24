# Read a profileid_analysis.cmd build log and retype the declarations that still receive a ProfileID as UINT8.
#
# For every "conversion from 'ProfileID' to 'UINT8'" warning the receiving declaration is located and its type is
# changed from UINT8 to ProfileID: a function parameter (in every declaration and definition of that function),
# a local or global variable, a struct field, or a function's return type. Names are left alone.
# Whatever cannot be decided safely is listed as "manual" and left untouched.
#
# usage: python profileid_fix.py <repo root> <build.log> [--dry-run]
# Run the analysis build again afterwards: retyped declarations expose the next layer.
import io, os, re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")

root = os.path.abspath(sys.argv[1])
sources_mode = "--sources" in sys.argv
log = "" if sources_mode else open(sys.argv[2], encoding="utf-8", errors="replace").read()
dry = "--dry-run" in sys.argv
SKIP_DIRS = {"build", "ext", "gamedir", "gamedir-languages", ".git", "export", "vfstree", "tests", "wine", "crash-telemetry", "cmake"}
KEYWORDS = {"if", "while", "for", "switch", "return", "sizeof", "catch", "defined"}
TYPEISH = re.compile(r"^(?:(?:static|extern|inline|virtual|const|unsigned|signed|friend|__inline|FORCEINLINE)\s+)*"
                     r"[A-Za-z_][\w:]*(?:\s*<[^<>]*>)?(?:\s*[\*&])*\s*(?:[A-Za-z_]\w*::)?$")

files = {}
for d, dirs, names in os.walk(root):
    dirs[:] = [x for x in dirs if not (d == root and x in SKIP_DIRS)]
    for n in names:
        if n.lower().endswith((".cpp", ".h", ".hpp", ".c")):
            p = os.path.join(d, n)
            files[os.path.normcase(p)] = [p, io.open(p, "r", encoding="latin-1", newline="").read(), False]

edits, manual, fields = [], [], []

def line_of(text, off):
    return text.count("\n", 0, off) + 1

def replace_at(key, off, old, new, why):
    p, text, _ = files[key]
    assert text[off:off + len(old)] == old, (p, off, text[off:off + 20])
    files[key][1] = text[:off] + new + text[off + len(old):]
    files[key][2] = True
    edits.append((os.path.relpath(p, root), line_of(text, off), why))
    return len(new) - len(old)

def match_paren(text, open_off):
    depth = 0
    for i in range(open_off, min(len(text), open_off + 4000)):
        c = text[i]
        if c == "(":
            depth += 1
        elif c == ")":
            depth -= 1
            if depth == 0:
                return i
    return -1

def split_params(text, open_off, close_off):
    out, depth, start = [], 0, open_off + 1
    for i in range(open_off + 1, close_off):
        c = text[i]
        if c in "(<[":
            depth += 1
        elif c in ")>]":
            depth -= 1
        elif c == "," and depth == 0:
            out.append((start, i)); start = i + 1
    out.append((start, close_off))
    return out

def enclosing_call(text, off):
    """(callee name, argument index, offset of the name) for the call whose argument list contains off."""
    depth, commas, i = 0, 0, off - 1
    floor = max(0, off - 3000)
    while i >= floor:
        c = text[i]
        if c in ")]":
            depth += 1
        elif c in "([":
            if depth == 0:
                if c != "(":
                    return None
                m = re.search(r"([A-Za-z_]\w*)\s*$", text[max(0, i - 200):i])
                if not m:
                    return None
                return m.group(1), commas, i - (len(text[max(0, i - 200):i]) - m.start(1))
            depth -= 1
        elif c == "," and depth == 0:
            commas += 1
        elif c in ";{}" and depth == 0:
            return None
        i -= 1
    return None

def retype_param(name, index, why):
    """Retype parameter number index of every declaration or definition of function name. Returns how many."""
    changed = 0
    pat = re.compile(r"\b" + re.escape(name) + r"\s*\(")
    for key in list(files):
        pos = 0
        while True:
            text = files[key][1]
            m = pat.search(text, pos)
            if not m:
                break
            pos = m.end()
            ls = text.rfind("\n", 0, m.start()) + 1
            prefix = text[ls:m.start()]
            cut = max(prefix.rfind(";"), prefix.rfind("{"), prefix.rfind("}"))
            prefix = prefix[cut + 1:].strip()
            if not prefix or not TYPEISH.match(prefix) or prefix.split()[0] in KEYWORDS | {"else", "case", "delete", "new", "throw"}:
                continue
            open_off = m.end() - 1
            close_off = match_paren(text, open_off)
            if close_off < 0:
                continue
            params = split_params(text, open_off, close_off)
            if index >= len(params):
                continue
            s, e = params[index]
            pm = re.match(r"(\s*(?:const\s+)?)UINT8\b(?!\s*\*)", text[s:e])
            if pm:
                replace_at(key, s + pm.end(1), "UINT8", "ProfileID", f"parameter {index + 1} of {name}: {why}")
                changed += 1
            elif re.match(r"\s*(?:const\s+)?ProfileID\b", text[s:e]):
                changed += 1            # retyped earlier in this run or a previous one
    return changed

def retype_return(name, why):
    changed = 0
    pat = re.compile(r"\bUINT8(\s+(?:[A-Za-z_]\w*::)?)" + re.escape(name) + r"\s*\(")
    for key in list(files):
        pos = 0
        while True:
            text = files[key][1]
            m = pat.search(text, pos)
            if not m:
                break
            pos = m.end()
            ls = text.rfind("\n", 0, m.start()) + 1
            before = text[ls:m.start()].strip()
            if before and not re.match(r"^(?:(?:static|extern|inline|virtual|friend)\s*)+$", before):
                continue
            replace_at(key, m.start(), "UINT8", "ProfileID", f"return type of {name}: {why}")
            changed += 1
    return changed

DECL_SINGLE = r"(?m)^([ \t]*(?:static\s+|extern\s+|const\s+)*)UINT8(\s+{name}\s*(?:\[[^\]\n]*\]\s*)*(?:=[^;,\n]*)?;)"

def single_declaration(text, off):
    """True if the declaration that continues at off declares one variable only (commas inside brackets do not count)."""
    end = text.find(";", off)
    if end < 0 or end - off > 400:
        return False
    rest = text[off:end]
    if "\n" in rest:
        return False
    prev = None
    while prev != rest:
        prev = rest
        rest = re.sub(r"\([^()]*\)|\[[^\[\]]*\]|\{[^{}]*\}", "", rest)
    return "," not in rest and ")" not in rest

def retype_variable(key, off, name, why):
    """Retype the declaration of a local, parameter or global called name that is visible at off."""
    text = files[key][1]
    # nearest declaration above, in the same file
    best = None
    for m in re.finditer(r"\bUINT8\s+" + re.escape(name) + r"\b", text[:off]):
        best = m
    # only a declaration inside the same function counts: function bodies close with "}" in the first column
    scope_start = text.rfind(chr(10) + "}", 0, off)
    if best and best.start() > scope_start:
        after = text[best.end():best.end() + 80].lstrip()
        ls = text.rfind("\n", 0, best.start()) + 1
        before = text[ls:best.start()]
        if after[:1] in ",)" and "(" in text[max(0, best.start() - 1500):best.start()]:
            call = enclosing_call(text, best.start())
            if call and call[0] not in KEYWORDS:
                n = retype_param(call[0], call[1], why)
                if n:
                    return n
        if before.strip() in ("", "static", "const", "static const") and single_declaration(text, best.end()):
            replace_at(key, best.start(), "UINT8", "ProfileID", f"variable {name}: {why}")
            if before == "":
                # declared at file level: other files may declare it extern
                xpat = re.compile(r"(?m)^([ \t]*extern\s+)UINT8(\s+" + re.escape(name) + r"\s*(?:\[[^\]\n]*\]\s*)*;)")
                for k in list(files):
                    pos = 0
                    while True:
                        xm = xpat.search(files[k][1], pos)
                        if not xm:
                            break
                        pos = xm.end()
                        replace_at(k, xm.start() + len(xm.group(1)), "UINT8", "ProfileID", f"extern {name}: {why}")
            return 1
        # declared in the head of a for loop
        if re.search(r"\bfor\s*\(\s*$", before) and single_declaration(text, best.end()):
            replace_at(key, best.start(), "UINT8", "ProfileID", f"loop variable {name}: {why}")
            return 1
        # several variables declared together: move this one into a declaration of its own, on the same line
        le = text.find(chr(10), best.start())
        stmt = re.match(r"([ \t]*(?:static\s+)?)UINT8(\s+)([^;()]*);", text[ls:le])
        if stmt and ls + stmt.start(0) <= best.start():
            decls = [d.strip() for d in stmt.group(3).split(",")]
            mine = [d for d in decls if re.match(re.escape(name) + r"(?![A-Za-z0-9_])", d)]
            rest = [d for d in decls if d not in mine]
            if len(mine) == 1 and rest and all(re.match(r"[A-Za-z_]\w*\s*(?:\[[^\]]*\]\s*)*(?:=\s*[^,]*)?$", d) for d in decls):
                new_stmt = f"{stmt.group(1)}UINT8{stmt.group(2)}{', '.join(rest)}; ProfileID {mine[0]};"
                old_stmt = text[ls:ls + stmt.end(0)]
                replace_at(key, ls, old_stmt, new_stmt, f"variable {name} (split from a shared declaration): {why}")
                return 1
        manual.append((files[key][0], line_of(text, best.start()), f"declaration of {name} shares a line or is unusual: {why}"))
        return -1
    # declared in this function with another type: nothing to retype here
    other = re.search(r"\b(?!return\b|else\b|case\b|goto\b|delete\b|new\b)[A-Za-z_]\w*[ \t\*&]+" + re.escape(name) + r"\s*(?:[;,=\[\)])",
                      text[max(scope_start, 0):off])
    if other:
        return -2
    # a global: retype definitions at file level (first column) and every extern declaration
    n = 0
    pat = re.compile(r"(?m)^((?:static\s+|extern\s+|const\s+)*)UINT8(\s+" + re.escape(name) + r"\s*(?:\[[^\]\n]*\]\s*)*(?:=[^;,\n]*)?;)")
    for k in list(files):
        pos = 0
        while True:
            m = pat.search(files[k][1], pos)
            if not m:
                break
            pos = m.end()
            if "static" in m.group(1) and k != key:
                continue                     # another file's private variable of the same name
            replace_at(k, m.start() + len(m.group(1)), "UINT8", "ProfileID", f"global {name}: {why}")
            n += 1
    return n

def retype_field(name, why):
    pat = re.compile(DECL_SINGLE.format(name=re.escape(name)))
    hits = [(k, m) for k in files for m in pat.finditer(files[k][1]) if k.endswith((".h", ".hpp")) or True]
    hits = [(k, m) for k, m in hits if m.group(1).strip() == ""]
    if len(hits) != 1:
        return -len(hits) if hits else 0
    k, m = hits[0]
    p, text, _ = files[k]
    fields.append((os.path.relpath(p, root), line_of(text, m.start()), name))
    replace_at(k, m.start() + len(m.group(1)), "UINT8", "ProfileID", f"field {name}: {why}")
    return 1

warn = re.compile(r"^(?P<file>[A-Za-z]:[^\n(]+)\((?P<line>\d+),(?P<col>\d+)\)\s*:\s*warning C42(?:44|42):\s*'(?P<kind>[^']+)': conversion from 'ProfileID' to '(?P<to>[^']+)'", re.M)
seen, todo = set(), []
for m in warn.finditer(log):
    k = (os.path.normcase(os.path.abspath(m["file"])), int(m["line"]), int(m["col"]))
    if k not in seen:
        seen.add(k)
        todo.append((k, m["kind"], m["to"]))
# bottom of each file first, so earlier line numbers stay valid while a file is edited
todo.sort(key=lambda t: (t[0][0], -t[0][1], -t[0][2]))
orig = {k: v[1] for k, v in files.items()}

for (key, line, col), kind, to in todo:
    if key not in files:
        manual.append((key, line, "file outside the scanned folders")); continue
    p = files[key][0]
    src = orig[key]                       # positions come from the unedited text
    lines = src.split("\n")
    if line > len(lines):
        continue
    stext = lines[line - 1]
    where = f"{os.path.relpath(p, root)}:{line}"
    if to not in ("UINT8", "const UINT8"):
        manual.append((p, line, f"target type {to}: {stext.strip()[:110]}")); continue
    # map the position into the current (possibly edited) text of this file: edits never add or remove lines
    cur = files[key][1]
    cur_lines_start = [0]
    for mm in re.finditer("\n", cur):
        cur_lines_start.append(mm.end())
    off = cur_lines_start[line - 1] + min(col - 1, len(cur.split("\n")[line - 1]))
    if kind == "argument":
        call = enclosing_call(cur, off)
        if not call or call[0] in KEYWORDS:
            manual.append((p, line, f"cannot find the call: {stext.strip()[:110]}")); continue
        n = retype_param(call[0], call[1], where)
        if n == 0:
            manual.append((p, line, f"no UINT8 parameter {call[1] + 1} found for {call[0]}: {stext.strip()[:90]}"))
    elif kind in ("=", "initializing"):
        cl = cur.split("\n")[line - 1]
        if kind == "initializing":
            im = re.search(r"\bUINT8(?=\s+[A-Za-z_]\w*\s*(?:=|\(|\{))", cl)
            if im:
                replace_at(key, cur_lines_start[line - 1] + im.start(), "UINT8", "ProfileID", f"variable initialised here: {where}")
                continue
        eq = None
        for mm in re.finditer(r"(?<![=!<>+\-*/|&^%])=(?!=)", cl[:max(col - 1, 0)]):
            eq = mm
        if not eq:
            manual.append((p, line, f"cannot find the assignment: {stext.strip()[:110]}")); continue
        lhs = cl[:eq.start()].rstrip()
        dm = re.search(r"(^|[;{(\s])((?:const\s+)?)UINT8\s+([A-Za-z_]\w*)$", lhs)
        if dm:
            replace_at(key, cur_lines_start[line - 1] + dm.start(2) + len(dm.group(2)), "UINT8", "ProfileID", f"variable {dm.group(3)}: {where}")
            continue
        vm = re.search(r"(->|\.)?\s*([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)$", lhs)
        if not vm:
            manual.append((p, line, f"cannot read the left side: {stext.strip()[:110]}")); continue
        name = vm.group(2)
        if vm.group(1):
            n = retype_field(name, where)
            if n <= 0:
                manual.append((p, line, f"field {name} has {-n if n else 'no'} plain UINT8 declarations: {stext.strip()[:90]}"))
        else:
            n = retype_variable(key, off, name, where)
            if n == 0:
                n = retype_field(name, where)      # a member assigned inside its own class
                if n <= 0:
                    manual.append((p, line, f"no UINT8 declaration found for {name}: {stext.strip()[:90]}"))
    elif kind == "return":
        fm = None
        for mm in re.finditer(r"(?m)^[ \t]*(?:static\s+|inline\s+)*(?:UINT8|ProfileID)\s+((?:[A-Za-z_]\w*::)?)([A-Za-z_]\w*)\s*\(", cur[:off]):
            fm = mm
        if not fm:
            manual.append((p, line, f"cannot find the function that returns here: {stext.strip()[:90]}")); continue
        if retype_return(fm.group(2), where) == 0 and "ProfileID" not in fm.group(0):
            manual.append((p, line, f"return type of {fm.group(2)} not retyped: {stext.strip()[:90]}"))
    else:
        manual.append((p, line, f"kind {kind}: {stext.strip()[:110]}"))

if sources_mode:
    # Profile numbers the analysis build cannot trace: values that never come from a ProfileID variable.
    # 1. whatever indexes a table that has one entry per profile
    tables = {"gMercProfiles"}
    for k in files:
        # declarations only: a type, then name[NUM_PROFILES] (not somebody indexing with NUM_PROFILES)
        for m in re.finditer(r"(?m)^[ \t]*(?:extern\s+|static\s+)*[A-Za-z_][\w:]*(?:\s*<[^<>\n]*>)?[ \t\*]+([A-Za-z_]\w*)\s*\[\s*NUM_PROFILES\s*\]", files[k][1]):
            if m.group(0).split()[0] not in ("return", "if", "else", "case"):
                tables.add(m.group(1))
    # not profile tables: the soldier list, a local scratch name, and two tables indexed by vehicle type
    for not_a_table in ("Menptr", "tmp", "gNewVehicle", "giCarPortraits"):
        tables.discard(not_a_table)
    print("tables with one entry per profile:", ", ".join(sorted(tables)), file=sys.stderr)
    # 2. whatever is passed to a parameter that is already a ProfileID
    profile_params = collections.defaultdict(set)
    for k in files:
        t = files[k][1]
        for m in re.finditer(r"(?<![A-Za-z0-9_])ProfileID\s+([A-Za-z_]\w*)\s*(?:=[^,)]*)?[,)]", t):
            if re.search(r"(?i)secondcode", m.group(1)):
                continue                     # a general-purpose value that is only sometimes a profile number
            call = enclosing_call(t, m.start())
            if call and call[0] not in KEYWORDS:
                profile_params[call[0]].add(call[1])
    SIMPLE = re.compile(r"^[A-Za-z_]\w*$")
    MEMBER = re.compile(r"^[\w\s\.\[\]\->]*(?:->|\.)\s*([A-Za-z_]\w*)$")
    done_vars, done_fields = set(), set()

    def consider(key, off, expr, why):
        expr = expr.strip()
        # look through a plain cast: (UINT8)x
        cm = re.match(r"^\(\s*(?:UINT8|INT8|UINT16|INT16|UINT32|INT32)\s*\)\s*(.+)$", expr)
        if cm:
            expr = cm.group(1).strip()
        if SIMPLE.match(expr):
            if expr.isupper() or expr in ("NO_PROFILE", "TRUE", "FALSE", "NULL", "this") or expr[0].isdigit():
                return
            if (key, expr, text_scope(key, off)) in done_vars:
                return
            done_vars.add((key, expr, text_scope(key, off)))
            n = retype_variable(key, off, expr, why)
            if n == 0 and expr.startswith(("ub", "b", "us")) and False:
                pass
        else:
            mm = MEMBER.match(expr)
            if mm and mm.group(1) not in done_fields:
                done_fields.add(mm.group(1))
                if not re.search(r"(?i)prof|merc|npc|speaker|owner|buddy|interjector|complainant|shopkeeper|character", mm.group(1)):
                    manual.append((files[key][0], line_of(files[key][1], off), f"field {mm.group(1)} is used as a profile number, review by hand: {why}"))
                    return
                n = retype_field(mm.group(1), why)
                if n < 0:
                    manual.append((files[key][0], line_of(files[key][1], off), f"field {mm.group(1)} has {-n} plain UINT8 declarations: {why}"))

    def text_scope(key, off):
        return files[key][1].rfind("\n}", 0, off)

    table_pat = re.compile(r"\b(" + "|".join(sorted(map(re.escape, tables), key=len, reverse=True)) + r")\s*\[")
    call_pat = re.compile(r"\b(" + "|".join(sorted(map(re.escape, profile_params), key=len, reverse=True)) + r")\s*\(")
    for k in list(files):
        # index expressions: one pass per file, positions re-read after every edit
        pos = 0
        while True:
            t = files[k][1]
            m = table_pat.search(t, pos)
            if not m:
                break
            pos = m.end()
            depth, j = 1, m.end()
            while j < len(t) and depth:
                depth += (t[j] == "[") - (t[j] == "]")
                j += 1
            expr = t[m.end():j - 1]
            if "\n" in expr or len(expr) > 80:
                continue
            consider(k, m.start(), expr, f"index of {m.group(1)} at {os.path.relpath(files[k][0], root)}:{line_of(t, m.start())}")
        # arguments
        pos = 0
        while True:
            t = files[k][1]
            m = call_pat.search(t, pos)
            if not m:
                break
            pos = m.end()
            fname = m.group(1)
            ls = t.rfind("\n", 0, m.start()) + 1
            prefix = t[ls:m.start()]
            cut = max(prefix.rfind(";"), prefix.rfind("{"), prefix.rfind("}"))
            prefix = prefix[cut + 1:].strip()
            if prefix and TYPEISH.match(prefix) and prefix.split()[0] not in KEYWORDS | {"else", "case", "return"}:
                continue                      # a declaration, not a call
            close = match_paren(t, m.end() - 1)
            if close < 0:
                continue
            args = split_params(t, m.end() - 1, close)
            for i in sorted(profile_params[fname]):
                if i < len(args):
                    a0, a1 = args[i]
                    where_arg = f"argument {i + 1} of {fname} at {os.path.relpath(files[k][0], root)}:{line_of(t, m.start())}"
                    # an explicit byte cast on the way into a ProfileID parameter cuts the number off: widen the cast
                    cast = re.match(r"(\s*)\(\s*UINT8\s*\)", t[a0:a1])
                    if cast:
                        replace_at(k, a0 + len(cast.group(1)), cast.group(0)[len(cast.group(1)):], "(ProfileID)", f"byte cast: {where_arg}")
                        pos = m.start()      # positions moved; look at this call again
                        break
                    consider(k, m.start(), t[a0:a1], where_arg)
        # loops over all profiles
        pos = 0
        while True:
            t = files[k][1]
            m = re.compile(r"for\s*\(\s*UINT8(\s+([A-Za-z_]\w*)\s*=[^;]*;[^;]*\b\2\s*<=?\s*NUM_PROFILES)").search(t, pos)
            if not m:
                break
            pos = m.end()
            replace_at(k, m.start() + m.group(0).index("UINT8"), "UINT8", "ProfileID", f"loop counter {m.group(2)} over all profiles")

if not dry:
    for key, (p, text, changed) in files.items():
        if changed:
            io.open(p, "w", encoding="latin-1", newline="").write(text)

uniq = collections.OrderedDict()
for e in edits:
    uniq.setdefault((e[0], e[1], e[2].split(":")[0]), e)
print(f"{len(todo)} warnings; {len(uniq)} declarations retyped in {len({e[0] for e in edits})} files; {len(manual)} left for manual work{' (dry run)' if dry else ''}")
print("--- retyped")
for (f, l, what) in uniq:
    print(f"  {f}:{l}  {what}")
if fields:
    print("--- struct fields retyped (check save and file layouts before ProfileID grows)")
    for f, l, n in fields:
        print(f"  {f}:{l}  {n}")
print("--- manual")
for p, l, why in manual:
    print(f"  {os.path.relpath(p, root) if os.path.isabs(p) else p}:{l}  {why}")
