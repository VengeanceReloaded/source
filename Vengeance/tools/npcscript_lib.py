"""Read every character script (NPCData/*.npc) the game would load, through all data layers. Read only.

Used by npcscript_audit.py (scripts against the code: facts, actions, quests, triggers; add --stock for plain
1.13's scripts, to tell 1.13's own loose ends from V:R's), npcscript_moved.py (1.13 code that names a character,
reached from a V:R character's script) and npcscript_lines.py (texts and recordings of the lines; add --old for
the old V:R install). The layers below are lowest first; the folder that holds them is
taken from the environment variable VR_ROOT, else from where this checkout lies.
"""
import os, re, struct

# the folder that holds gamedir, gamedir-vr, upstream and stock-test side by side
ROOT = os.environ.get('VR_ROOT') or os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
VR = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))

LAYERS = [
    ('vanilla', ROOT + '/gamedir/Data'),
    ('1.13 Base', ROOT + '/upstream/gamedir/Base'),
    ('1.13', ROOT + '/upstream/gamedir/Data-1.13'),
    ('V:R', ROOT + '/gamedir-vr/Data-Vengeance'),
    ('V:R maps', ROOT + '/gamedir-vr/Data-Maps-Tiles'),
    ('V:R AIM', ROOT + '/gamedir-vr/Data-AIMv53'),
    ('V:R UI', ROOT + '/gamedir-vr/Data-UI'),
    ('Fixes', ROOT + '/stock-test/Fixes'),
]
NO16 = 0xFFFF


def slf_files(path):
    b = open(path, 'rb').read()
    lib_path = b[256:512].split(b'\0')[0].decode('latin-1')
    n = struct.unpack_from('<i', b, 512)[0]
    base = len(b) - n * 280
    for i in range(n):
        e = b[base + i * 280: base + (i + 1) * 280]
        name = e[:256].split(b'\0')[0].decode('latin-1')
        off, length = struct.unpack_from('<II', e, 256)
        if name and e[264] == 0:
            yield (lib_path + name).replace('\\', '/'), b[off:off + length]


def stack_files(folder, ext):
    """lowercased file name -> (layer, bytes) of the copy that wins"""
    out = {}
    for label, root in LAYERS:
        if label == 'vanilla':
            for f in os.listdir(root):
                if f.lower().endswith('.slf'):
                    for name, data in slf_files(os.path.join(root, f)):
                        d, base = os.path.split(name)
                        if d.lower() == folder.lower() and base.lower().endswith(ext):
                            out[base.lower()] = (label, data)
        d = root
        for part in folder.split('/'):      # the folder's spelling differs from layer to layer
            found = None
            if d:
                for cand in os.listdir(d):
                    if cand.lower() == part.lower() and os.path.isdir(os.path.join(d, cand)):
                        found = os.path.join(d, cand)
            d = found
        if d:
            for f in os.listdir(d):
                if f.lower().endswith(ext):
                    out[f.lower()] = (label, open(os.path.join(d, f), 'rb').read())
    return out


def records(data):
    if data[:4] == b'B113':
        size, body, new = 40, data[4:], True
    else:
        size, body, new = 32, data, False
    out = []
    for i in range(min(50, len(body) // size)):
        r = body[i * size:(i + 1) * size]
        (flags, item, ftrue, ffalse, quest, first, last, approach, opinion, quote, nquotes,
         startq, endq, trig, trigrec, trighigh, setfact, gift) = struct.unpack_from('<HhHHBBBBBBBBBBBBHH', r, 0)
        if new:
            unused, action, reqgrid, goto = struct.unpack_from('<Hhii', r, 24)
            marker = unused
        else:
            goto, action = struct.unpack_from('<Hh', r, 24)
            marker = (r[29] << 8) | r[28] if r[29] == 0x56 else 0
            reqgrid = None
        rec = dict(i=i, flags=flags, item=item, ftrue=ftrue, ffalse=ffalse, quest=quest, first=first, last=last,
                   approach=approach, opinion=opinion, quote=quote, nquotes=nquotes, startq=startq, endq=endq,
                   trig=(trig | (trighigh << 8)) if not (trig == 255 and trighigh == 0) else None, trigrec=trigrec,
                   setfact=setfact, gift=gift, action=action, goto=goto, marker=marker, new=new)
        rec['empty'] = (ftrue == NO16 and ffalse == NO16 and quest == 255 and quote == 255 and startq == 255 and
                        endq == 255 and rec['trig'] is None and setfact == NO16 and action == 0 and approach == 0)
        out.append(rec)
    return out


def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', ' ', s, flags=re.S)
    return re.sub(r'//[^\n]*', '', s)


def enum_values(path, known=None):
    """every enumerator of every enum in a header -> number"""
    vals = dict(known or {})
    s = strip_comments(open(path, encoding='latin-1').read())
    for m in re.finditer(r'\benum\b[^{;]*\{(.*?)\}', s, flags=re.S):
        n = 0
        for part in m.group(1).split(','):
            part = part.strip()
            if not part or part.startswith('#'):
                part = re.sub(r'#\w+[^\n]*', '', part).strip()
                if not part:
                    continue
            part = re.sub(r'#\w+[^\n]*\n', '', part).strip()
            mm = re.match(r'(\w+)\s*(?:=\s*(.+))?$', part, flags=re.S)
            if not mm:
                continue
            name, expr = mm.group(1), mm.group(2)
            if expr is not None:
                expr = expr.strip()
                try:
                    n = int(eval(re.sub(r'\b[A-Za-z_]\w*\b', lambda x: str(vals[x.group(0)]), expr)))
                except Exception:
                    continue
            vals[name] = n
            n += 1
    return vals
