"""Visible guns and armour: which of 1.13's pictures is drawn on a soldier for each of V:R's own items.

1.13 draws a soldier in layers (Tactical/LogicalBodyTypes): the picture of a layer is the first one whose filter fits
him. The filters (TableData/LogicalBodyTypes/Filters.xml) name items by number. V:R's copy of that file, in gamedir-vr,
is 1.13's with V:R's items added beside the nearest picture; this script makes the copy from 1.13's file and the tables
below, and checks it against an item table. To change a picture, change the tables and run "make" again.

    python visible_gear.py make     write gamedir-vr\\Data-Vengeance\\TableData\\LogicalBodyTypes\\Filters.xml
    python visible_gear.py check    read only: every number in the lists is an item of the right kind, and every gun and
                                    piece of armour in the converted data is either drawn or named as not drawn
    python visible_gear.py list     every V:R item and the picture it gets, as a table

Guns in no list are not invisible: 1.13 draws them with the general picture of their weapon type (pistol, machine
pistol, submachine gun, rifle, sniper rifle, machine gun, shotgun; any other weapon of the rifle class as an M4). So a
gun is listed here only where a picture of its own kind is nearer than the general one.

How the soldier holds a gun follows its TwoHanded tag, and each picture is drawn for one of the two ways: a gun listed
beside a picture of the other way is not drawn. 1.13's one-handed guns that are not pistols are in HasPistolInHand by
number for the same reason; V:R's follow that example (ONE_HANDED). "check" says when an item's TwoHanded tag no longer suits its picture.
"""
import collections
import os
import re
import sys
import xml.etree.ElementTree as ET

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
LBT = os.path.join("TableData", "LogicalBodyTypes")
STOCK = os.path.join(ROOT, "upstream", "gamedir", "Base", LBT)
OUT = os.path.join(ROOT, "gamedir-vr", "Data-Vengeance", LBT, "Filters.xml")
ITEMS = os.path.join(ROOT, "stock-test", "Fixes", "TableData", "Items")

