"""Checks V:R's mini events script (gamedir-vr Data-Vengeance/Scripts/MiniEvents.lua) against V:R's data and code.

usage: python mini_events_check.py [script] [--lua <lua.exe>] [--rounds n]

Read only. Checks:
- the towns in the script are V:R's, by number and name (Cities.xml, the copy the game reads);
- assignments, skills and stats have the numbers of the code (Assignments.h, soldier profile type.h, MiniEvents.cpp);
- every game function the script calls is registered in MiniEvents.cpp;
- the sectors mercs and militia are put in (names printed);
- no word of 1.13's Arulco that does not fit V:R.
With --lua (an interpreter built from ext/lua-5.1.5) it also plays all events in a pretend game: mini_events_sim.lua.
Exits with 1 if there is a fault.
"""
import argparse, os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
VR = os.path.dirname(os.path.dirname(HERE))
ROOT = os.path.dirname(VR)
# the game's layers, the last one wins
LAYERS = [ROOT + '/upstream/gamedir/Base', ROOT + '/upstream/gamedir/Data-1.13', ROOT + '/gamedir-vr/Data-Vengeance',
          ROOT + '/gamedir-vr/Data-Maps-Tiles', ROOT + '/gamedir-vr/Data-AIMv53', ROOT + '/gamedir-vr/Data-UI', ROOT + '/stock-test/Fixes']
# name in the script -> town name in the data
TOWN_NAMES = {'SANMONA': 'San Mona', 'PALACIO': 'Palacio Island'}
WRONG_WORDS = ['rebel', 'Meduna', 'Cambria', 'Grumm', 'Balime', 'Chitzena', 'Skyrider', 'Miguel', 'Arulcan army',
               'double', 'Tracona', 'Hale', 'theirself']


def resolve(name):
    found = None
    for layer in LAYERS:
        if os.path.exists(os.path.join(layer, name)):
            found = os.path.join(layer, name)
    return found


def read(path):
    return open(path, encoding='utf-8-sig', errors='replace').read()


def lua_enum(text, name):
    body = re.search(r'local %s =\s*\{(.*?)\n\}' % name, text, re.S)[1]
    return {m[1]: int(m[2]) for m in re.finditer(r'^\s*(\w+)\s*=\s*(\d+)', body, re.M)}


