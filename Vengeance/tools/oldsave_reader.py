"""Reads a game saved by old V:R (the 2014 build, 1.13 save version 151) without the game.

Prints the save header and every block of the file with where it starts and how long it is,
walking the old layout from the first byte to the last. The layouts are described in
Vengeance/docs/old-saves/ (layout-1..3); the design of the resolver is Vengeance/docs/old-saves.md.

    python oldsave_reader.py SAVE.sav [SAVE2.sav ...]     header and block table
    python oldsave_reader.py --brief SAVE.sav ...          one line per save
    python oldsave_reader.py --check SAVE.sav ...          only: does the walk end at the end of the file
    python oldsave_reader.py --starts SAVE.sav             where the game's own readers of old blocks should begin,
                                                           to compare with the test step "oldsave report"

Read only. A save that is not old V:R's (another 1.13 version, or a V:R save version byte) is
named as such and not walked.
"""

import struct
import sys

OLD_SAVE_VERSION = 151          # SNITCH_TRAIT_EXTENDED in the old GameVersion.h
HEADER_SIZE = 1324
VR_BYTE = 1321                  # V:R's save version in the last byte of the header's filler
OLD_NUM_PROFILES = 255
OLD_TOTAL_SOLDIERS = 254        # 32 mercs + 6 vehicles + 64 + 40 + 64 + 40, + 8 planning
OLD_PLAYER_SLOTS = 38

# Sizes of the old layout (see the layout files for where each comes from)
GAME_OPTIONS = 515
TACTICAL_STATUS = 664 + 2 + 2 + 1
GAME_CLOCK = 62
STRATEGIC_EVENT = 28
LAPTOP = 257840
LAPTOP_ORDER_ITEM = 804
LAPTOP_PAYOUT = 8
PROFILE_POD = 840
PROFILE_INV_ITEM = 12
PROFILE_TAIL = 104 + 2 + 1
SOLDIER_POD = 1416
SOLDIER_AFTER_INV = 624 + 88 + 44 + 40 + 192 + 43 + 92
PATH_NODE = 20
KEY_RING = 128
STRATEGIC_MAP = 18 * 18 * 41
SECTOR_INFO = 116
STRATEGIC_INFO_TAIL = 324 + 1
UNDERGROUND = 72
SQUADS = 2400 + 20
GROUP = 84
ENEMY_GROUP = 29
GROUPS_TAIL = 32
TEMP_FILE_FLAGS = 0xFF300000    # sector flags that say a sector file is packed into the save
QUESTS = 255 + 700
OPPLIST = 201952
NPC_QUOTES = 2000
KEY_TABLE = 512
PREGEN_RANDOM = 1028
DEALER_STATUS = 48020
MISC_INFO = 2252
TOWN_LOYALTY = 1300
VEHICLE = 132


class Fail(Exception):
    pass


class Reader:
    def __init__(self, data, pos=0):
        self.b = data
        self.o = pos

    def u8(self):
        v = self.b[self.o]
        self.o += 1
        return v

    def u16(self):
        v, = struct.unpack_from('<H', self.b, self.o)
        self.o += 2
        return v

    def u32(self):
        v, = struct.unpack_from('<I', self.b, self.o)
        self.o += 4
        return v

    def i32(self):
        v, = struct.unpack_from('<i', self.b, self.o)
        self.o += 4
        return v

    def skip(self, n):
        self.o += n
        if self.o > len(self.b):
            raise Fail('read past the end of the file')

    def peek_u32(self, at):
        return struct.unpack_from('<I', self.b, at)[0]