# ------------------------------------------------------------------------------------------------ V:R's items
# picture (the filter's name without "Has" and "InHand") -> V:R's items. A one-handed picture has a filter for the left
# hand as well; make() fills both.
GUNS = {
    # pistols, machine pistols and other one-handed guns
    "38Special": [2012],            # S&W Model 64
    "StechkinMP": [2084],           # OTs 33 Pernach
    "Luger": [2106, 2142],          # Hi-Standard HDM and HD: a slim barrel on a slanted grip
    "M1911": [2128],                # AMT Hardballer Longslide
    "P226L": [2141],                # Walther P22, beside 1.13's P99
    "M10MP": [2127],                # Custom MAC-10
    "MP7MP": [2032, 2006],          # HK MP7 PDW; KRISS Super V, held in one hand in V:R
    "G11PDW": [2080],               # HK Emergency Flare Launcher, a flat box with a grip
    # submachine guns
    "Bizon": [2007, 2110],          # PP-90 M1 (its magazine lies under the barrel too), Bizon PP-19
    "AUGPara": [2016],              # Steyr AUG Para RAS
    "P90": [2018],                  # FN P90 RAS
    "UMP": [2019],                  # HK UMP9
    "OTS39": [2037],                # PP-19-01 Vityaz
    "MP5A4": [2038],                # HK MP5A4 C-Mag
    "MP5SD5": [2040],               # HK MP5SD5 C-Mag
    "ColtSMG": [2041, 2062, 2089],  # Colt 9mm SMG C-Mag, Colt PDW 10mm, Colt SMG .45
    "Uzi": [2064, 2135, 2144],      # MPA .45 Carbine, FMK-3, IMI Uzi MP2
    "MAT49": [2103],                # Erma MP40 folded
    "CarlGustaf": [2132, 2136],     # Erma MP40, M3A1: a straight magazine and a wire stock
    "M1928": [2107],                # American-180
    "GalilMAR": [2111],             # IMI Magal
    "Owen": [2116],                 # Owen .38
    "SAF": [2137, 2138],            # Taurus MT-9 and MT-40, the SAF built in Brazil
    # shotguns
    "USAS12Drum": [2008],           # Auto Assault-12 CQB
    "CAWS": [2021, 2077],           # HK CAWS RAS and ACOG
    "Saiga12k": [2115],             # Vepr 12 Tactical
    "FP6": [2125],                  # Winchester 1300 Defender
    "Ithaca": [2147],               # Bataan Modelo 71
    # rifles of the AK family
    "AK103": [2025, 2046],          # AKM Tactical, AK-103 Drum
    "AKS74U": [2026],               # AKS-74U Tactical
    "AKS74": [2027],                # AKS-74 Tactical
    "AKM": [2042, 2049, 2091],      # AKM Drum, AKM Tactical Drum, Molot Vepr
    "AK": [2043],                   # AK-47 Drum
    "AKMS": [2044, 2045, 2140],     # AKMS Drum, AKS-47 Drum, Type 56
    "AK104": [2047],                # AK-104 Drum
    "AEK973": [2048, 2065],         # AEK-973 Drum, AEK-973S
    "AKMSU": [2152],                # AKMSU (785 is the folded one)
    "GalilSAR": [2158],             # Galil ACE
    # rifles of the M16 family
    "M4A1": [2003, 2031, 2053, 2063, 2155],  # SEAL Recon, Noveske N4 Complete, M4A1 C-Mag, M&P15R, CA-15 Recon
    "ColtCommando": [2030, 2052, 2054],      # Noveske N4 Diplomat, M4 Commando C-Mag, XM177-E1 C-Mag
    "M16A4": [2050, 2051, 2124],    # M16A1 C-Mag, M16A4 C-Mag, M16A2 M203
    "C7": [2055],                   # Diemaco C7A2 C-Mag
    "C7CT": [2004],                 # M16A4 SAM-R, a rifle with a scope
    "SR25": [2028],                 # Noveske N4 XPR
    "HK417": [2029, 2067],          # Noveske N4 Leonidas, HK 417 16" Recon
    "HK41620": [2068],              # HK 417 20" Sniper
    "AR5716": [2069],               # AR57 16"
    "AR5711": [2070, 2071],         # AR57 11" and 6" Silenced
    "Beowulf": [2095],              # .50 Beowulf C-Mag
    # other rifles
    "AUG": [2013, 2035],            # AUG-A2 CQB, AUG-A1: with the scope
    "AUGA3": [2014, 2015],          # AUG-A2 RAS CQB, AUG-A2 RAS: with the rail
    "G11": [2020, 2076],            # HK G11 RAS and ACOG
    "SG540": [2056, 2139, 2148],    # SG 540 C-Mag; Taurus CT-30 and CT-40, built on it
    "SG550": [2057],
    "SG551": [2058],
    "SG552": [2059],
    "HK53": [2060],                 # HK 53A3 C-Mag
    "G41": [2061, 2092, 2093],      # HK G41A2 C-Mag, HK 33KE, HK 33KE C-Mag (1.13's picture is an HK 33)
    "G3KA4": [2123],                # HK AG3 F1 MOD
    "SCARWPSV": [2086],             # FN SCAR-WP Sniper
    "FALCarbine": [2134],           # IMBEL MD2, a FAL with a folding stock
    "XCR": [2153, 2156],            # Beretta ARX160, CZ 805 Bren
    "SKS": [2005, 2149],            # SKS Tactical, SKS PU
    "Mini14": [2033, 2118, 2119],   # Ruger Mini-30, AC-556, AC-762
    "SemiAutoRifle": [2036],        # Simonov AVS-36: a wooden rifle with a box magazine (the picture: M14)
    "Winchester94": [2104, 2105],   # Rossi Puma .357 and .454
    "M1Carbine": [2109, 2117, 2145],  # Ruger 10/22, M2 Carbine, Marlin Camp Carbine 9
    "CalicoRifle": [2120, 2122],    # Calico M-900A, M-100
    "M14EBR": [2121],               # M1 Garand EBR
    "Garand": [2146, 2151],         # MAS-49, M1 Garand T26
    "XM29": [2130],                 # Railgun: a bulky black gun with a box on top
    # sniper rifles
    "SL9SD": [2009],                # Whisper Kitty
    "M98": [2022, 2114],            # McMillan TAC-50, CheyTac Intervention M200
    "SVU": [2023, 2113],            # Dragunov SVU-A, OTs 48K
    "Patriot": [2024, 2078, 2154],  # Dart Rifle, Browning BAR Mk. II, Blaser R8: wood and a scope (the picture: Mauser M-03)
    "OSV": [2034, 2143],            # V-94, PTRD
    "BigSniper": [2066, 2126],      # Barrett M82A1M, M107 (the picture: M82A1)
    "M24": [2073],                  # Remington Model 710
    "M82A2": [2075, 2129],          # Gepard M6 Lynx, Steyr IWS 2000: heavy, the magazine behind the grip
    "R93": [2082, 2083],            # Blaser R93 7.62 and .30-06
    "M501": [2087],                 # Springfield M1903A4
    "M76": [2088],                  # Tabuk DMR
    "DSR1": [2102],                 # Desert Tech SRS
    "R1": [2108],                   # Armalite AR-7 Survival Rifle
    "M21EBR": [2157],               # Mossberg MVP-LC
    # machine guns
    "AUGHBAR": [2017],              # Steyr AUG HBAR RAS
    "L85": [2085],                  # L86A2
    "RPK": [2074],                  # M1918A2 BAR: wood, a box magazine, a bipod (the M14's picture comes after the
                                    # general machine gun's, which would be drawn instead)
    # launchers
    "GM94": [2010],                 # Metalstorm Launcher System
    # blades
    "Machete": [2011],              # Kukri
    "CavalrySabre": [2133],         # Norse Short Sword
    "CombatKnife": [2090, 2150],    # Fairbairn-Sykes, Russian Hunter Knife
    "KCBKnife": [2131],             # AKM Bayonet
}

