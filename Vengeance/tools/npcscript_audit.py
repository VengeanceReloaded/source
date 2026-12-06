"""Every character script the game loads, checked against the code: facts, actions, quests, triggers. Read only."""
import collections, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import npcscript_lib as L
sys.stdout.reconfigure(encoding='utf-8')

VR = 'C:/Vengeance/vr'
STOCK = '--stock' in sys.argv
if STOCK:
    L.LAYERS = L.LAYERS[:3]
ENUMS = {}
for h in ('Strategic/Quests.h', 'Tactical/interface Dialogue.h', 'Tactical/soldier profile type.h', 'Tactical/Soldier Profile.h', 'TacticalAI/NPC.h',
          'Vengeance/VRStoryNumbers.h', 'Vengeance/VRProfiles.h'):
    ENUMS = L.enum_values(os.path.join(VR, h), ENUMS)
# plain #defines of numbers too
for h in ('Vengeance/VRProfiles.h', 'Vengeance/VRStoryNumbers.h', 'Tactical/soldier profile type.h'):
    for m in re.finditer(r'#define\s+(\w+)\s+\(?\s*(\d+)\s*\)?\s*(?://.*)?$', open(os.path.join(VR, h), encoding='latin-1').read(), flags=re.M):
        ENUMS.setdefault(m.group(1), int(m.group(2)))
FACT_NAME = {v: k for k, v in ENUMS.items() if k.startswith(('FACT_', 'VR_FACT_'))}
ACT_NAME = {v: k for k, v in ENUMS.items() if k.startswith(('NPC_ACTION_', 'VR_NPC_ACTION_'))}
QUEST_NAME = {v: k for k, v in ENUMS.items() if k.startswith(('QUEST_', 'VR_QUEST_'))}


def val(tok, tables=None):
    tok = tok.strip()
    if re.fullmatch(r'\d+', tok):
        return int(tok)
    if tok in ENUMS:
        return ENUMS[tok]
    if tables and '.' in tok:
        t, k = tok.split('.', 1)
        return tables.get(t, {}).get(k)
    return None


# ---- the C++ code
fact_set, fact_case, fact_read = collections.defaultdict(set), collections.defaultdict(set), collections.defaultdict(set)
act_code = collections.defaultdict(set)
trig_code = collections.defaultdict(set)       # (profile or None, record) -> where
for d, dirs, fs in os.walk(VR):
    dirs[:] = [x for x in dirs if x.lower() not in ('.git', 'build', 'gamedir', 'docs', 'tools', 'ext', 'lua')]
    for f in fs:
        if not f.lower().endswith(('.cpp', '.h', '.inl')):
            continue
        p = os.path.join(d, f)
        s = L.strip_comments(open(p, encoding='latin-1').read())
        rel = os.path.relpath(p, VR).replace('\\', '/')
        for m in re.finditer(r'\b(SetFactTrue|SetFactFalse|SetFact)\s*\(\s*([\w]+)', s):
            v = val(m.group(2))
            if v is not None:
                fact_set[v].add(rel)
        for m in re.finditer(r'gubFact\s*\[\s*(\w+)\s*\]\s*(=(?!=)|\+\+|--|\+=|-=)', s):
            v = val(m.group(1))
            if v is not None:
                fact_set[v].add(rel)
        for m in re.finditer(r'\bcase\s+(\w+)\s*:', s):
            n = m.group(1)
            if n.startswith(('FACT_', 'VR_FACT_')):
                fact_case[ENUMS[n]].add(rel) if n in ENUMS else None
            if n.startswith(('NPC_ACTION_', 'VR_NPC_ACTION_')) and n in ENUMS:
                act_code[ENUMS[n]].add(rel)
        for m in re.finditer(r'(?:==|!=)\s*(V?R?_?NPC_ACTION_\w+)', s):
            if m.group(1) in ENUMS:
                act_code[ENUMS[m.group(1)]].add(rel)
        for m in re.finditer(r'\b(?:CheckFact|gubFact\s*\[)\s*\(?\s*(\w+)', s):
            v = val(m.group(1))
            if v is not None:
                fact_read[v].add(rel)
        for m in re.finditer(r'\bTriggerNPCRecord(?:Immediately)?\s*\(\s*([^,()]+(?:\([^()]*\))?[^,()]*),\s*([\w]+)', s):
            trig_code[(val(m.group(1)), val(m.group(2)))].add(rel)

