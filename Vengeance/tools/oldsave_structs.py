"""Writes Vengeance/VROldSaveStructs.h: the structures of old V:R's saves (the 2014 build), and code that
copies each into today's structure of the same name, field by field.

Old V:R wrote many structures to its saves as raw bytes. Today's structures have the same fields in
another layout: soldier and profile numbers are wider, fields were added and removed. This program
copies the declarations from old V:R's source (environment variable VR_OLD_SOURCE, else ../source beside this checkout) into structures of
V:R's own (VROld<name>), with the old values of the constants that size their arrays, and writes for
each a function that copies every field both structures have, by name. The compiler then checks the
old structures against the sizes and offsets measured in the real old saves
(docs/old-saves/layout-*.md), by static_asserts written into the same file.

Pointers, fillers and the end-of-data markers are not copied. Fields only the old structure has are
named in a comment as dropped; fields only today's has keep what the structure starts with. Numbers
that changed meaning (soldier slots, profiles) are copied as they are and translated afterwards by
hand (VROldSave.cpp), never here.

    python oldsave_structs.py          writes ../VROldSaveStructs.h

Run it again when one of the structures named in SPECS below changes in today's source.
"""

import os
import re
import sys

NEW = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
OLD = os.environ.get('VR_OLD_SOURCE') or os.path.join(os.path.dirname(NEW), 'source')
OUT = os.path.join(NEW, 'Vengeance', 'VROldSaveStructs.h')

# Values of the old build's constants that size arrays in the structures below. Each was read from
# the old source; a constant missing here stops the program.
OLD_CONSTANTS = {
    'NUM_DAMAGABLE_STATS': None,      # filled from the old enum
    'MAX_FULLTILE_DIRECTIONS': 3,
    'NUM_SOLDIER_SHADES': 48,
    'NUM_SOLDIER_EFFECTSHADES': 2,
    'MAX_BURST_SPREAD_TARGETS': 6,
    'SOLDIER_COUNTER_MAX': 20,        # explicit in the old enum
    'SOLDIER_COOLDOWN_MAX': 20,
    'NUM_ASSIST_SLOTS': 1,            # only under JA2UB, which old V:R was not built with
    'MAXTEAMS': 11,
    'NUM_CIV_GROUPS': 255,            # the old enum ends at UNNAMED_CIV_GROUP_254
    'NUM_PANIC_TRIGGERS': 3,
    'NAME_LENGTH': 30,
    'NICKNAME_LENGTH': 10,
    'NUMBER_OF_OPINIONS': 255,
    'MAX_NUM_SOLDIERS': 246,
    'MAXPATROLGRIDS': 10,             # OLD_MAXPATROLGRIDS
    'MAX_MILITIA_LEVELS': 3,
    'PRISONER_MAX': 4,
    'NUM_BOXERS': 3,
    'MAX_NUMBER_OF_SAMS': 50,
    'MAX_NUMBER_OF_REFUEL_SITES': 2,
    'MAXPASSENGERS': 10,
    'NUMBER_OF_EXTERNAL_HIT_LOCATIONS_ON_VEHICLE': 6,
    'NUMBER_OF_INTERNAL_HIT_LOCATIONS_IN_VEHICLE': 7,
    'NUMBER_OF_SQUADS': 20,
    'NUMBER_OF_SOLDIERS_PER_SQUAD': 10,
}

# Types whose values are copied as they are. Anything else is not copied (named in a comment).
PRIMITIVES = {
    'UINT8', 'INT8', 'UINT16', 'INT16', 'UINT32', 'INT32', 'UINT64', 'INT64', 'FLOAT', 'DOUBLE', 'BOOLEAN',
    'CHAR8', 'CHAR16', 'BYTE', 'char', 'signed long', 'long', 'int', 'unsigned int', 'bool', 'float', 'double',
    'TIMECOUNTER', 'COLORVAL',
}

# Types that are copied byte for byte when old and new have the same size (checked by the compiler).
BYTEWISE = {'PaletteRepID'}

WIDTH = {'UINT8': 1, 'INT8': 1, 'BOOLEAN': 1, 'CHAR8': 1, 'BYTE': 1, 'char': 1, 'UINT16': 2, 'INT16': 2, 'CHAR16': 2}