# Guns drawn with the general picture of their type, because no other is nearer (check() lists any not named here).
GENERAL = {
    2001: "Flamethrower: rifle, as 1.13's 63", 2002: "Precision Crossbow: rifle", 2039: "HK MP5N C-Mag: the picture is the MP5N",
    2072: "DeLisle Carbine: bolt-action rifle", 2079: "Bren Ten: pistol", 2101: "Armalon Pistol Carbine: bolt-action rifle",
    2112: "IMI Negev: the picture is the Minimi", 2094: "40mm Mortar: M4, as 1.13's mortars",
}

# 1.13's guns that V:R holds the other way than 1.13 does: out of 1.13's list, beside a picture drawn for V:R's way.
MOVED = [
    # item, pictures left, picture taken
    (711, ["SawnOff"], "HandMortar"),       # Sawed-Off Shotgun, two-handed in V:R: short barrels and wood
    (732, ["Shorty"], "Masterkey"),         # Super-Shorty Mini Shotgun, two-handed: a short black pump gun
]
TWO_HANDED_SHOTGUNS = [711, 732]            # out of HasPistolInHand, where 1.13 names them
ONE_HANDED = [681, 2006, 2080]              # no pistols by type, held as pistols: Jati-Matic, KRISS, flare launcher

# filter -> {criterion: items}. A jacket over a vest is in both lists, as 1.13's Recon and Field Operative vests are.
WORN = {
    "CamoPants": {"LEGPOS": [2502, 2516]},              # Woodland Camo Pants, Camo Pants
    "UrbanCamoPants": {"LEGPOS": [2505]},
    "DesertCamoPants": {"LEGPOS": [2508, 2517]},        # Desert Camo Pants, TAD Gear Pants (tan)
    "SWATLeggings": {"LEGPOS": [2511]},                 # Night Ops Pants: the dark trousers
    "SpectraLeggings": {"LEGPOS": [2525, 2526, 2530]},  # MilEx Polyurethane Leggings, Spec-18 and Coated: dark plates
    "ZylonPants": {"LEGPOS": [2537, 2538]},             # Treated and Coated Zylon Combat Pants
    "Kneepads": {"LEGPOS": [2520, 2521], "LEGPOSATTACHMENT0": [2520, 2521], "LEGPOSATTACHMENT1": [2520, 2521],
                 "LEGPOSATTACHMENT2": [2520, 2521], "LEGPOSATTACHMENT3": [2520, 2521]},  # Urban and Desert Camo
    "CamoLongsleeves": {"VESTPOS": [2503, 2504, 2536]},  # Woodland Camo Jacket, Dragon Skin Woodland, "Gorka" Uniform
    "UrbanCamoLongsleeves": {"VESTPOS": [2506, 2507]},   # Urban Camo Jacket, Dragon Skin Urban
    "DesertCamoLongsleeves": {"VESTPOS": [2509, 2510]},  # Desert Camo Jacket, Dragon Skin Desert
    "Longsleeves": {"VESTPOS": [2512, 2513, 2532, 2533, 2534]},  # Night Ops Jacket and Dragon Skin Night Ops, Pilot
                                                         # Jacket and Kevlar Pilot Jacket, Straight Jacket
    "DyneemaVest": {"VESTPOS": [2501, 2504, 2519, 2523]},    # Dragon Skin, Dragon Skin Woodland, KAZAK-6 (not the Twaron
                                                         # vest with its bright patches: Andrzej, 20 Dec 2026), FrackTac
    "SpectraVest": {"VESTPOS": [2507, 2513]},            # Dragon Skin Urban and Night Ops: dark
    "ZylonVest": {"VESTPOS": [2510, 2539, 2540]},        # Dragon Skin Desert; Treated and Coated Zylon Combat Vest
    "SWATVest": {"VESTPOS": [2527, 2528, 2529]},         # MilEx Polyurethane Vest, Spec-18 and Coated: black, with shoulders
    "FurHat": {"HELMETPOS": [2514]},                     # Ushanka
    "EODhelmet": {"HELMETPOS": [2522]},                  # FrackTac Helmet: green, with a face shield
    "SteelHelmet": {"HELMETPOS": [2524, 3011]},          # Norse helm, Rigger's Hard Hat
    "Ballcap": {"HELMETPOS": [2535]},                    # Army Cap
    "CowboyHat": {"HELMETPOS": [3015, 3017]},            # Cowboy Hat, Sombrero
    "Balaclava": {"HELMETPOS": [2531], "HEAD1POS": [2706], "HEAD2POS": [2706]},  # Ballistic Face Mask (a black face), and
                                                         # V:R's Balaclava, which is worn as face gear
    "Gasmask": {"HEAD1POS": [2701, 2702], "HEAD2POS": [2701, 2702]},             # Avon S10, XM50
    "Goggles": {"HEAD1POS": [2703, 2704, 2705], "HEAD2POS": [2703, 2704, 2705]},  # Sun Glasses, Sun Goggles, Rad Shades
    "HeadSet": {"HEAD1POS": [2707, 2708], "HEAD2POS": [2707, 2708]},             # MSA Headset Hi-Threat, Pro Headset
    "Holster": {"RTHIGHPOCKPOS": [2644]},                # Grenade Launcher Holster
    "LeftHolster": {"LTHIGHPOCKPOS": [2644]},
    # Field Medic, HSW, Special Operations, ETAC Sniper, Eagle Recon, RPG, General Purpose, ETAC MG, ETAC Field, Assault,
    # Demolitioner and ETAC Combat Pack; belts, bandoliers and slings are not packs
    "CombatPack": {"CPACKPOCKPOS": [2601, 2621, 2628, 2632, 2640, 2643, 2647, 2652, 2668, 2669, 2680, 2695]},
}