def read_object(r, items=None, depth=0):
    """OBJECTTYPE as the old game wrote it: 5 bytes, a stack size, per stacked item 48 bytes of
    item data, its attachments and, for active load-bearing gear, its pockets."""
    if depth > 6:
        raise Fail('objects nested too deep')
    usItem = struct.unpack_from('<H', r.b, r.o)[0]
    r.skip(5)
    size = r.i32()
    if size < 0 or size > 512:
        raise Fail('stack of %d' % size)
    if items is not None and usItem:
        items.append(usItem)
    for _ in range(size):
        data = r.b[r.o:r.o + 48]
        r.skip(48)
        attachments = r.i32()
        if attachments < 0 or attachments > 64:
            raise Fail('%d attachments' % attachments)
        for _ in range(attachments):
            read_object(r, items, depth + 1)
        if struct.unpack_from('<b', data, 2)[0] == -1:      # an active LBENODE follows
            r.skip(16)
            pockets = r.i32()
            if pockets < 0 or pockets > 64:
                raise Fail('%d pockets' % pockets)
            for _ in range(pockets):
                read_object(r, items, depth + 1)
    return usItem


def read_inventory(r, items=None):
    n = r.i32()
    if n < 0 or n > 64:
        raise Fail('inventory of %d' % n)
    for _ in range(n):
        read_object(r, items)
        r.skip(8)
    return n


def header(data):
    h = {}
    h['version'] = struct.unpack_from('<I', data, 0)[0]
    h['build'] = data[4:20].split(b'\0')[0].decode('latin-1')
    h['description'] = data[20:276].decode('utf-16le', 'replace').split('\0')[0]
    h['flags'], h['day'] = struct.unpack_from('<II', data, 276)
    h['hour'], h['minute'] = data[284], data[285]
    h['sector_x'], h['sector_y'] = struct.unpack_from('<hh', data, 286)
    h['sector_z'] = struct.unpack_from('<b', data, 290)[0]
    # old layout: the merc count is one byte at 291 (two bytes at 292 in today's)
    h['mercs'] = data[291]
    h['balance'], h['screen'] = struct.unpack_from('<iI', data, 292)
    h['alternate_sector'], h['world_loaded'], h['load_screen'] = data[300], data[301], data[302]
    h['vr_byte'] = data[VR_BYTE]
    return h


