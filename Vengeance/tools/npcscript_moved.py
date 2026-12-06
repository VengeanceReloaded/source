"""For V:R's own characters (500 and up, and the six merged ones): which of 1.13's actions and worked-out facts their
scripts use. Those are the places where 1.13's code may name another character."""
import collections, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import npcscript_lib as L
sys.stdout.reconfigure(encoding='utf-8')
VR = 'C:/Vengeance/vr'
E = {}
for h in ('Strategic/Quests.h', 'Tactical/interface Dialogue.h', 'Tactical/Soldier Profile.h', 'Vengeance/VRStoryNumbers.h', 'Vengeance/VRProfiles.h'):
    E = L.enum_values(os.path.join(VR, h), E)
FACT = {v: k for k, v in E.items() if k.startswith(('FACT_', 'VR_FACT_'))}
ACT = {v: k for k, v in E.items() if k.startswith(('NPC_ACTION_', 'VR_NPC_ACTION_'))}
PROF = {}
for k, v in E.items():
    if k.isupper() and not k.startswith(('FACT_', 'NPC_ACTION_', 'VR_', 'QUEST_', 'HISTORY', 'NUM_')) and v < 255:
        PROF.setdefault(k, v)

# facts worked out in CheckFact: the case labels, and the body of each case
q = L.strip_comments(open(os.path.join(VR, 'Strategic/Quests.cpp'), encoding='latin-1').read())
start = q.index('BOOLEAN CheckFact(')
body = q[start:q.index('\nvoid StartQuest', start)]
cases = {}
parts = re.split(r'\n\s*case\s+(\w+)\s*:', body)
pending = []
for i in range(1, len(parts), 2):
    pending.append(parts[i])
    code = parts[i + 1]
    if code.strip():
        for n in pending:
            cases[n] = code
        pending = []
d = L.strip_comments(open(os.path.join(VR, 'Tactical/Interface Dialogue.cpp'), encoding='latin-1').read())
acases = {}
parts = re.split(r'\n\s*case\s+(NPC_ACTION_\w+)\s*:', d)
pending = []
for i in range(1, len(parts), 2):
    pending.append(parts[i])
    code = parts[i + 1]
    if code.strip():
        for n in pending:
            acases.setdefault(n, code[:code.find('\n\t\t\tcase ') if '\n\t\t\tcase ' in code else None])
        pending = []


def profiles_in(code):
    return sorted({w for w in re.findall(r'\b[A-Z][A-Z_0-9]+\b', code) if w in PROF})


names = {}
x = list(L.stack_files('TableData', 'mercprofiles.xml').values())[0][1].decode('utf-8', 'replace')
for m in re.finditer(r'<PROFILE>(.*?)</PROFILE>', x, flags=re.S):
    i = re.search(r'<uiIndex>(\d+)<', m.group(1)); n = re.search(r'<zNickname>([^<]*)<', m.group(1))
    if i:
        names[int(i.group(1))] = n.group(1) if n else ''

MERGED = {68, 50, 90, 103, 73, 114}
files = L.stack_files('NPCData', '.npc')
for name in sorted(files):
    key = name[:-4]
    layer, data = files[name]
    if not key.isdigit() or layer not in ('V:R', 'Fixes'):
        continue
    p = int(key)
    if not (p >= 500 or p in MERGED):
        continue
    acts, facts = collections.defaultdict(list), collections.defaultdict(list)
    for r in L.records(data):
        if all(r[k] == 0 for k in ('ftrue', 'ffalse', 'quest', 'quote', 'approach', 'setfact', 'action')):
            continue
        a = abs(r['action'])
        if 0 < a < 500 and r['action'] > -500:
            acts[a].append(r['i'])
        for k in ('ftrue', 'ffalse'):
            if r[k] != 0xFFFF and r[k] < 500:
                facts[r[k]].append(r['i'])
    out = []
    for a in sorted(acts):
        n = ACT.get(a, '?')
        pr = profiles_in(acases.get(n, ''))
        if pr:
            out.append('   action %d %s (rec %s): code names %s' % (a, n, ','.join(map(str, acts[a])), ', '.join(pr)))
    for f in sorted(facts):
        n = FACT.get(f, '?')
        if n in cases:
            pr = profiles_in(cases[n])
            if pr:
                out.append('   fact %d %s (rec %s): worked out from %s' % (f, n, ','.join(map(str, facts[f])), ', '.join(pr)))
    if out:
        print('%s %s [%s]' % (key, names.get(p, '?'), layer))
        print('\n'.join(out))