# ---- the Lua scripts
lua = L.stack_files('Scripts', '.lua')
lua_tables_all = collections.defaultdict(dict)
lua_mismatch = []
lua_fact_set, lua_fact_read, lua_trig, lua_act = collections.defaultdict(set), collections.defaultdict(set), collections.defaultdict(set), collections.defaultdict(set)
parsed = {}
for name, (layer, data) in lua.items():
    s = data.decode('latin-1')
    s = re.sub(r'--\[\[.*?\]\]', ' ', s, flags=re.S)
    s = re.sub(r'--[^\n]*', '', s)
    tables = collections.defaultdict(dict)
    for m in re.finditer(r'^\s*(?:local\s+)?(\w+)\s*=\s*\{(.*?)\}', s, flags=re.S | re.M):
        for k, v in re.findall(r'(\w+)\s*=\s*(-?\d+)\b', m.group(2)):
            tables[m.group(1)][k] = int(v)
            lua_tables_all[m.group(1)][k] = int(v)
            if k in ENUMS and ENUMS[k] != int(v) and k.startswith(('FACT_', 'VR_', 'QUEST_', 'NPC_ACTION_')):
                lua_mismatch.append((name, m.group(1), k, int(v), ENUMS[k]))
    parsed[name] = (s, tables)
for name, (s, tables) in parsed.items():
    def lv(tok):
        v = val(tok, tables)
        if v is None:
            v = val(tok, lua_tables_all)
        return v
    for m in re.finditer(r'\b(SetFactTrue|SetFactFalse|SetFact)\s*\(\s*([\w.]+)', s):
        v = lv(m.group(2))
        if v is not None:
            lua_fact_set[v].add(name)
    for m in re.finditer(r'\bCheckFact\s*\(\s*([\w.]+)', s):
        v = lv(m.group(1))
        if v is not None:
            lua_fact_read[v].add(name)
    for m in re.finditer(r'\bTriggerNPCRecord(?:Immediately)?\s*\(\s*([\w.]+)\s*,\s*([\w.]+)', s):
        lua_trig[(lv(m.group(1)), lv(m.group(2)))].add(name)
    for m in re.finditer(r'\b(?:usActionCode|ActionCode|usAction)\s*==\s*([\w.]+)', s):
        v = lv(m.group(1))
        if v is not None:
            lua_act[v].add(name)

# ---- profile names
names = {}
prof = L.stack_files('TableData', 'mercprofiles.xml')
if prof:
    x = list(prof.values())[0][1].decode('utf-8', 'replace')
    for m in re.finditer(r'<PROFILE>(.*?)</PROFILE>', x, flags=re.S):
        i = re.search(r'<uiIndex>(\d+)<', m.group(1))
        n = re.search(r'<zNickname>([^<]*)<', m.group(1))
        if i:
            names[int(i.group(1))] = n.group(1) if n else ''

# ---- the scripts
files = L.stack_files('NPCData', '.npc')
scripts = {}
for name, (layer, data) in files.items():
    scripts[name[:-4]] = (layer, L.records(data))


def who(key):
    if key.isdigit():
        return '%s %s [%s]' % (key, names.get(int(key), '?'), scripts[key][0] if key in scripts else '-')
    return key


fact_script_set = collections.defaultdict(set)
fact_cond = collections.defaultdict(list)
act_use = collections.defaultdict(list)
quest_use = collections.defaultdict(list)
script_trig = collections.defaultdict(list)
face_use = collections.defaultdict(list)
for key, (layer, recs) in scripts.items():
    for r in recs:
        if r['empty'] or all(r[k] == 0 for k in ('ftrue', 'ffalse', 'quest', 'quote', 'approach', 'setfact', 'action', 'startq', 'endq')):
            r['empty'] = True
            continue
        if r['setfact'] != 0xFFFF:
            fact_script_set[r['setfact']].add(key)
        for k in ('ftrue', 'ffalse'):
            if r[k] != 0xFFFF:
                fact_cond[r[k]].append((key, r['i'], k))
        if r['action'] <= -500:
            face_use[-r['action'] - 500].append((key, r['i']))
        elif r['action']:
            act_use[abs(r['action'])].append((key, r['i']))
            if r['action'] < 0 and -r['action'] >= 500:
                print('NEGATIVE ACTION', key, r)
        for k in ('startq', 'endq'):
            if r[k] != 255:
                quest_use[r[k]].append((key, r['i'], k))
        if r['quest'] != 255:
            if r['marker'] >> 8 == 0x56:
                quest_use[r['quest']].append((key, r['i'], 'needs'))
            else:
                quest_use[r['quest'] % 100 if r['quest'] < 200 else r['quest'] - 200].append((key, r['i'], 'needs'))
        if r['trig'] is not None:
            script_trig[(r['trig'], r['trigrec'])].append((key, r['i']))