# Today's types of numbers that changed meaning: copied through VROldSave.cpp's translation.
TRANSLATED = {'SoldierID': 'VROldSoldierSlot', 'ProfileID': 'VROldProfileNumber'}

# Typedefs of pointers: never copied.
POINTER_TYPES = {'PathStPtr'}

SKIP_NAMES = re.compile(r'^(ubFiller\d*|bFiller\d*|ubFiller.*|bReserved\d*|endOfPOD|ef\d|filler.*|ubPadding.*|bPadding.*)$')

# Who a character is: taken from today's data, except for an I.M.P. character's.
PROFILE_IDENTITY = (
    'zName', 'zNickname', 'ubFaceIndex', 'PANTS', 'VEST', 'SKIN', 'HAIR', 'bSex', 'ubBodyType', 'uiBodyTypeSubFlags', 'ubCivilianGroup',
    'usEyesX', 'usEyesY', 'usMouthX', 'usMouthY', 'uiEyeDelay', 'uiMouthDelay', 'uiBlinkFrequency', 'uiExpressionFrequency',
    'uiAttnSound', 'uiCurseSound', 'uiDieSound', 'uiGoodSound', 'uiGruntSound', 'uiGrunt2Sound', 'uiOkSound',
    'bNationality', 'bHatedNationality', 'bHatedNationalityCareLevel', 'bRace', 'bRacist', 'bSexist', 'bAppearance', 'bAppearanceCareLevel',
    'bRefinement', 'bRefinementCareLevel', 'bCharacterTrait', 'bDisability', 'bSkillTraits', 'bAttitude', 'bReputationTolerance', 'bDeathRate',
    'bArmourAttractiveness', 'bMainGunAttractiveness', 'bScientific', 'bVocalVolume', 'ubNeedForSleep', 'ubApproachMod', 'ubApproachVal',
    'usApproachFactor')