# 1.13's items whose numbers are empty in V:R, which has its own in their place (above)
DROPPED = {"Ballcap": [1774], "CowboyHat": [1773], "Balaclava": [1765]}
# Numbers that stay although V:R has no such item: the whole list is that one item, and an empty list fits everybody.
EMPTY_IN_VR = {1771: "Green Beret", 1772: "Blue Beret"}

# V:R's own clothes that no picture fits: the soldier is drawn in his own shirt and trousers.
NOT_DRAWN = {2515: "Jeans", 2518: "Polo Shirt", 3021: "Muscle Pants", 3018: "Bloodcat Necklace", 3027: "Guy Fawkes Mask",
             2081: "Carl-Gustaf M3 (carried like 1.13's rocket launchers, which are not drawn in hand either)"}


# ------------------------------------------------------------------------------------------------ make
def read(path):
    return open(path, "rb").read().decode("utf-8-sig")


def numbers(text):
    return [int(n) for n in re.findall(r"\d+", text)]


def edit(text, name, criterion, add=(), drop=(), negated=False):
    """Change the item list of one criterion of one filter; a criterion the filter lacks is put in."""
    m = re.search(r'<Filter name="%s">.*?</Filter>' % re.escape(name), text, re.S)
    if not m:
        raise SystemExit("no filter " + name)
    block = m.group(0)
    head = r'<%s %sop="in">' % (criterion, 'not="" ' if negated else "")
    c = re.search("(" + re.escape(head) + r")([^<]*)(</%s>)" % criterion, block)
    if c:
        have = numbers(c.group(2))
        for n in drop:
            if n not in have:
                raise SystemExit("%s %s does not name %d" % (name, criterion, n))
        new = [n for n in have if n not in drop] + [n for n in add if n not in have]
        if not new:     # an empty criterion fits everybody: take it out, as long as another one is left
            block2 = re.sub(r"[ \t]*" + re.escape(c.group(0)) + r"\r?\n", "", block)
            if 'op="in"' not in block2:
                raise SystemExit("%s %s would be empty and fit everybody" % (name, criterion))
            return text[:m.start()] + block2 + text[m.end():]
        block2 = block[:c.start()] + c.group(1) + ", ".join(map(str, new)) + c.group(3) + block[c.end():]
    else:
        if drop or "<OR>" not in block:
            raise SystemExit("%s has no %s" % (name, criterion))
        block2 = block.replace("<OR>", "<OR>\r\n\t\t\t%s%s</%s>" % (head, ", ".join(map(str, add)), criterion), 1)
    return text[:m.start()] + block2 + text[m.end():]