ours = {k for k, (layer, _) in scripts.items() if layer in ('V:R', 'Fixes')}
print('scripts read: %d (%d from V:R or the conversion)' % (len(scripts), len(ours)))

print('\n== A. facts a record waits for that nothing sets and the code does not work out')
for f in sorted(fact_cond):
    if f in fact_script_set or f in fact_set or f in fact_case or f in lua_fact_set:
        continue
    uses = fact_cond[f]
    print('  fact %d %s: %s' % (f, FACT_NAME.get(f, '(no name)'), ', '.join('%s rec %d %s' % (who(k), i, 'true' if c == 'ftrue' else 'false') for k, i, c in uses[:12]) + (' ...' if len(uses) > 12 else '')))

print('\n== B. facts scripts set that nothing reads')
for f in sorted(fact_script_set):
    if f in fact_cond or f in fact_read or f in fact_case or f in lua_fact_read:
        continue
    print('  fact %d %s: set by %s' % (f, FACT_NAME.get(f, '(no name)'), ', '.join(who(k) for k in sorted(fact_script_set[f]))))

print('\n== C. actions with no code')
for a in sorted(act_use):
    if a in act_code or a in lua_act:
        continue
    uses = act_use[a]
    print('  action %d %s: %s' % (a, ACT_NAME.get(a, '(no name)'), ', '.join('%s rec %d' % (who(k), i) for k, i in uses[:12])))

print('\n== D. quests named in scripts')
for q in sorted(quest_use):
    known = q in QUEST_NAME
    if known and q < 30:
        continue
    print('  quest %d %s: %s' % (q, QUEST_NAME.get(q, '(NO NAME IN CODE)'), ', '.join('%s rec %d %s' % (who(k), i, c) for k, i, c in quest_use[q][:14])))

print('\n== E. triggers to a script or record that is not there')
for (p, rec), uses in sorted(script_trig.items()):
    key = '%03d' % p
    if p in (0, 1):
        continue
    tgt = scripts.get(key)
    if tgt is None:
        print('  %s rec %d: no script  <- %s' % (who(key), rec, ', '.join('%s rec %d' % (who(k), i) for k, i in uses)))
    elif rec >= len(tgt[1]) or tgt[1][rec]['empty']:
        print('  %s rec %d: empty record  <- %s' % (who(key), rec, ', '.join('%s rec %d' % (who(k), i) for k, i in uses)))

print('\n== F. records of V:R scripts that wait for a trigger nobody sends (approach 10)')
any_rec_code = {rec for (p, rec) in list(trig_code) + list(lua_trig) if p is None}
for key in sorted(ours):
    if not key.isdigit():
        continue
    p = int(key)
    lost = []
    for r in scripts[key][1]:
        if r['empty'] or r['approach'] != 10:
            continue
        i = r['i']
        if (p, i) in script_trig or (p, i) in trig_code or (p, i) in lua_trig:
            continue
        lost.append('%d%s' % (i, '*' if i in any_rec_code else ''))
    if lost:
        print('  %s: records %s' % (who(key), ', '.join(lost)))
print('  (* = some code triggers a record of that number for a profile held in a variable)')

print('\n== G. Lua constants that differ from the code')
for row in lua_mismatch:
    print('  %s %s.%s = %d, code has %d' % row)

print()
print('== H. records that turn the speaker to face a character')
for p in sorted(face_use):
    print('  face %d %s: %s' % (p, names.get(p, 'nearest merc' if p == 0 else '?'), ', '.join('%s rec %d' % (who(k), i) for k, i in face_use[p][:10])))

print()
print('== I. code or Lua triggers a record of an old slot by name; the V:R character moved to slot + 500')
for src, table in (('code', trig_code), ('lua', lua_trig)):
    for (p, rec), where in sorted(table.items(), key=lambda x: (x[0][0] or 0, x[0][1] or 0)):
        if p is None or rec is None:
            continue
        key = '%03d' % (p + 500)
        if key not in scripts or rec >= len(scripts[key][1]) or scripts[key][1][rec]['empty']:
            continue
        has = (p + 500, rec) in trig_code or (p + 500, rec) in lua_trig or (p + 500, rec) in script_trig
        var = rec in any_rec_code
        print('  %s %d rec %d (%s) -> %s: %s%s' % (src, p, rec, ', '.join(sorted(where))[:70], who(key),
              'sent to the new number too' if has else 'NOT sent to the new number by name', ', a variable-profile trigger of that record exists' if var and not has else ''))