# name, old file, where the old declarations start and end, new file, where today's start and end,
# the old size, offsets (field: old offset) to check, extra C++ after the structure
SPECS = [
    dict(name='SOLDIERTYPE',
         old=r'Tactical\Soldier Control.h', old_start=r'^class SOLDIERTYPE\b', old_first=r'\bUINT8\s+ubID\s*;', old_end=r'\bendOfPOD\s*;',
         new=r'Tactical\Soldier Control.h', new_start=r'^class SOLDIERTYPE\b', new_first=r'\bubID\s*;', new_end=r'\bendOfPOD\s*;',
         size=1416, offsets={'ubOppNum': 53, 'ubAttackerID': 138, 'ubProfile': 813, 'bAssignment': 917,
                             'sSectorX': 920, 'ubFiller': 1392, 'usSoldierFlagMask2': 1412},
         target='SOLDIERTYPE'),
    dict(name='TacticalTeamType',
         old=r'Tactical\Overhead.h', old_typedef='TacticalTeamType',
         new=r'Tactical\Overhead.h', new_typedef='TacticalTeamType',
         size=16, offsets={'RadarColor': 4}, target=None),
    dict(name='TacticalStatusType',
         old=r'Tactical\Overhead.h', old_typedef='TacticalStatusType',
         new=r'Tactical\Overhead.h', new_typedef='TacticalStatusType',
         size=664, offsets={'fCivGroupHostile': 223, 'ubEnemySightingOnTheirTurnEnemyID': 489, 'ubLastQuoteProfileNUm': 590,
                            'bNumFoughtInBattle': 613, 'ubLastRequesterSurgeryTargetID': 660},
         soldier_fields=('ubEngagedInConvFromActionMercID', 'ubEnemyKilledOnAttack', 'ubEnemyKilledOnAttackKiller'),
         target='TacticalStatusType'),
    dict(name='STRUCT_AIData',
         old=r'Tactical\Soldier Control.h', old_typedef='STRUCT_AIData',
         new=r'Tactical\Soldier Control.h', new_typedef='STRUCT_AIData',
         size=624, offsets={'ubLastMercToRadio': 272, 'ubXRayedBy': 322, 'ubCaller': 359, 'ubInterruptCounter': 375},
         # sight lists and interrupt counters are by soldier slot: started empty, worked out again in the sector
         keep_new=('bOppList', 'ubInterruptCounter'),
         soldier_fields=('ubLastMercToRadio', 'ubXRayedBy', 'ubCaller'),
         target='STRUCT_AIData'),
    dict(name='SECTORINFO',
         old=r'Strategic\Campaign Types.h', old_typedef='SECTORINFO',
         new=r'Strategic\Campaign Types.h', new_typedef='SECTORINFO',
         size=116, offsets={'bLastKnownEnemies': 22, 'ubNumberOfCivsAtLevel': 43, 'uiTimeCurrentSectorWasLastLoaded': 52},
         target='SECTORINFO'),
    dict(name='UNDERGROUND_SECTORINFO',
         old=r'Strategic\Campaign Types.h', old_typedef='UNDERGROUND_SECTORINFO',
         new=r'Strategic\Campaign Types.h', new_typedef='UNDERGROUND_SECTORINFO',
         size=72, offsets={'ubNumElites': 7, 'uiTimeCurrentSectorWasLastLoaded': 16, 'ubNumBloodcats': 24},
         target='UNDERGROUND_SECTORINFO'),
    dict(name='ENEMYGROUP',
         old=r'Strategic\Strategic Movement.h', old_typedef='ENEMYGROUP',
         new=r'Strategic\Strategic Movement.h', new_typedef='ENEMYGROUP',
         size=29, offsets={'ubLeaderProfileID': 3},
         target='ENEMYGROUP'),
    dict(name='GROUP',
         old=r'Strategic\Strategic Movement.h', old_typedef='GROUP',
         new=r'Strategic\Strategic Movement.h', new_typedef='GROUP',
         size=84, offsets={'ubGroupID': 4, 'ubGroupSize': 5},
         target='GROUP'),
    dict(name='MEANWHILE_DEFINITION',
         old=r'Strategic\Meanwhile.h', old_typedef='MEANWHILE_DEFINITION',
         new=r'Strategic\Meanwhile.h', new_typedef='MEANWHILE_DEFINITION',
         size=8, offsets={}, target='MEANWHILE_DEFINITION'),
    dict(name='GENERAL_SAVE_INFO',
         old=r'SaveLoadGame.cpp', old_typedef='GENERAL_SAVE_INFO',
         new=r'Ja2\SaveLoadGame.cpp', new_typedef='GENERAL_SAVE_INFO',
         size=2252, offsets={'ubSMCurrentMercID': 602},
         # by profile, or holding profiles: done by hand (VROldSaveGeneral.h)
         keep_new=('HiddenNames', 'sDeadMercs', 'gCurrentMeanwhileDef'),
         soldier_fields=('usSelectedSoldier', 'sContractRehireSoldierID'),
         target='GENERAL_SAVE_INFO', template=True),
    dict(name='VEHICLETYPE',
         old=r'Tactical\Vehicles.h', old_typedef='VEHICLETYPE',
         new=r'Tactical\Vehicles.h', new_typedef='VEHICLETYPE',
         size=132, offsets={'ubVehicleType': 5, 'sSectorX': 6, 'ubDriver': 60, 'ubProfileID': 128},
         # a vehicle type is a profile number with its own meaning: done by hand (VROldSaveStrategic.cpp)
         keep_new=('ubVehicleType', 'ubProfileID'),
         target='VEHICLETYPE'),
    dict(name='MERCPROFILESTRUCT',
         old=r'Tactical\soldier profile type.h', old_start=r'^class MERCPROFILESTRUCT\b', old_first=r'\bzName\s*\[', old_end=r'\bendOfPOD\s*;',
         new=r'Tactical\soldier profile type.h', new_start=r'^class MERCPROFILESTRUCT\b', new_first=r'\bzName\s*\[', new_end=r'\bendOfPOD\s*;',
         size=840, offsets={'ubFaceIndex': 108, 'bEvolution': 232, 'bLearnToHate': 235, 'bBuddy': 358, 'bHated': 363,
                            'bLearnToLike': 494, 'bMercOpinion': 516, 'usStrategicInsertionData': 790, 'uiProfileChecksum': 816},
         # who the character is comes from today's data, what happened to him from the save (docs/old-saves.md)
         keep_new=PROFILE_IDENTITY + ('bMercOpinion', 'bBuddy', 'bHated', 'bLearnToLike', 'bLearnToHate', 'sSalary', 'uiWeeklySalary',
                                      'uiBiWeeklySalary', 'sMedicalDepositAmount', 'bMedicalDeposit', 'usOptionalGearCost'),
         # an I.M.P. character is the player's own: who he is stands only in the save
         identity=PROFILE_IDENTITY,
         target='MERCPROFILESTRUCT'),
]