def make():
    text = read(os.path.join(STOCK, "Filters.xml"))
    both = lambda pic: [("Has%sInHand" % pic, "HANDPOS")] + (
        [("Has%sInLeftHand" % pic, "SECONDHANDPOS")] if 'name="Has%sInLeftHand"' % pic in text else [])
    for pic, ids in GUNS.items():
        for name, crit in both(pic):
            text = edit(text, name, crit, ids)
    for item, left, taken in MOVED:
        for name, crit in both(taken):
            text = edit(text, name, crit, [item])
    for item, left, taken in MOVED:
        for pic in left:
            for name, crit in both(pic):
                m = re.search(r'<Filter name="%s">.*?</Filter>' % name, text, re.S)
                if numbers(re.search(r'op="in">([^<]*)<', m.group(0)).group(1)) == [item]:
                    # 1.13's list held this one gun: the number 0 keeps it from being empty, which would fit everybody.
                    # An empty hand is 0 too, but Match() needs the second condition put here as well: a gun in hand.
                    text = text[:m.start()] + ('<Filter name="%s"><!-- VR: no gun in V:R is held this way -->\r\n\t\t<AND>\r\n\t\t\t'
                        '<%s op="in">0</%s>\r\n\t\t\t<%s not="" op="in">0</%s>\r\n\t\t</AND>\r\n\t</Filter>'
                        % (name, crit, crit, crit, crit)) + text[m.end():]
                else:
                    text = edit(text, name, crit, (), [item])
    # pistols and how they are held
    text = edit(text, "HasPistolInHand", "HANDPOS", ONE_HANDED, TWO_HANDED_SHOTGUNS)
    text = edit(text, "HasPistolInLeftHand", "SECONDHANDPOS", ONE_HANDED, TWO_HANDED_SHOTGUNS)
    text = edit(text, "HasPistolOrMPistolInRightHand", "SECONDHANDPOS", ONE_HANDED, TWO_HANDED_SHOTGUNS, negated=True)
    text = text.replace("<!-- Sawn-off shotgun and Super-Shorty -->", "<!-- VR: Jati-Matic, KRISS, flare launcher; 1.13's two shotguns are two-handed in V:R -->")
    for name, crits in WORN.items():
        for crit, ids in crits.items():
            drop = DROPPED.get(name, []) if crit == "HELMETPOS" else []
            text = edit(text, name, crit, ids, drop)
    for k in range(4):
        text = edit(text, "Balaclava", "HELMETPOSATTACHMENT%d" % k, (), [1765])     # V:R's cannot be put on a helmet
    text = text.replace("<Filters>", "<Filters>\r\n\t<!-- VR: 1.13's filters with V:R's own items beside the nearest picture. Made by vr\\Vengeance\\tools\\"
                        "visible_gear.py from 1.13's file: change the tables there, not this file. -->", 1)
    ET.fromstring(re.sub(r"<\?xml.*?\?>", "", text))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    open(OUT, "wb").write(b"\xef\xbb\xbf" + text.encode("utf-8"))
    print("written", OUT)


# ------------------------------------------------------------------------------------------------ check
def rows(path, tag, key):
    root = ET.fromstring(re.sub(r"<\?xml.*?\?>", "", read(path)))
    return {int(r.findtext(key)): {c.tag: (c.text or "").strip() for c in r} for r in root.iter(tag)}


