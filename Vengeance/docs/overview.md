# Vengeance: Reloaded on 1.13

Vengeance: Reloaded (V:R) is a total conversion of Jagged Alliance 2. Its last build was made from a 2014 branch of 1.13. This branch re-applies V:R onto current 1.13: where 1.13 has a feature of its own, 1.13's is normally used, and V:R's code covers only what 1.13 cannot do or V:R's data cannot say.

What is new against the 2014 build, for players: [changelog.md](changelog.md). What the port leaves out: [dropped.md](dropped.md). Fixes that suit plain 1.13 too: [upstream.md](upstream.md).

## Layout

- V:R's code lives in `Vengeance/`. Everything outside it is 1.13 and stays close to it, so that merges stay cheap.
- 1.13's files get only hooks: a call into `Vengeance/` or a changed value, with a `// VR:` comment saying why.
- There is no `#ifdef` for V:R; this branch always builds V:R.
- 1.13's save version, enum values and ID ranges are not touched. V:R's numbers are added clear of them.
- V:R's texts are in `VRText`, not in 1.13's positional tables in `i18n/`.

List the hooks:

    git grep -n "// VR:" -- ':!Vengeance'

## Releases

`.github/workflows/vr-release.yml` builds the game and the map editor, packaged as `JA2_Vengeance.exe` and `MapEditor_Vengeance.exe` (old V:R's names), packs them with the `vengeance` branch of V:R's data (or its tag of the same name) and publishes it as a pre-release, together with a second archive of the 1.13 data in `gamedir` at the same commit and a third, optional one with the debug symbols (`JA2.pdb`, `JA2MAPEDITOR.pdb`, under the names the linker recorded); a `vr-YYYY.MM.DD` tag pushed here starts it, or a manual run; 1.13's `v*` tags do not. `Vengeance/ci-version.sh` names the build: the version line reads `JA2 Vengeance: Reloaded <date> (<code name>) <commit> on 1.13 <commit>`, the code name coming from `Vengeance/codename.txt`. 1.13's own `release.yml` stays off in this repository. The release text is `.github/vr-release-notes.md`.

## Modules

Names are without the `VR` prefix.

| Subject | Modules |
|---|---|
| Quests and scenes | `Story` dispatches 1.13's story events to the quest files; `StoryNumbers` quest, fact and action numbers; `Quests` quest numbers above 55 in scripts, quest names; `Facts` facts worked out on request; `Conman` the Conman affair; `Mendax` Mendax and Weekly Leaks; `Gordon` Gordon's quest; `Morris` the execution in I10; `Iggy`, `Bubba` their one-talk meetings; `Meeting` what those two share |
| Characters | `Profiles` profile numbers, conversion of old maps; `ProfileID` the two-byte profile number; `ProfileLists` buddy and hated lists; `ProfileOpinions` compact opinion tables; `Roles` roles once borrowed from 1.13 slots; `SpecialEnemies` bosses; `Exec` Exec's relapse; `Missing` mercs missing in action; `Growth` slow learners; `TalkValues` talk values from XML; `KeepsOn` gear a character will not take off; `StartCamo` starting camouflage; `Faces` face numbers above 255 |
| Traits and driving | `Traits` Driver and Pilot; `Driving` drivers; `Pilot` the player's helicopter; `VehicleList` more vehicles; `VehicleArrival` where enemy vehicles enter a map; `TankPlaces` places for tanks and jeeps |
| Militia and strategy | `MilitiaCommand` orders limited by leadership; `MilitiaCommander` mercs who command by themselves; `Convoys` bases of enemy convoys; `EnemyHeli` bases of enemy helicopters; `Artillery` allied artillery; `Foremen` mine foremen, rig managers; `Facilities` facility rules; `CommandOffice` the Arulco War Office (1.13's Rebel Command); `NewRules` emails about workers, volunteers and factories |
| Civilian groups | `CivGroups` group numbers; `CivSides` groups that fight each other; `SightingLists` sightings per side; `KingpinFort` the fort in O9; `CivVoices` voices, taunts and quote files |
| Items and combat | `Items` phosphorus, last-round sounds; `Drugs` V:R's drug effects; `Sandbags` filling sandbags; `Unjam` unjamming by hand; `Inventory` old inventory and attachment systems; `GunPictures` pictures showing attachments; `Arrival` parachute arrival |
| Interface and sound | `ExtendedPanels` more merc data in the team panel; `Interface` own pictures and texts; `ViewDrag`, `Zoom` tactical view; `StartScreen`, `GameOptions` options; `Files` laptop files; `Intel` photo and intel targets; `SnitchLines` snitch reports; `Music` credits music; `Text` V:R's strings |
| Tiles and maps | `TilePool`, `TilePoolEditor`, `TilePoolList`, `TilePoolData.inc` graphics of all tilesets on every map; `SamTerminal` the terminal in N16; `MapItems` items in old maps; `MapBatch` batch runs of the map editor |
| Saves | `SaveGame` save version, own blocks; `OldSave*` loading 2014 campaigns; `LoadNotes` why a load failed |
| Test driver | `Test` runs a script given with `-VRTEST:<script>`; its steps are in `VRTest.h`. More steps: `CommandOfficeTest`, `ComputerTest`, `EnemyHeliTest`, `MiniEventTest`, `OldSaveTest`, `PortedTest`, `SectorTest`, `SweepTest`, `UnseenTest` |

`tools/` holds offline scripts: generators for the tile pool and the old save layouts, script checks, and `profileid_*`, which finds declarations that cut a profile number to one byte. Rerun those after merging 1.13.

## Saves

- V:R has a save version of its own (`VRSaveGame.h`, now 14) in the last byte of the header's filler. 1.13's `SAVE_GAME_VERSION` keeps its meaning.
- V:R's data follows in blocks after everything 1.13 saves. A new block goes at the end, with a new V:R version.
- Campaigns from the 2014 build load and play on. They are recognised by 1.13's save version 151 without a V:R version, read by readers of the old layout and translated into today's numbers. They open on the strategic map.
- Plain 1.13 saves do not load, nor do port saves older than version 14. The load screen says why.
- V:R's saves, maps and scripts need not work in plain 1.13.

## What files contain

| File | Numbers |
|---|---|
| Tileset table, map files, tile numbers in XML and Lua | 1.13's tile types. In memory many are higher, because the pool's types stand between them |
| Pool tile in a map | type byte 255, with its pool number in a list at the end of the file. A map without pool tiles is as 1.13 writes it |
| Pool tile in a save | 1000 plus its pool number |
| Maps older than format 8.0 | old V:R's profile and civilian group numbers, converted on loading |
| Maps in format 8.0, NPC scripts, XML | V:R's current numbers |
| Quest in an NPC script | a marker in the record says that the quest byte is a plain number |

# Special numbers

V:R never gives a 1.13 number a new meaning. Checks in `VRStoryNumbers.h` stop the build when 1.13 grows into V:R's ranges.

## Profiles

The limit is 1000 (`NUM_PROFILES`).

| Number | Meaning |
|---|---|
| 200 | `NO_PROFILE`; never a character |
| 255 | "none" in the buddy and hated lists of `MercProfiles.xml` (as is -1) and as "NPC to trigger" in a script |
| 0, 1 | special targets as "NPC to trigger" in a script; ordinary characters elsewhere |
| 160 to 163 | vehicles, tied to 1.13's code |
| 550 to 719 | V:R's own characters and vehicles: old slot plus 500 |
| 660, 662 | the Pickup, the Jeep |
| 550, 663, 664, 678 | extra I.M.P. slots |
| 720 up | free for new V:R characters |
| 50, 68, 73, 90, 103, 114, 224, 228, 229 | Bubba, Iggy, Darrel, Joey, Gordon, Pacos, Sparky, Doc, Manuel: one character with 1.13's, on 1.13's number |

## Story

| Kind | 1.13 | V:R |
|---|---|---|
| Quests | 0 to 27 | 130 to 133; 140 to 142 copies of 1.13 quests for V:R's characters |
| Facts | 0 to 430 | 510 to 609; 610 to 623 copies; 624 to 640 newer. Limit 700 |
| NPC actions | 0 to 701 | 800 to 816; 820 to 832 copies; 833 to 838 newer |
| History entries | 0 to 80 | 200 to 206 |
| Email records | 0 to 269 | from 1233 (old record plus 1000) |
| Email senders | 0 to 52 | 400 to 402 |

Nothing uses action 806 or facts 516 and 603.

## Other

| Kind | V:R's numbers |
|---|---|
| Traits | Driver 24 (minor), Pilot 25 (major) |
| Civilian groups | 131 to 137 (old number plus 100); 16, the Traconian army |
| Dealers | 38 Hank, 39 TNT |
| Drug effects | 15 stealth, 16 blindness, 17 interrupts, 18 tunnel vision, 19 sight |
| `bMercStatus` | -9 missing and alive, -10 missing and dead, -11 missing for ever |
| Quest items | 3012 Morris's head, 3028 the sample, 3029 Mendax's head, 3030 Mission Briefing, 3038 MLRS and 3039 SCUD authorisation |
| Player's vehicles | up to 32; 100 vehicles of all sides at once |
| Tile pool | numbers from 1, listed in [tilesets/pool.tsv](tilesets/pool.tsv); a number is never changed or reused |
| Tile cache | starts at 63900 (36000 in 1.13), past the longer tile list |