# Today's headers of the target structures.
INCLUDES = ['Soldier Control.h', 'Overhead.h', 'soldier profile type.h', 'Campaign Types.h', 'Strategic Movement.h', 'Meanwhile.h', 'Vehicles.h']

# Old types inside old structures that are themselves old structures above.
OLD_SUBTYPES = {'TacticalTeamType': 'VROldTacticalTeamType', 'MEANWHILE_DEFINITION': 'VROldMEANWHILE_DEFINITION'}


def strip_comments(text):
    text = re.sub(r'//[^\n]*', '', text)
    return re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)


def typedef_region(path, name):
    """The member lines of `typedef struct { ... } name;` or `struct name { ... };`."""
    lines = open(path, encoding='latin-1').read().split('\n')
    end = next((k for k, l in enumerate(lines) if re.search(r'^\s*}\s*%s\s*;' % name, l)), None)
    if end is not None:
        start = next(k for k in range(end - 1, -1, -1) if '{' in lines[k] and re.search(r'\b(struct|typedef)\b', ' '.join(lines[max(0, k - 1):k + 1])))
        return lines[start + 1:end]
    start = next(k for k, l in enumerate(lines) if re.search(r'^\s*(struct|class)\s+%s\b(?!.*;)' % name, l))
    open_line = next(k for k in range(start, len(lines)) if '{' in lines[k])
    depth, k = 0, open_line
    while True:
        depth += lines[k].count('{') - lines[k].count('}')
        if depth == 0 and k > open_line:
            return lines[open_line + 1:k]
        k += 1


def spec_region(spec, side):
    root = OLD if side == 'old' else NEW
    path = os.path.join(root, spec[side])
    if spec.get(side + '_typedef'):
        return typedef_region(path, spec[side + '_typedef'])
    return region(path, spec[side + '_start'], spec[side + '_first'], spec[side + '_end'])


def region(path, start, first, end):
    lines = open(path, encoding='latin-1').read().split('\n')
    i = next(k for k, l in enumerate(lines) if re.search(start, l))
    j = next(k for k in range(i, len(lines)) if re.search(first, lines[k]))
    e = next(k for k in range(j, len(lines)) if re.search(end, lines[k]))
    return lines[j:e]


def preprocess(lines, defined=()):
    """Drops lines inside #ifdef/#if blocks of symbols that are not defined (JA2UB and the like)."""
    out, stack = [], []
    for l in lines:
        s = l.strip()
        m = re.match(r'#\s*(ifdef|ifndef|if|else|endif|elif)\b\s*(\w*)', s)
        if m:
            kind, sym = m.group(1), m.group(2)
            if kind == 'ifdef':
                stack.append(sym in defined)
            elif kind == 'ifndef':
                stack.append(sym not in defined)
            elif kind == 'if':
                stack.append(False)
            elif kind == 'else':
                stack[-1] = not stack[-1]
            elif kind == 'endif':
                stack.pop()
            continue
        if all(stack):
            out.append(l)
    return out


def declarations(lines):
    """[(type, name, dims, pointer)] in order."""
    text = strip_comments('\n'.join(preprocess(lines)))
    text = re.sub(r'\b(public|private|protected)\s*:', ';', text)
    out = []
    depth = 0
    statement = ''
    body = ''
    union_count = 0
    for ch in text:
        if ch == '{':
            depth += 1
            if depth == 1:
                body = ''
                opened_by = statement.split()[-1] if statement.split() else ''
            else:
                body += ch
            continue
        elif ch == '}':
            depth -= 1
            if depth == 0:
                if opened_by == 'union':
                    # an unnamed union: kept as one member of the size of its largest member
                    members = declarations_of_union(body)
                    out.append(('union', 'vrUnion%d' % union_count, [], members))
                    union_count += 1
                statement = ''     # a function body or a nested definition: dropped
            else:
                body += ch
            continue
        if depth:
            body += ch
            continue
        if ch == ';':
            out.extend(parse_statement(statement))
            statement = ''
        else:
            statement += ch
    return out