def load_filters(path):
    out = collections.OrderedDict()
    for f in ET.fromstring(re.sub(r"<\?xml.*?\?>", "", read(path))):
        crit = []
        for op in f:
            if op.tag in ("AND", "OR"):
                crit += [(op.tag, c.tag, "not" in c.attrib, c.get("op"), (c.text or "").strip()) for c in op]
            else:       # a criterion outside AND/OR: the reader keeps no operation flag, Match() takes it as AND
                crit.append(("AND", op.tag, "not" in op.attrib, op.get("op"), (op.text or "").strip()))
        out[f.get("name")] = crit
    return out


WTYPE = ["NOT_GUN", "GUN_PISTOL", "GUN_M_PISTOL", "GUN_SMG", "GUN_RIFLE", "GUN_SN_RIFLE", "GUN_AS_RIFLE", "GUN_LMG", "GUN_SHOTGUN"]
WCLASS = ["NOGUNCLASS", "HANDGUNCLASS", "SMGCLASS", "RIFLECLASS", "MGCLASS", "SHOTGUNCLASS", "KNIFECLASS", "MONSTERCLASS"]


def match(filters, weapons, name, gear):
    """Filter::Match for a man of the player's with this gear {criterion: item}"""
    any_or = hit_or = False
    for op, tag, negated, how, text in filters[name]:
        if tag == "FILTER":
            res = match(filters, weapons, text, gear)
        elif how == "in":
            res = gear.get(tag, 0) in numbers(text)
        elif tag in ("WEAPON_TYPE", "LEFT_WEAPON_TYPE", "WEAPON_CLASS", "LEFT_WEAPON_CLASS"):
            w = weapons.get(gear.get("SECONDHANDPOS" if tag.startswith("LEFT") else "HANDPOS", 0), {})
            res = (WTYPE[int(w.get("ubWeaponType") or 0)] if tag.endswith("TYPE") else WCLASS[int(w.get("ubWeaponClass") or 0)]) == text
        elif tag == "WEARING_BACKPACK":
            res = int(gear.get("BPACKPOCKPOS", 0) > 0) == int(text)
        else:
            res = False
        res = res != negated
        if op == "AND" and not res:
            return False
        if op == "OR":
            any_or, hit_or = True, hit_or or res
    return hit_or or not any_or


BODIES = {"RGM": ("LBT_RGM", "LogicalBodyType_RGM_gun_paletteswaps.xml", "LogicalBodyType_RGM_guns.xml", "LogicalBodyType_RGM_gear.xml", "LogicalBodyType_LBT_RGM.xml"),
          "BGM": ("LBT_BGM", "LogicalBodyType_BGM_gun_paletteswaps.xml", "LogicalBodyType_BGM_guns.xml", "LogicalBodyType_BGM_gear.xml", "LogicalBodyType_BGM.xml"),
          "RGF": ("LBT_RGF", "LogicalBodyType_RGF_gun_paletteswaps.xml", "LogicalBodyType_RGF_guns.xml", "LogicalBodyType_RGF_gear.xml", "LogicalBodyType_LBT_RGF.xml")}


def load_layers():
    out = {}
    for body, (folder, *files) in BODIES.items():
        layers = collections.OrderedDict()
        for f in files:
            root = ET.fromstring("<x>" + re.sub(r"<\?xml.*?\?>", "", read(os.path.join(STOCK, folder, f))) + "</x>")
            for layer in root.iter("Layer"):
                for prop in layer.iter("LayerProp"):
                    layers.setdefault(layer.get("name"), []).append((prop.get("filter") or "", {s.get("animsurface"): s.get("name") for s in prop}))
        out[body] = layers
    return out


def drawn(filters, weapons, layers, body, layer, surface, gear):
    """The picture BodyType::GetLogicalSurfaceType finds for a layer in an animation: (filter, picture) or None"""
    for name, surfaces in layers[body].get(layer, []):
        if surface in surfaces and (name == "" or match(filters, weapons, name, gear)):
            return name, surfaces[surface]
    return None


SLOT_OF_ARMOUR = {"0": "HELMETPOS", "1": "VESTPOS", "2": "LEGPOS"}
KIND = {"HELMETPOS": "0", "VESTPOS": "1", "LEGPOS": "2"}
WEARS = {"HELMETPOS": ("helmet", "head"), "VESTPOS": ("vest", "arms", "hands"), "LEGPOS": ("legs", "legarmor", "knees"),
         "HEAD1POS": ("facegear", "gasmask", "ears", "head"), "CPACKPOCKPOS": ("backpack",), "RTHIGHPOCKPOS": ("legrig",)}