def c_enum(text, first, last):
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    body = text[re.search(r'\b%s\b' % first, text).start():]
    body = body[:re.search(r'\b%s\b' % last, body).end()]
    names, value = {}, -1
    for part in body.split(','):
        m = re.match(r'\s*(\w+)\s*(?:=\s*(-?\d+))?\s*$', part)
        if m:
            value = int(m[2]) if m[2] else value + 1
            names[m[1]] = value
    return names


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('script', nargs='?', default=resolve('Scripts/MiniEvents.lua'))
    ap.add_argument('--lua')
    ap.add_argument('--rounds', default='300')
    a = ap.parse_args()
    faults = []
    text = read(a.script)
    print('script:', a.script)

    cities_path = resolve('TableData/Map/Cities.xml')
    cities = read(cities_path)
    towns = {int(re.search(r'<uiIndex>(\d+)', m)[1]): re.search(r'<townName>(.*?)<', m)[1]
             for m in re.findall(r'<CITY>.*?</CITY>', cities, re.S)}
    print('towns from:', cities_path)
    for name, number in lua_enum(text, 'TOWNS').items():
        if number == 0:
            continue
        want = TOWN_NAMES.get(name, name.capitalize())
        if towns.get(number) != want:
            faults.append('town %s = %d, the data has %r there' % (name, number, towns.get(number)))
    table = [[int(v) for v in row.split()] for row in re.findall(r'<CITY_TABLE_ROW row="\d+">([\d\s]+)<', cities)]

    code = c_enum(read(VR + '/Strategic/Assignments.h'), 'SQUAD_1', 'NUM_ASSIGNMENTS')
    for name, number in lua_enum(text, 'ASSIGNMENTS').items():
        if code.get(name) != number:
            faults.append('assignment %s = %d, the code has %s' % (name, number, code.get(name)))
    mini = read(VR + '/Strategic/MiniEvents.cpp')
    skills = c_enum(mini, 'SKILL_START', 'SKILL_END')
    traits = c_enum(read(VR + '/Tactical/soldier profile type.h'), 'AUTO_WEAPONS_NT', 'NUM_SKILLTRAITS_NT')
    for name, number in lua_enum(text, 'SKILLS').items():
        # V:R's own two are known to the script only; the traits start at 1
        number_in_code = skills.get('SKILL_' + name, traits.get(name + '_NT', -2) + 1)
        if number_in_code != number:
            faults.append('skill %s = %d, the code has %s' % (name, number, number_in_code))
    if len(traits) - 1 != max(lua_enum(text, 'SKILLS').values()):
        faults.append('the code has %d traits, the script ends at %d' % (len(traits) - 1, max(lua_enum(text, 'SKILLS').values())))
    stats = c_enum(mini, 'STAT_START', 'STAT_MAX')
    for name, number in lua_enum(text, 'STATS').items():
        if stats.get('STAT_' + name) != number:
            faults.append('stat %s = %d, the code has %s' % (name, number, stats.get('STAT_' + name)))

    body = text[text.index('-- enums follow'):]
    body = re.sub(r'--\[\[.*?\]\]', '', body, flags=re.S)
    plain = re.sub(r'--[^\n]*', '', body)
    registered = set(re.findall(r'lua_register\(gLS\(\), "(\w+)"', mini))
    for name in sorted(set(re.findall(r'\b(C[A-Z][A-Za-z]+)\(', plain)) - registered):
        faults.append('the code registers no function ' + name)
    for kind in ('TOWNS', 'SKILLS', 'STATS', 'ASSIGNMENTS'):
        for name in sorted(set(re.findall(r'\b%s\.(\w+)' % kind, plain)) - set(lua_enum(text, kind))):
            faults.append('%s.%s is not in the list' % (kind, name))

    names = read(resolve('TableData/Map/SectorNames.xml'))
    spots = set(re.findall(r'CSetMercCoordinates\(\w+, (\d+), (\d+), 0\)', plain)) | \
        set(re.findall(r'CCreateMilitia\([^()]*, (\d+), (\d+)\)', plain))
    for x, y in sorted(spots):
        grid = chr(64 + int(y)) + x
        m = re.search(r'<SectorGrid>%s</SectorGrid>.*?<szExploredName>(.*?)<' % grid, names, re.S)
        print('sector %s: %s, town %s' % (grid, m and m[1], towns.get(table[int(y)][int(x)])))

    for n, line in enumerate(plain.split('\n'), 1):
        for word in WRONG_WORDS:
            if word.lower() in line.lower():
                faults.append('word %r: %s' % (word, line.strip()[:110]))

    if a.lua:
        with tempfile.TemporaryDirectory() as tmp:
            run = os.path.join(tmp, 'run.lua')
            with open(run, 'w') as f:
                f.write('TOWNMAP = {%s}\n' % ','.join('[%d]={%s}' % (y, ','.join('[%d]=%d' % p for p in enumerate(r)))
                                                     for y, r in enumerate(table)))
                f.write('arg = { %r, %r }\ndofile(%r)\n' % (a.script.replace('\\', '/'), a.rounds,
                                                           os.path.join(HERE, 'mini_events_sim.lua').replace('\\', '/')))
            p = subprocess.run([a.lua, run], capture_output=True, text=True)
            print(p.stdout.strip())
            if p.returncode:
                faults.append('the pretend game: see above' + p.stderr)

    print('%d faults' % len(faults))
    for f in faults:
        print('FAULT', f)
    return 1 if faults else 0


sys.exit(main())