def declarations_of_union(body):
    members = []
    for st in body.split(';'):
        members.extend(parse_statement(st))
    return members


def parse_statement(s):
    s = ' '.join(s.split())
    if not s or '(' in s or s.startswith(('typedef', 'enum', 'friend', 'static', 'virtual', 'using', 'template', '#')):
        return []
    m = re.match(r'^((?:const\s+)?(?:struct\s+|class\s+|unsigned\s+|signed\s+)?[A-Za-z_]\w*(?:\s+long)?)\s+(.*)$', s)
    if not m:
        raise SystemExit('cannot read the declaration: %r' % s)
    typ, rest = m.group(1), m.group(2)
    out = []
    for d in rest.split(','):
        d = d.strip()
        pointer = d.startswith('*')
        d = d.lstrip('*').strip()
        bits = None
        if ':' in d:
            d, bits = d.split(':')
            d = d.strip()
        dm = re.match(r'^([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)$', d)
        if not dm:
            raise SystemExit('cannot read the declarator: %r in %r' % (d, s))
        dims = [x.strip() for x in re.findall(r'\[([^\]]*)\]', dm.group(2))]
        if bits:
            raise SystemExit('bit field in %r' % s)
        out.append((typ, dm.group(1), dims, pointer))
    return out


def old_enum_count(path, last):
    """Number of entries of an old enum up to its member `last` (exclusive)."""
    text = strip_comments(open(os.path.join(OLD, path), encoding='latin-1').read())
    m = re.search(r'enum\s*\w*\s*\{([^}]*\b' + last + r'\b[^}]*)\}', text)
    if not m:
        raise SystemExit('old enum with %s not found in %s' % (last, path))
    body = m.group(1)
    names = [x.split('=')[0].strip() for x in body.split(',') if x.strip()]
    if any('=' in x for x in body.split(',')[:names.index(last)]):
        raise SystemExit('old enum with %s has explicit values; read it by hand' % last)
    return names.index(last)


def evaluate(dim, constants):
    expr = dim
    for k, v in constants.items():
        if v is not None:
            expr = re.sub(r'\b%s\b' % k, str(v), expr)
    if re.search(r'[A-Za-z_]', expr):
        raise SystemExit('old constant not known: %r (add it to OLD_CONSTANTS)' % dim)
    return int(eval(expr))