def data(folder):
    items = rows(os.path.join(folder, "Items.xml"), "ITEM", "uiIndex")
    weapons = rows(os.path.join(folder, "Weapons.xml"), "WEAPON", "uiIndex")
    armour = rows(os.path.join(folder, "Armours.xml"), "ARMOUR", "uiIndex")
    lbe = rows(os.path.join(folder, "LoadBearingEquipment.xml"), "LOADBEARINGEQUIPMENT", "lbeIndex")
    return items, weapons, armour, lbe


def look(filters, weapons, layers, item, r, slot):
    """What each body shows of an item: {body: text}; "" where nothing"""
    out = {}
    for body in BODIES:
        if slot == "HANDPOS":
            pose = body + ("STANDING" if r.get("TwoHanded") == "1" else "PISTOLBREATH")
            aim = body + ("STANDAIM" if r.get("TwoHanded") == "1" else "HANDGUN_S_SHOT")
            a, b = (drawn(filters, weapons, layers, body, "gun", s, {"HANDPOS": item}) for s in (pose, aim))
            out[body] = a[0] if a and a[0] and b and b[0] == a[0] else ""
        else:
            names = []
            for layer in WEARS[slot]:
                bare = drawn(filters, weapons, layers, body, layer, body + "PISTOLBREATH", {})
                on = drawn(filters, weapons, layers, body, layer, body + "PISTOLBREATH", {slot: item})
                if on and on != bare:
                    names.append(on[0])
            out[body] = " + ".join(names)
    return out


