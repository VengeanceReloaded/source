# What is new in Vengeance: Reloaded on 1.13

**Work in progress.** The port is not finished and has not been play-tested by hand yet. Expect bugs and changes
that break saved games.

This page is for players and modders of the 2014 build of Vengeance: Reloaded (V:R). It lists what the port to
current JA2 1.13 adds, what plays differently, and where to find each thing.

How to read it:

- Settings are in `Data-Vengeance\Ja2_Options.INI` unless another file is named. The value given is the one V:R
  ships with.
- **Tested** means the feature has been seen working in the game's scripted test runs. **Not yet tested** means
  it is built but nobody has seen it work. **Partly tested** says which part is still unseen.
- Item names are as the game shows them. Bobby Ray's is the laptop shop.

## Contents

1. [From newer 1.13](#1-from-newer-113): what 1.13 gained after 2014 and now works in V:R
2. [New in V:R](#2-new-in-vr): what V:R itself gained during the port
3. [Changed](#3-changed): what plays differently from the 2014 build
4. [Not in this version](#4-not-in-this-version)
5. [For modders](#5-for-modders)

---

## 1. From newer 1.13

The 2014 build sat on a 1.13 branch of that year. These features came to 1.13 later and V:R's data now reaches
them: sectors, items, shop stock, settings and texts written for Arulco.

### Strategic map and the enemy

- **Enemy helicopters.** The enemy flies raids with helicopters from Burton Airport (N3). When you take N3, the
  airfield at N16 becomes their base. They replace the 2014 build's paratroopers. `ENEMYHELI_ACTIVE = TRUE`.
  Shoot them down with SAM sites you hold or with missiles. *Tested.*
- **Enemy jeeps, tanks and robots.** The enemy buys vehicles and sends them with attack groups; tanks and jeeps
  drive on the battle map. `ENEMY_TANKS_CAN_MOVE_IN_TACTICAL = TRUE`. *Tested.*
- **Enemy supply convoys.** Convoys leave from Burton Airport, or from Burton town (P3) if the airport is lost,
  and travel to the enemy's garrisons. Catch one for its cargo. Scouts, radio operators and covert mercs spot
  them. `STRATEGIC_TRANSPORT_GROUPS_ENABLED = TRUE`, bases `STRATEGIC_TRANSPORT_GROUPS_BASES = N3,P3`.
  *Partly tested: a caught convoy and the round trip were seen; a lost base and the hard levels were not.*
- **Arulco War Office.** 1.13's "Arulco Rebel Command", rewritten for V:R, because here your side is Arulco's
  real government. A laptop site where you set a nationwide directive and town policies and send agents on
  missions. The "War Office" bookmark appears once you have taken on the search for Miguel and hold a sector of a
  town other than Omerta, or once Miguel is found. Town loyalty has a limit per difficulty (80, 70, 60, 50; Omerta
  100) that the War Office's work raises, and grows at 85% of normal speed (1.13: half). `REBEL_COMMAND_ENABLED =
  TRUE`; values in `RebelCommand_Settings.ini`. *Tested.*
- **Kerberus.** Pay the private military company on the laptop, and trained militia arrive a day later at an
  airport you hold: Drassen (B13) or Burton (N3). `PMC = TRUE`. *Tested.*
- **Mines need workers.** A mine's income depends on its workforce, which comes from the town. Mines: B1, D13,
  I3, I14, M10. `MINE_REQUIRES_WORKERS = TRUE`. An email from The Agency explains it when you take your first mine.
  *Tested.*
- **Militia volunteers.** Militia can only be trained from a pool of volunteers that sectors you hold provide.
  `MILITIA_VOLUNTEER_POOL = TRUE`. An email explains it the first time you can train militia. *Tested.*
- **Factories.** Sectors with workshops can produce items for money and time: C13, H2, N7, G2, K4, E9 and the oil
  rigs. `FACTORIES = TRUE`. An email explains it when you take the first such sector. *Tested.*
- **Intel.** A second currency, earned by spies, photos and prisoners. It is spent at the R.I.S. laptop site
  (information, among it the hideouts of V:R's wanted men) and at a black-market dealer in San Mona (C6) who
  takes only intel. `RESOURCE_INTEL = TRUE`; The Agency's email brings the R.I.S. bookmark. *Tested.*
- **Camera and intel photos.** Photograph people and places named as targets and upload the pictures for intel.
  V:R has its own targets. Items: **Camera** (Bobby Ray's) and **Video Camera**. *Tested.*
- **Quest markers.** On the strategic map, press **Q** or the button at the lower edge: "!" marks where to go,
  "?" where someone may be, and a click on the sector gives a short hint. About fifteen of V:R's quests have
  markers. *Tested.*
- **SAM sites can be hacked and repaired.** *Tested at Drassen's SAM (D15) and at N16.*
- **Weather by sector.** Rain in most of Arulco, sandstorms in 13 desert sectors, snow in 21 mountain sectors.
  `ALLOW_RAIN`, `ALLOW_SANDSTORM`, `ALLOW_SNOW = TRUE`. V:R's rain is harsher than 1.13's: rain takes 30% off
  sight and a thunderstorm 60%, and breath comes back 25% and 50% slower (`VISUAL_DISTANCE_DECREASE_RAIN`,
  `BREATH_GAIN_REDUCTION_RAIN` and their thunderstorm keys). *Snow and sandstorms tested; the rain values are not
  yet tested.*
- **Fortifying by plan.** Lay out walls, sandbags and wire on a plan and let mercs build them. *Tested.*
- **Turncoats.** Covert mercs can talk enemy soldiers into changing sides later; on your signal they turn and
  become militia. `COVERT_TURNCOATS = TRUE` in `Skills_Settings.INI`. *Tested.*
- **Smarter enemy.** Enemy medics and officers (`ENEMYROLES = TRUE`), pursuit and ambushes
  (`ENABLE_CHANCE_OF_ENEMY_AMBUSHES = TRUE`), and 1.13's newer AI. *Not yet tested.*
- **New difficulty and Iron Man variants** on the start screen. *Not yet tested as such.*

### Prisoners

- **Prisoners in their cells.** Captured enemies are held in prisons you own and stand in the cells when you
  visit: Tixa (J9), Salinas (G9), Oronegro (B2), Alma (I13), San Mona (D5) and N7. `ALLOW_TAKE_PRISONERS = TRUE`.
  *Tested in B2, G9 and J9.*
- **Captured mercs in Tixa.** Mercs taken prisoner end up in Tixa's cells, their gear in the guards' room, until
  a squad frees them. Positions under `[Tixa]` in `Mod_Settings.ini`. *Tested.*
- **Interrogation.** Question prisoners for intel, ransom or defectors (`PRISONER_*` keys). *Not yet tested.*

### Mercs

- **Disease.** Diseases spread between sectors and people, can be diagnosed and treated, and the W.H.O. laptop
  site reports outbreaks. `DISEASE = TRUE`, `DISEASE_STRATEGIC = TRUE`. Items: **Surgical mask** and **Surgical
  gloves** (Bobby Ray's, the pharmacies in Salinas G9 and O4, the quartermaster under A10), **Plague medicine**,
  **Tetanus medicine** and **Cholera medicine** (Howard, the pharmacies), **Empty PPE Bag** and **PPE Bag**.
  *Tested.*
- **Dynamic opinions.** Mercs form opinions of each other from what happens on the job; the MeLoDY laptop site
  shows them. `DYNAMIC_OPINIONS = TRUE`. *Tested.*
- **Richer backgrounds.** 1.13's newer background properties (smoking, tracking, hacking, taking cover,
  fortifying and others) given to V:R's and 1.13's mercs. Smokers want **Cigars** or **Cuban Cigars** (general
  stores). *Tested.*
- **Painkillers, blood bags and splints.** **Painkiller medicine**, **Empty blood bag**, **Blood bag**, **Medical
  splint**: Bobby Ray's, Howard, the pharmacy in G9. *Tested.*
- **Snakes** bite in 17 swamp sectors. `ALLOW_SNAKES = TRUE`. *Tested.*
- **Light-fingered mercs** pick townspeople's pockets in 73 town sectors. *Tested.*
- **Gear templates.** Save a merc's kit and re-equip from it. *Tested.*
- **I.M.P. sidearm and survival kit** when gear is handed out automatically. *Partly tested: the pistol and
  holster were seen.*
- **New assignments.** Diagnosis and treatment of disease *(tested)*; administration, exploring for items,
  burying the dead, drilling militia *(not yet tested)*.
- **Tracking footprints, sniper focus, spotters, radio operators calling in help,** and rehiring mercs you let
  go. *Not yet tested.*

### Combat and items

- **Soldiers drawn with their gear.** *Tested.*
- **Special computers and books.** Right-click certain computers or bookshelves with an empty hand to hack or read
  them for money, intel or hints. Hacking needs a merc whose background gives a hacking skill; books need only
  wisdom. All 48 of 1.13's objects are in, placed on V:R's maps: Alma's headquarters (H13) and storage (H14),
  Orta's labs (K4, above and below ground), Kingpin's fort (O9), the SAM sites, Burton's bunker, Alma's prison,
  Kingpin's books in San Mona. *Tested.*
- **Driving in battle.** Drive a vehicle on the battle map and choose seats. `ALLOW_DRIVING_VEHICLES_IN_TACTICAL =
  TRUE`. *Tested.*
- **Shields, traps and anti-tank mines.** **Riot Shield**, **Ballistic Shield**, **Bear trap** (Bobby Ray's),
  **TM-62P2 Anti-tank Mine** (Bobby Ray's, TNT). *Tested.*
- **Strela-2** shoulder-fired missiles: **Strela-2** and **Strela-2 Missile**, at Bobby Ray's late in the
  campaign. *Tested in use; the sale not yet seen.*
- **Grenade fragments.** Grenades throw splinters as in 1.13, V:R's own grenades too. *Tested.*
- **1.13's newer item features** (folding stocks, fanning revolvers, belt feeding, new ammunition types) where
  V:R's items have them. *Data checked; not yet seen in a fight.*
- **Roofs collapse, walls keep decals, terrain changes camouflage and noise**; dragging bodies, pushing furniture,
  breaking windows. `ROOF_COLLAPSE = TRUE`. *Not yet tested.*
- **Voice taunts**, extended with V:R's own for the army, militia and civilian groups. *Tested.*

### Towns and shops

- **More shopkeepers.** Town shopkeepers, pharmacies and a quartermaster under A10 stand where V:R's sectors suit
  them. `ALLOW_EXTRA_MERCHANTS = TRUE`. *The San Mona black-market dealer tested; the others not yet.*
- **Loading-screen hints.** 166 hints, reworded for V:R, with new ones on V:R's features and keys.
  `USE_LOADSCREENHINTS = TRUE`. *Partly tested.*

### In the game but off

Switch these on in `Ja2_Options.INI`. V:R's texts are in place for all of them.

- **Mini events.** Small random stories every five to ten days, with choices; 31 of 1.13's, reworded for Arulco
  where needed. `MINI_EVENTS_ENABLED = FALSE`. *Tested with the switch on.*
- **Night raids** by bloodcats, zombies and bandits. `RAID_BLOODCATS`, `RAID_ZOMBIES`, `RAID_BANDITS = FALSE`.
  *Tested with the switch on.*
- **Food and water.** `FOOD = FALSE`. *Not yet tested.*
- **Individual militia**, **enemy generals**, **dynamic dialogue**. `INDIVIDUAL_MILITIA`, `ENEMY_GENERALS`,
  `DYNAMIC_DIALOGUE = FALSE`. *Not yet tested.*

---

## 2. New in V:R

### Interface

- **Zoom on the battle map.** The mouse wheel zooms in around the pointer: 2x from a screen 1024 pixels wide, 3x
  from 1920. Next and previous merc moved to **Ctrl + wheel**. *Not yet tested in its latest form.*
- **Drag the battle map** with the middle mouse button. A short middle click is still 1.13's Look. *Not yet tested
  in its latest form.*

### Militia

- **Militia orders limited by leadership.** On the strategic map a merc gives the militia their marching orders,
  in person, by radio through the squad's radio operator, or from a headquarters job. How many militia one order
  moves (leadership / 5), how soon they set off and whether they refuse to march at known enemies depend on that
  merc's leadership. `ALLOW_MILITIA_STRATEGIC_COMMAND = TRUE`; `MILITIA_STRATEGIC_COMMAND_REQUIRES_MERC = FALSE` switches
  V:R's limits off. *Tested; the lines on the map screen not yet seen on screen.*
- **Merc commanders.** Under the **Militia** assignment, four new lines (none, defensive, balanced, aggressive)
  let a merc command the militia alone: every few hours the commander garrisons, reinforces, attacks or patrols
  within reach, and says so in the message log. *Tested; the menu lines not yet seen on screen.*

### Characters

- **Bubba can be talked down.** Bubba, the invaders' prison boss in Tixa (J9), grants one talk. A merc with a
  good enough Recruit score, or Bull or Buzz, can stand him down, and you choose: hire him ($300 a day, then on
  M.E.R.C.'s list), let him go, or fight. Sparing him costs loyalty, most in Salinas, and locals who hate him
  complain. *Tested, except a hater actually leaving the team.*
- **Iggy's meeting in O3 reworked.** Iggy walks up and opens one conversation himself. A good talker, or Ivan or
  Igor nearby, can hire him for free; a talk that ends without a hire ends in a fight. New voiced lines. *Tested.*
- **Maria in Angel's shop.** Maria stands in Angel's shop in San Mona (C6) from the start and can be hired there.
  Her old rescue is retired until a new quest replaces it. *Tested.*
- **Something new in I10.** Be there early: what your squad finds the first time it arrives can be changed by
  quick action. *Tested.*

### Strategic map

- **Messages from The Agency** explain 1.13's new rules as you meet them: mine workers, militia volunteers,
  factories. The militia website's email (with individual militia on) comes from The Agency too. *Tested, except
  the militia website's email.*
- **A SAM terminal at N16.** V:R's fifth SAM site has its control terminal in the north building, so it can be
  damaged and repaired like the others. *Tested.*
- **Enemy vehicles placed sensibly.** Garrison tanks and jeeps stand on open ground with room to move, and those
  arriving at the map edge face into the map. *Tested.*

### Options

- **Start screen:** **Die Hard** (off by default; asks before the game starts), **Max IMP Characters** (32 by
  default; was a settings key) and **I.M.P. Price** (Constant by default, or Incremental). Defaults in
  `Profiles\UserProfile_Vengeance\Ja2_sp.ini`: `MAX_IMP_CHARACTERS = 32`, `DYNAMIC_IMP_PROFILE_COST = 0`.
  *Partly tested: the price on the I.M.P. site and clicking the Die Hard selector not yet seen.*
- **Sandbags without a shovel.** Filling sandbags needs a **Shovel** in the other hand, as before;
  `SANDBAG_FILLING_NEEDS_SHOVEL = FALSE` lets bare hands do it. *Tested.*

### Saves

- **2014 campaigns load.** A campaign saved in the 2014 build loads and plays on. It opens on the strategic map;
  a fight that was going on is over, and enemies and townspeople are placed afresh. Items on the ground and
  explored areas are kept; broken walls, sandbags, corpses and forced doors are not. Map changes made by the story
  are not re-applied yet, and what the port dropped (poison, paratroopers, mobile militia, drug effects in
  progress) is gone. *Tested with twelve real campaigns from day 29 to day 201; Iggy, Bubba, Pacos, Doc or Manuel
  in a loaded team not yet seen.*
- **The load screen says why** a save cannot load: plain 1.13 saves and saves from earlier builds of this port
  are refused.

### Brought back from the 2014 build

Rebuilt on 1.13 and working as before:

- **Unjam by hand** with the **u** key, or "Unjam" in the item description's menu. The key was 1.13's action
  cursor. *Tested.*
- **Gun pictures show their attachments** in the item description and the map screen's sector inventory: 72
  pictures for nine guns. `EXTENDED_ITEM_IMAGES = TRUE` under `[Extended Options]`. *Tested.*
- **Missing in action.** A.I.M. and M.E.R.C. mercs away on other work can go missing instead of dying, and may
  turn up again; A.I.M. emails the news. `MERCS_CAN_DIE_ON_ASSIGNMENT = FALSE`, `MERCS_CAN_GET_MIA_ON_ASSIGNMENT =
  TRUE`, and the chances under `[Recruitment Settings]`. *Tested; the shaded faces on the A.I.M. and M.E.R.C.
  pages not yet seen.*
- **Old V:R's three settings:** the battle panel without its Uninvolved part
  (`DISABLE_UNINVOLVED_SECTION_IN_BATTLE_PANEL = TRUE`), light vegetation letting tank shells, missiles and HE
  rounds through (`LIGHT_VEGETATION_STOPS_*`), no heat-intolerance penalty on desert nights
  (`HEAT_INTOLERANT_COLD_DESERT_NIGHTS = TRUE`). *Settings tested; their effect in play not yet seen.*
- **Parachute arrival** of new hires, scattered over the sector. *Tested.*
- **Extended panels** with more about the selected merc in the team panel (`Extended_Panels.INI`). *Tested.*
- **The old inventory** works with V:R's starting kits. *Tested, except A.I.M.'s kit buttons.*
- **Slow learners**, **mine foremen and oil rig managers**, **snitch reports with variants**, the **Driver and
  Pilot traits**, **phosphorus grenades**, **V:R's drugs**, a gun's **last-round sound**, the **credits music**,
  and the quests and characters of the 2014 build. *Tested.*

---

## 3. Changed

- **V:R follows 1.13** except for its own traits, characters and story. Where both games had a rule, 1.13's
  now applies: gun wear (three times lower than the 2014 build), weapon dirt (now on), optics bonuses adding up,
  ammunition against vehicles, stat growth, camouflage, covert operations, the AI. Items both games share behave
  as in 1.13; V:R's own drugs keep their effects.
- **Traits.** The Ranger's and the demolition expert's bonuses moved to 1.13's Survival and Throwing traits.
  Shadow, Monk and Tex start camouflaged but their paint wears off like anyone's. Driver and Pilot stay V:R's.
- **The six choices at the start of a game** (new chance to hit, improved interrupts, backgrounds, food,
  inventory costs, enemies drop all) are settings now, the same for every game: `NCTH = FALSE`,
  `IMPROVED_INTERRUPT_SYSTEM = TRUE`, `ENABLE_BACKGROUNDS = TRUE`, `FOOD = FALSE`,
  `INVENTORY_MANIPULATION_COSTS_AP = FALSE`, `DROP_ALL = 0`.
- **Militia.** 1.13's militia command replaces the 2014 build's mobile militia, with V:R's leadership limits
  and merc commanders (section 2).
- **Poison** is replaced by 1.13's diseases; poison resistance became disease resistance.
- **Paratroopers** are replaced by 1.13's enemy helicopters.
- **Bigger limits.** Hired mercs: 254 (was 32), `MAX_NUMBER_PLAYER_MERCS`. Your vehicles: 32 (was 2),
  `MAX_NUMBER_PLAYER_VEHICLES`. Per battle map: 256 each of enemies, militia, creatures and civilians (was 64, 40,
  40, 40), `MAX_NUMBER_*_IN_TACTICAL`. 40 squads. A map's own enemy places still limit the army that starts on it.
  *More mercs and vehicles tested; no test has fought a battle above the old numbers.*
- **Armour.** V:R's own armour takes 1.13's action-point, stealth and aim penalties, and the action points shown
  on worn armour are now really charged, to mercs and enemies alike. V:R's camouflage clothing protects like plain
  cloth. V:R's load-bearing gear no longer wears out. *Tested.*
- **Backgrounds.** 22 characters' wrong backgrounds and several shifted nationalities corrected; five characters
  got the backgrounds written for them. *Tested.*
- **The helicopter** is yours once you hold its sector, and any merc with the Pilot trait can fly it. Skyrider is
  hired where he is found, with no escort. People the helicopter drops off come down 1.13's rope; new hires
  still parachute.
- **Characters merged with 1.13's.** Iggy, Bubba, Joey, Gordon, Darrel, Pacos, Sparky, Doc and Manuel are now
  1.13's character of the same name, keeping V:R's place, script and lines. Sparky is still hired on the spot and
  appears on M.E.R.C.'s list after leaving the team. *Tested.*
- **Hiring.** John Kulba is a M.E.R.C. merc from the start; Spooky is on M.E.R.C. again once the conditions are
  met.
- **Kingpin's hitmen** are 1.13's six again; Iggy is no longer one of them. V:R's wanted men are Slay, Mendax,
  the Dentist and Morris.
- **Loading hints** reworded and extended (section 1).
- **Script fixes** in several characters' lines and reactions.

---

## 4. Not in this version

Some of the 2014 build is replaced by 1.13's own systems (mobile militia, paratroopers, poison, V:R's AI and
chance-to-hit changes), some dropped (extra aiming clicks for pistols and SMGs, red tracers, Skyrider's escort),
and a few things wait for new content (Maria's rescue and Kingpin's bounty on her). The full list, with reasons:
[dropped.md](dropped.md).

---

## 5. For modders

- **New executable, new data branch.** The data is the `vengeance` branch of `vr_gamedir`, copied over a 1.13
  game folder. It does not suit the 2014 executable.
- **Character numbers.** V:R's own characters moved from borrowed 1.13 slots to their old number plus 500 (550 to
  719); new characters start at 720, up to 999. The nine merged characters use 1.13's numbers: Iggy 68, Bubba 50,
  Joey 90, Gordon 103, Darrel 73, Pacos 114, Sparky 224, Doc 228, Manuel 229. Civilian groups are at their old
  number plus 100 (131 to 137).
- **Old maps** (before format 8.0) are converted as they load.
- **Profile tags** in `MercProfiles.xml`: `<VRStartCamoJungle>` and its urban, desert and snow kin (starting
  paint), `<VRLevelGrowth>` (slow learners), `<VRKeepsOnSlot>` and its kin (gear a character will not take off),
  and talk values read from XML for every profile.
- **Drugs.xml** takes a `<delay>` for effects that start later, and V:R adds five effect kinds (sight, tunnel
  vision, interrupts, blindness, stealth).
- **Phosphorus:** an explosive tagged `<PhosphorusGrenade>` burns.
- **Enemy helicopter bases:** `ENEMYHELI_SECOND_BASE_X`, `_Y` and `_PARKPOSITION` in `Mod_Settings.ini`.
- **The map editor** can place any graphic of any V:R tileset, plus 1.13's snow and mining tiles, on any map:
  TAB in a selection window steps through the extra tilesets, SHIFT+RIGHT on the ground and water buttons through
  their textures, and the extra fences and roads are in their windows. Sandbags, wire and the wooden wall can be
  built in every sector.
- The list of what the port leaves out: [dropped.md](dropped.md). How the code is laid out: [overview.md](overview.md).