def generate():
    constants = dict(OLD_CONSTANTS)
    constants['NUM_DAMAGABLE_STATS'] = old_enum_count(r'Tactical\Soldier Control.h', 'NUM_DAMAGABLE_STATS')

    out = []
    out.append('#ifndef VR_OLD_SAVE_STRUCTS_H')
    out.append('#define VR_OLD_SAVE_STRUCTS_H')
    out.append('')
    out.append('// WRITTEN BY tools/oldsave_structs.py; do not change by hand, change the program and run it again.')
    out.append('//')
    out.append('// Structures of old V:R\'s saves (the 2014 build), copied from its source with the old values of the')
    out.append('// constants that size their arrays, and for each a copy into today\'s structure, field by field by name.')
    out.append('// Soldier and profile numbers are copied as they are; VROldSave.cpp translates them afterwards.')
    out.append('// Only for VROldSave*.cpp.')
    out.append('')
    out.append('#include "types.h"')
    for header in INCLUDES:
        out.append('#include "%s"' % header)
    out.append('#include <cstddef>')
    out.append('#include <cstring>')
    out.append('#include <type_traits>')
    out.append('')
    out.append('// VROldSave.cpp: an old soldier slot (one byte, 254 slots) as today\'s, and an old profile number as today\'s.')
    out.append('SoldierID VROldSoldierSlot( UINT32 uiOldSlot );')
    out.append('ProfileID VROldProfileNumber( UINT32 uiOldProfile );')
    out.append('')
    out.append('#define VR_OLD_COUNT( a ) ( sizeof( a ) / sizeof( ( a )[0] ) )')
    out.append('#define VR_OLD_MIN( a, b ) ( ( a ) < ( b ) ? ( a ) : ( b ) )')
    out.append('')
    for spec in SPECS:
        old = declarations(spec_region(spec, 'old'))
        new = declarations(spec_region(spec, 'new'))
        new_by_name = {n: (t, d, p) for t, n, d, p in new if t != 'union'}
        old_names = {n for t, n, d, p in old}
        sname = 'VROld' + spec['name']
        out.append('// %s as old V:R wrote it (source\\%s), %d bytes' % (spec['name'], spec['old'], spec['size']))
        out.append('#pragma pack( push, 4 )')
        out.append('struct %s' % sname)
        out.append('{')
        for t, n, d, p in old:
            if t == 'union':
                out.append('\tunion')
                out.append('\t{')
                for ut, un, ud, up in p:
                    utyp = 'void*' if up else (OLD_SUBTYPES.get(ut, ut.replace('struct ', '')))
                    out.append('\t\t%s %s%s;' % (utyp, un, ''.join('[%d]' % evaluate(x, constants) for x in ud)))
                out.append('\t} %s;' % n)
                continue
            typ = t
            if p:
                typ = 'void*'       # every pointer is 4 bytes in both builds; never copied
            elif t in OLD_SUBTYPES:
                typ = OLD_SUBTYPES[t]
            elif t not in PRIMITIVES:
                typ = t.replace('struct ', '')
            dims = ''.join('[%d]' % evaluate(x, constants) for x in d)
            out.append('\t%s %s%s;' % (typ, n, dims))
        out.append('};')
        out.append('#pragma pack( pop )')
        out.append('static_assert( offsetof( %s, endOfPOD ) == %d, "old %s: size measured in the old saves" );' % (sname, spec['size'], spec['name'])
                   if 'endOfPOD' in old_names else
                   'static_assert( sizeof( %s ) == %d, "old %s: size measured in the old saves" );' % (sname, spec['size'], spec['name']))
        for field, off in spec['offsets'].items():
            out.append('static_assert( offsetof( %s, %s ) == %d, "old %s: offset measured in the old saves" );' % (sname, field, off, spec['name']))
        out.append('')
        if not spec['target']:
            continue
        # the copy
        copied, dropped, skipped, translated, widened, kept = [], [], [], [], [], []
        body = []
        passes = [spec.get('identity')] if spec.get('identity') else []
        for t, n, d, p in old:
            if t == 'union':
                skipped.append('%s (an unnamed union: %s)' % (n, ', '.join(m[1] for m in p)))
                continue
            if SKIP_NAMES.match(n):
                continue
            if p:
                continue
            if n not in new_by_name:
                dropped.append(n)
                continue
            if n in spec.get('keep_new', ()):
                kept.append(n)
                continue
            nt, nd, np_ = new_by_name[n]
            if np_:
                skipped.append(n)
                continue
            if t in POINTER_TYPES:
                continue
            if t in BYTEWISE and t == nt and not d and not nd:
                body.append('\tstatic_assert( sizeof( n.%s ) == sizeof( o.%s ), "%s changed size" ); memcpy( &n.%s, &o.%s, sizeof( n.%s ) );' % (n, n, n, n, n, n))
                copied.append(n)
                continue
            if t not in PRIMITIVES:
                skipped.append('%s (%s)' % (n, t))
                continue
            if len(d) != len(nd):
                skipped.append('%s (dimensions differ)' % n)
                continue
            if n in spec.get('soldier_fields', ()) and not d and not nd:
                body.append('\tn.%s = static_cast<decltype( n.%s )>( (UINT16)VROldSoldierSlot( o.%s ) );' % (n, n, n))
                translated.append(n)
                continue
            if nt in TRANSLATED and not d and not nd:
                body.append('\tn.%s = %s( o.%s );' % (n, TRANSLATED[nt], n))
                translated.append(n)
                continue
            if nt in TRANSLATED:
                skipped.append('%s (an array of %s: translate by hand)' % (n, nt))
                continue
            if WIDTH.get(t, 0) == 1 and WIDTH.get(nt, 0) == 2:
                widened.append(n)
            if not d:
                body.append('\tn.%s = static_cast<decltype( n.%s )>( o.%s );' % (n, n, n))
            elif len(d) == 1:
                body.append('\tfor ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.%s ), VR_OLD_COUNT( o.%s ) ); ++i ) n.%s[i] = static_cast<std::remove_reference<decltype( n.%s[0] )>::type>( o.%s[i] );' % (n, n, n, n, n))
            elif len(d) == 2:
                body.append('\tfor ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.%s ), VR_OLD_COUNT( o.%s ) ); ++i ) for ( size_t j = 0; j < VR_OLD_MIN( VR_OLD_COUNT( n.%s[0] ), VR_OLD_COUNT( o.%s[0] ) ); ++j ) n.%s[i][j] = static_cast<std::remove_reference<decltype( n.%s[0][0] )>::type>( o.%s[i][j] );' % (n, n, n, n, n, n, n))
            else:
                skipped.append('%s (more than two dimensions)' % n)
                continue
            copied.append(n)
        only_new = [n for t, n, d, p in new if t != 'union' and n not in old_names and not SKIP_NAMES.match(n) and not p]
        out.append('// Copies the %d fields old and new %s share. Not copied: pointers, fillers, and' % (len(copied), spec['name']))
        out.append('//   translated: soldier slots and profile numbers (%s)' % (', '.join(translated) or 'none'))
        out.append('//   one byte then, two now, copied as they are (none may hold a soldier slot or profile): %s' % (', '.join(widened) or 'none'))
        out.append('//   dropped (only the old structure has them): %s' % (', '.join(dropped) or 'none'))
        out.append('//   left alone (not plain values): %s' % (', '.join(skipped) or 'none'))
        out.append('//   kept from today\'s data (who the character is, or copied by hand): %s' % (', '.join(kept) or 'none'))
        out.append('//   only today\'s structure has: %s' % (', '.join(only_new) or 'none'))
        if spec.get('template'):
            # today's structure is local to a source file: the copy is a template, made there
            out.append('template <class T>')
            out.append('inline void VRCopyOld%s( const %s& o, T& n )' % (spec['name'], sname))
        else:
            out.append('inline void VRCopyOld%s( const %s& o, %s& n )' % (spec['name'], sname, spec['target']))
        out.append('{')
        out.extend(body)
        out.append('}')
        out.append('')
        for fields in passes:
            out.append('// The fields above that say who the character is, for one whose only record is the save.')
            out.append('inline void VRCopyOld%sIdentity( const %s& o, %s& n )' % (spec['name'], sname, spec['target']))
            out.append('{')
            old_by_name = {n: (t, d) for t, n, d, p in old if t != 'union'}
            for n in fields:
                t, d = old_by_name[n]
                if t in BYTEWISE:
                    out.append('\tstatic_assert( sizeof( n.%s ) == sizeof( o.%s ), "%s changed size" ); memcpy( &n.%s, &o.%s, sizeof( n.%s ) );' % (n, n, n, n, n, n))
                elif not d:
                    out.append('\tn.%s = static_cast<decltype( n.%s )>( o.%s );' % (n, n, n))
                elif len(d) == 1:
                    out.append('\tfor ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.%s ), VR_OLD_COUNT( o.%s ) ); ++i ) n.%s[i] = static_cast<std::remove_reference<decltype( n.%s[0] )>::type>( o.%s[i] );' % (n, n, n, n, n))
                elif len(d) == 2:
                    out.append('\tfor ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.%s ), VR_OLD_COUNT( o.%s ) ); ++i ) for ( size_t j = 0; j < VR_OLD_MIN( VR_OLD_COUNT( n.%s[0] ), VR_OLD_COUNT( o.%s[0] ) ); ++j ) n.%s[i][j] = static_cast<std::remove_reference<decltype( n.%s[0][0] )>::type>( o.%s[i][j] );' % (n, n, n, n, n, n, n))
                else:
                    raise SystemExit('identity field %s: more than two dimensions' % n)
            out.append('}')
            out.append('')
    out.append('#endif')
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    text = generate()
    with open(OUT, 'w', encoding='utf-8', newline='\r\n') as f:
        f.write(text)
    print('written', OUT)