def check(listing=False):
    items, weapons, armour, lbe = data(ITEMS)
    filters, stock, layers = load_filters(OUT), load_filters(os.path.join(STOCK, "Filters.xml")), load_layers()
    faults = []
    name_of = lambda i: items.get(i, {}).get("szLongItemName") or items.get(i, {}).get("szItemName", "?")

    # 1. the file is 1.13's with the tables above and nothing else
    if list(filters) != list(stock):
        faults.append("the filters are not 1.13's, in 1.13's order")

    # 2. every number names an item of the right kind
    for name, crit in filters.items():
        for op, tag, negated, how, text in crit:
            if not text and tag != "FILTER":
                faults.append("%s: an empty %s fits everybody" % (name, tag))
            if how != "in":
                continue
            for i in numbers(text):
                if i == 0 or (i in EMPTY_IN_VR and tag == "HELMETPOS"):
                    continue
                r = items.get(i)
                if not r or "Nothing Item" in r.get("szItemName", "") or r.get("usItemClass") in (None, "", "0", "1"):
                    faults.append("%s %s: %d is no item" % (name, tag, i))
                    continue
                c, k = int(r["usItemClass"]), r.get("ubClassIndex") or "0"
                attach = "ATTACHMENT" in tag
                if tag in KIND:
                    good = c == 2048 and armour.get(int(k), {}).get("ubArmourClass", "0") == KIND[tag]
                elif attach:
                    good = r.get("Attachment") == "1" or i in (284, 286, 291) or 1766 <= i <= 1770   # uniforms over a vest, as 1.13 lists them
                elif tag in ("HANDPOS", "SECONDHANDPOS"):
                    good = c & (2 | 4 | 8 | 16 | 64 | 128) or name in ("HasUmbrellaInHand", "HasFlashlightInHand", "HasStunGunInHand") or name.startswith("HasBlunt") or "Shovel" in name or "Crowbar" in name
                elif tag in ("HEAD1POS", "HEAD2POS"):
                    good = c == 32768
                else:
                    good = c == 131072
                if not good:
                    faults.append("%s %s: %d %s is of the wrong kind (class %d)" % (name, tag, i, name_of(i), c))

    # 3. what is drawn for every gun, launcher, blade and piece of armour
    lines = []
    for i, r in sorted(items.items()):
        c = int(r.get("usItemClass") or 0)
        own = i > 2000
        slot = None
        if c in (2, 16):
            slot = "HANDPOS"
        elif c == 2048:
            slot = SLOT_OF_ARMOUR.get(armour.get(int(r.get("ubClassIndex") or 0), {}).get("ubArmourClass", "0"))
        elif c == 32768:
            slot = "HEAD1POS"
        elif c == 131072:
            kind = lbe.get(int(r.get("ubClassIndex") or 0), {}).get("lbeClass")
            slot = "CPACKPOCKPOS" if kind == "3" else None
            if i in WORN["Holster"]["RTHIGHPOCKPOS"]:
                slot = "RTHIGHPOCKPOS"
        if not slot or "Nothing Item" in r.get("szItemName", ""):
            continue
        rocket = c == 16 and r.get("RocketLauncher") == "1"
        seen = {b: "" for b in BODIES} if rocket else look(filters, weapons, layers, i, r, slot)
        if len(set(seen.values())) > 1:
            faults.append("%d %s: the three bodies differ: %s" % (i, name_of(i), seen))
        pic = seen["RGM"]
        lines.append((i, name_of(i), slot, pic))
        if own and not pic and i not in NOT_DRAWN and slot in ("HANDPOS", "HELMETPOS", "VESTPOS", "LEGPOS", "HEAD1POS") and r.get("Attachment") != "1":
            faults.append("%d %s (%s): not drawn" % (i, name_of(i), slot))
        if own and pic in GENERAL_PICTURES and i not in GENERAL:
            faults.append("%d %s: only the general picture %s" % (i, name_of(i), pic))
        if own and pic and i in NOT_DRAWN:
            faults.append("%d %s: drawn (%s), though named as not drawn" % (i, name_of(i), pic))
        # 1.13's own items look as in 1.13, but for the ones moved above
        if not own and slot == "HANDPOS" and not rocket and c == 2 and i != 60 and weapons.get(i, {}).get("ubWeaponClass") != "7" and not pic:
            faults.append("%d %s: a gun of 1.13's is not drawn" % (i, name_of(i)))
    # 4. the tables name what they say: each picture's filter is the one that wins
    for pic, ids in GUNS.items():
        for i in ids:
            if int(items[i]["usItemClass"]) in (2, 16):
                got = look(filters, weapons, layers, i, items[i], "HANDPOS")["RGM"]
                if got != "Has%sInHand" % pic:
                    faults.append("%d %s: meant %s, drawn %s" % (i, name_of(i), pic, got or "nothing"))
    # 5. a gun named beside a picture is drawn with a picture that names it, and not with a general one because it is held
    #    the other way
    named = collections.defaultdict(set)
    for name, crit in filters.items():
        if name.endswith("InHand") and not name.startswith("HasDualRight"):
            for op, tag, negated, how, text in crit:
                if tag == "HANDPOS" and how == "in" and not negated:
                    for i in numbers(text):
                        named[i].add(name)
    for i, n, slot, pic in lines:
        if slot == "HANDPOS" and i in named and pic not in named[i]:
            faults.append("%d %s: named beside %s, drawn %s (TwoHanded %s)" % (i, n, ", ".join(sorted(named[i])), pic or "nothing", items[i].get("TwoHanded", "0")))
    if listing:
        for i, n, slot, pic in lines:
            print("%d\t%s\t%s\t%s" % (i, n, slot, pic or "-"))
    guns = [l for l in lines if l[2] == "HANDPOS"]
    worn = [l for l in lines if l[2] in KIND]
    for label, group in (("guns and launchers", guns), ("helmets, vests and leggings", worn)):
        own = [l for l in group if l[0] > 2000]
        print("%s: %d, drawn %d; V:R's own %d, drawn %d" % (label, len(group), sum(bool(l[3]) for l in group), len(own), sum(bool(l[3]) for l in own)), file=sys.stderr)
    print("1.13's clothes not drawn, as in 1.13: %d" % sum(1 for l in worn if l[0] <= 2000 and not l[3]), file=sys.stderr)
    for f in faults:
        print("FAULT", f)
    print("%d faults" % len(faults), file=sys.stderr)
    return 1 if faults else 0


GENERAL_PICTURES = {"HasPistolInHand", "HasMPistolInHand", "HasSMGInHand", "HasShotgunInHand", "HasSniperInHand", "HasMGInHand",
                    "HasRifleInHand", "HasARInHand"}

if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    what = sys.argv[1] if len(sys.argv) > 1 else "check"
    if what == "make":
        make()
    else:
        sys.exit(check(what == "list"))