def walk(data):
    """Returns a list of (block, start, size, note) from the end of the header to the end of the file."""
    blocks = []
    starts = []
    r = Reader(data, HEADER_SIZE)

    def block(name, start, note=''):
        blocks.append((name, start, r.o - start, note))

    starts.append(('Tactical status', r.o + GAME_OPTIONS))
    s = r.o; r.skip(GAME_OPTIONS); block('Game options', s, 'Die Hard %d' % data[s + 20])
    s = r.o
    teams = [(data[s + 4 + t * 16], data[s + 5 + t * 16]) for t in range(6)]
    r.skip(TACTICAL_STATUS)
    block('Tactical status', s, 'teams ' + ' '.join('%d-%d' % t for t in teams))
    s = r.o; r.skip(GAME_CLOCK); block('Game clock', s)
    s = r.o; n = r.u32(); r.skip(STRATEGIC_EVENT * n); block('Strategic events', s, '%d events' % n)
    s = r.o
    orders_n, orders_used = data[s + 257680], data[s + 257681]
    payouts_n, payouts_used = data[s + 257688], data[s + 257689]
    r.skip(LAPTOP)
    if orders_used:
        r.skip(LAPTOP_ORDER_ITEM * orders_n)
    if payouts_used:
        r.skip(LAPTOP_PAYOUT * payouts_n)
    block('Laptop', s, 'orders %d, insurance payouts %d' % (orders_n if orders_used else 0, payouts_n if payouts_used else 0))
    s = r.o; starts.append(('Merc profiles', s))
    for _ in range(OLD_NUM_PROFILES):
        r.skip(PROFILE_POD)
        inv = r.i32()
        if inv < 0 or inv > 64:
            raise Fail('profile inventory of %d' % inv)
        r.skip(PROFILE_INV_ITEM * inv + PROFILE_TAIL)
    block('Merc profiles', s, '%d profiles' % OLD_NUM_PROFILES)
    s = r.o; active = []; starts.append(('Soldiers', s))
    for slot in range(OLD_TOTAL_SOLDIERS):
        if not r.u8():
            continue
        active.append(slot)
        r.skip(SOLDIER_POD)
        read_inventory(r)
        r.skip(SOLDIER_AFTER_INV)
        r.skip(PATH_NODE * r.u32())
        if r.u8():
            r.skip(KEY_RING)
    by_team = []
    for first, last in teams:
        by_team.append(sum(1 for x in active if first <= x <= last))
    block('Soldiers', s, '%d soldiers (%s)' % (len(active), ', '.join('%d' % n for n in by_team)))
    for name, record in (('Finances', 14), ('History', 12), ('Laptop files', 263)):
        s = r.o; size = r.u32(); r.skip(size)
        block(name, s, '%d records' % (size // record) if name != 'Finances' else '%d records' % ((size - 4) // record))
    s = r.o; n = r.u32()
    for _ in range(n):
        r.skip(r.u32() + 52)
    block('Email', s, '%d emails' % n)
    s = r.o; starts.append(('Sector records', s + STRATEGIC_MAP))
    sector_flags = [r.peek_u32(s + STRATEGIC_MAP + k * SECTOR_INFO) for k in range(256)]
    r.skip(STRATEGIC_MAP + 256 * SECTOR_INFO + STRATEGIC_INFO_TAIL)
    block('Strategic information', s)
    s = r.o; n = r.u32(); starts.append(('Underground sectors', r.o))
    underground_flags = [r.peek_u32(r.o + k * UNDERGROUND) for k in range(n)]
    r.skip(UNDERGROUND * n)
    block('Underground sectors', s, '%d sectors' % n)
    s = r.o; starts.append(('Squads', s)); r.skip(SQUADS); block('Squads', s)
    s = r.o; n = r.u32(); players = enemies = 0; starts.append(('Travel groups', r.o))
    for _ in range(n):
        g = data[r.o:r.o + GROUP]
        r.skip(GROUP)
        if g[1]:
            players += 1
            if g[5]:
                r.skip(4 * r.u32())
        else:
            enemies += 1
            r.skip(ENEMY_GROUP)
        r.skip(8 * r.u32())
    r.skip(GROUPS_TAIL)
    block('Travel groups', s, '%d groups (player %d, other %d)' % (n, players, enemies))
    s = r.o; files = 0
    for flags in sector_flags + underground_flags:
        for bit in range(32):
            if flags & TEMP_FILE_FLAGS & (1 << bit):
                r.skip(r.u32())
                files += 1
    block('Sector files', s, '%d files' % files)
    s = r.o
    facts_set = sum(1 for k in range(700) if data[s + 255 + k])
    quests_set = sum(1 for k in range(255) if data[s + k])
    r.skip(QUESTS)
    block('Quests and facts', s, '%d quests begun, %d facts set' % (quests_set, facts_set))
    s = r.o; starts.append(('Sight lists', s)); r.skip(OPPLIST); block('Sight lists', s)
    s = r.o; r.skip(3); messages = 0
    for _ in range(256):
        size = r.u32()
        if size:
            r.skip(size + 28)
            messages += 1
    block('Message log', s, '%d messages' % messages)
    s = r.o; npcs = 0; starts.append(('NPC records', s))
    for _ in range(OLD_NUM_PROFILES + 20):
        if r.u8():
            r.skip(NPC_QUOTES)
            npcs += 1
    block('NPC records', s, '%d characters' % npcs)
    s = r.o; r.skip(KEY_TABLE); block('Keys', s)
    s = r.o; r.skip(r.u32()); block('NPC quote file', s)
    s = r.o; r.skip(PREGEN_RANDOM); block('Random numbers', s)
    s = r.o; dealers = r.i32()
    if dealers < 0 or dealers > 255:
        raise Fail('%d dealers' % dealers)
    r.skip(DEALER_STATUS * dealers)
    stock = 0
    for _ in range(dealers):
        n = r.i32()
        for _ in range(n):
            r.skip(17)
            read_object(r)
        stock += n
    block('Dealers', s, '%d dealers, %d items' % (dealers, stock))
    s = r.o; starts.append(('General information', s)); r.skip(MISC_INFO); block('General information', s)
    s = r.o
    for record in (52, 4, 8):
        r.skip(record * r.i32())
    block('Mines', s)
    s = r.o; r.skip(TOWN_LOYALTY); block('Town loyalty', s)
    s = r.o; n = r.u8(); vehicles = 0
    for _ in range(n):
        if r.u8():
            if not vehicles:
                starts.append(('Vehicles', r.o))
            vehicles += 1
            r.skip(VEHICLE)
            r.skip(PATH_NODE * r.u32())
    block('Vehicles', s, '%d vehicles' % vehicles)
    for name in ('Bullets', 'Physics'):
        s = r.o; n = r.u32()
        if n:
            raise Fail('%s in flight: %d (not described)' % (name, n))
        block(name, s)
    s = r.o; r.skip(132); block('Air raid', s)
    s = r.o; starts.append(('Team turn', s)); r.skip(OLD_TOTAL_SOLDIERS - 8 + 26); block('Team turn', s)
    s = r.o; r.skip(4 + 40 * 12); n = r.u32()
    if n:
        raise Fail('explosions in flight: %d (not described)' % n)
    block('Explosions', s)
    s = r.o; r.skip(17); block('Creature spreading', s)
    s = r.o; r.skip(16124); block('Strategic status', s)
    s = r.o
    garrisons = struct.unpack_from('<i', data, s + 4)[0]
    patrols = struct.unpack_from('<i', data, s + 8)[0]
    if not (0 < garrisons <= 256 and 0 < patrols <= 50):
        raise Fail('strategic AI sizes %d %d' % (garrisons, patrols))
    r.skip(144 + 60 * 20 + 50 * 20 + 256 * 14 + patrols + garrisons)
    block('Strategic AI', s, '%d garrisons, %d patrols' % (garrisons, patrols))
    s = r.o; starts.append(('Watched places', s)); r.skip(OLD_TOTAL_SOLDIERS * 3 * 5); block('Watched places', s)
    s = r.o; starts.append(('Item cursor', s)); r.skip(3); read_object(r); block('Item cursor', s)
    s = r.o; r.skip(4160); block('Civilian quotes', s)
    s = r.o; n = 0; starts.append(('NPC backups', s))
    for _ in range(OLD_NUM_PROFILES):
        if r.u8():
            r.skip(NPC_QUOTES)
            n += 1
    block('NPC backups', s, '%d characters' % n)
    s = r.o; starts.append(('Meanwhiles', s)); r.skip(17 * 8); block('Meanwhiles', s)
    s = r.o; starts.append(('Schedules', s)); n = r.u8(); r.skip(52 * n); block('Schedules', s, '%d schedules' % n)
    s = r.o; r.skip(10); block('Vehicle travel groups', s)
    s = r.o; starts.append(('Contract renewals', s)); r.skip(OLD_PLAYER_SLOTS * 4 + 1); block('Contract renewals', s)
    s = r.o; lists = 0
    for _ in range(OLD_PLAYER_SLOTS):
        if r.u8():
            lists += 1
            for _ in range(r.u32()):
                read_object(r)
    r.skip(OLD_PLAYER_SLOTS * 4)
    block('Leave list', s, '%d lists' % lists)
    s = r.o; n = r.i32(); r.skip(820 * n); block('Bobby Ray orders', s, '%d orders' % n)
    s = r.o; n = r.u32(); r.skip(8)
    for _ in range(n):
        packages = r.peek_u32(r.o + 8)
        r.skip(24 + 4 * packages)
    block('Shipments', s, '%d shipments' % n)
    s = r.o; starts.append(('Merc profile extras', s)); r.skip(OLD_NUM_PROFILES * 12); block('Merc profile extras', s)
    s = r.o; r.skip(OLD_NUM_PROFILES * 6); block('Profile types', s)
    s = r.o; r.skip(8000); block('Lua globals', s)
    s = r.o; r.skip(5); block('Save data', s)
    s = r.o; r.skip(48000); block('New email data', s)
    s = r.o; r.skip(150); block('Hidden towns', s)
    s = r.o; r.skip(24480); block('Briefing room', s)
    s = r.o; r.skip(16001); block('Encyclopedia', s)
    s = r.o; n = r.peek_u32(r.o + 212); r.skip(260 + 212 * n); block('Campaign statistics', s, '%d incidents' % n)
    s = r.o; r.skip(212); block('Current incident', s)
    starts.append(('end of the file', r.o))
    return blocks, r.o, starts


def describe(path, mode):
    data = open(path, 'rb').read()
    h = header(data)
    name = path.replace('\\', '/').split('/')[-1]
    if h['version'] != OLD_SAVE_VERSION or h['vr_byte'] != 0:
        print('%s: not an old V:R save (1.13 save version %d, V:R save version %d)' % (name, h['version'], h['vr_byte']))
        return False
    try:
        blocks, end, starts = walk(data)
        error = None
    except (Fail, struct.error, IndexError) as e:
        blocks, end, starts, error = [], 0, [], str(e)
    ok = error is None and end == len(data)
    if mode == 'check':
        print('%s: %s' % (name, 'walks to the end' if ok else 'FAILS: %s' % (error or 'ends at %d of %d' % (end, len(data)))))
        return ok
    if mode == 'starts':
        print("%s: where the game's readers of old blocks begin" % name)
        for block_name, start in starts:
            print('  %-24s %10d' % (block_name, start))
        return ok
    if mode == 'brief':
        print('%s: day %d %02d:%02d, sector %d,%d,%d, %d mercs, $%d, %s' % (
            name, h['day'], h['hour'], h['minute'], h['sector_x'], h['sector_y'], h['sector_z'],
            h['mercs'], h['balance'], 'walks to the end' if ok else 'FAILS'))
        return ok
    print('%s (%d bytes)' % (name, len(data)))
    print('  1.13 save version %d, V:R save version %d, build "%s"' % (h['version'], h['vr_byte'], h['build']))
    print('  "%s": day %d %02d:%02d, sector x %d y %d z %d' % (h['description'], h['day'], h['hour'], h['minute'], h['sector_x'], h['sector_y'], h['sector_z']))
    print('  %d mercs, balance %d, screen %d, world loaded %d, alternate sector %d, load screen %d' % (
        h['mercs'], h['balance'], h['screen'], h['world_loaded'], h['alternate_sector'], h['load_screen']))
    print('  %-24s %10s %10s  %s' % ('block', 'start', 'size', ''))
    print('  %-24s %10d %10d' % ('Header', 0, HEADER_SIZE))
    for block_name, start, size, note in blocks:
        print('  %-24s %10d %10d  %s' % (block_name, start, size, note))
    if error:
        print('  FAILS after the last block above: %s' % error)
    elif end != len(data):
        print('  FAILS: the walk ends at %d, the file at %d' % (end, len(data)))
    else:
        print('  the walk ends at the end of the file')
    return ok


def main(argv):
    mode = 'full'
    paths = []
    for a in argv:
        if a == '--brief':
            mode = 'brief'
        elif a == '--check':
            mode = 'check'
        elif a == '--starts':
            mode = 'starts'
        else:
            paths.append(a)
    if not paths:
        print(__doc__)
        return 2
    results = [describe(p, mode) for p in paths]
    return 0 if all(results) else 1


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
