"""For each character script of V:R's: do the quotes its records say have a text and a recording, and do the items exist."""
import collections, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import npcscript_lib as L
sys.stdout.reconfigure(encoding='utf-8')


def names_in(folder):
    out = set()
    for label, root in L.LAYERS:
        if label == 'vanilla':
            for f in os.listdir(root):
                if f.lower().endswith('.slf'):
                    b = open(os.path.join(root, f), 'rb')
                    head = b.read(532)
                    lib = head[256:512].split(b'\0')[0].decode('latin-1').replace('\\', '/').strip('/').lower()
                    if lib != folder.lower():
                        continue
                    n = struct.unpack_from('<i', head, 512)[0]
                    b.seek(-n * 280, 2)
                    tab = b.read()
                    for i in range(n):
                        e = tab[i * 280:(i + 1) * 280]
                        if e[264] == 0:
                            out.add(e[:256].split(b'\0')[0].decode('latin-1').lower())
        for cand in os.listdir(root):
            if cand.lower() == folder.lower() and os.path.isdir(os.path.join(root, cand)):
                out |= {x.lower() for x in os.listdir(os.path.join(root, cand))}
    return out


if '--old' in sys.argv:
    L.LAYERS = [('vanilla', 'C:/Vengeance/gamedir/Data'), ('old 1.13', 'C:/Vengeance/gamedir/Data-1.13'), ('V:R', 'C:/Vengeance/gamedir/Data-Vengeance'), ('V:R', 'C:/Vengeance/gamedir/Data-PCM')]
speech = {os.path.splitext(x)[0] for x in names_in('NPC_Speech')}
edt = L.stack_files('NPCData', '.edt')
items = set()
x = L.stack_files('TableData/Items', '.xml').get('items.xml')
if x:
    items = {int(v) for v in re.findall(r'<uiIndex>(\d+)<', x[1].decode('utf-8', 'replace'))}
print('speech files known:', len(speech), ' items:', len(items))
names = {}
x = list(L.stack_files('TableData', 'mercprofiles.xml').values())[0][1].decode('utf-8', 'replace')
for m in re.finditer(r'<PROFILE>(.*?)</PROFILE>', x, flags=re.S):
    i = re.search(r'<uiIndex>(\d+)<', m.group(1)); n = re.search(r'<zNickname>([^<]*)<', m.group(1))
    if i:
        names[int(i.group(1))] = n.group(1) if n else ''

files = L.stack_files('NPCData', '.npc')
for name in sorted(files):
    key = name[:-4]
    layer, data = files[name]
    if layer not in ('V:R', 'Fixes') or not key.isdigit() or key == '000' or 200 < int(key) < 206:
        continue
    text = edt.get(key + '.edt')
    nrec = len(text[1]) // 480 if text else 0
    no_text, no_voice, bad_items = [], [], []
    for r in L.records(data):
        if all(r[k] == 0 for k in ('ftrue', 'ffalse', 'quest', 'quote', 'approach', 'setfact', 'action')):
            continue
        if r['quote'] != 255:
            for q in range(r['quote'], r['quote'] + max(1, r['nquotes'])):
                has = q < nrec and any(text[1][q * 480:q * 480 + 4])
                if not has:
                    no_text.append(q)
                if '%03d_%03d' % (int(key), q) not in speech:
                    no_voice.append(q)
        for k in ('gift', 'item'):
            v = r[k]
            if k == 'item' and v < 0:
                continue
            if v and v < 60000 and v not in items:
                bad_items.append((r['i'], k, v))
    if no_text or no_voice or bad_items:
        print('%s %-10s [%s]%s%s%s' % (key, names.get(int(key), '?'), layer,
              '  no text: %s' % sorted(set(no_text)) if no_text else '',
              '  no recording: %s' % sorted(set(no_voice)) if no_voice else '',
              '  unknown items: %s' % bad_items if bad_items else ''))
