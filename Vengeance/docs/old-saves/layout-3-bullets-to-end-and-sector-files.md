# Old V:R saves, part 3: the blocks after Vehicle Information, and the map temp files

> Read from the 2014 source, today's source and 13 real old saves. `../../tools/oldsave_reader.py` walks this
> layout. File:line citations may have moved since; `source/` is the 2014 source, `vr/` this repository.

Scope: loading 2014 V:R saves (1.13 save version 151 = SNITCH_TRAIT_EXTENDED, V:R byte 0) through a
"V:R version 0" path in `LoadSavedGame` (`Ja2\SaveLoadGame.cpp`), with
`guiCurrentSaveGameVersion = 151`.

Trees: **old** = the 2014 source (writer `SaveGame`, `source\SaveLoadGame.cpp:3905-4229`).
**new** = this repository (reader, `vr\Ja2\SaveLoadGame.cpp:7085-7857`). Both exes are 32-bit, so struct
layouts below are 32-bit.

## 0. How this was checked against real saves

A script parses every
block from the end of Vehicle Information to the end of file with the **old** writer's layout. Run on
all 13 files, it finds one start offset per save from which the chain ends
exactly at EOF. For `SaveGame01.sav` every block boundary equals the old exe's own log
`LoadGameFilePos 8.txt` (Vehicle Information ends 17793498, Encyclopedia ends
17958770; 824 campaign incidents fill the rest), so **the unknown save of that log is SaveGame01.sav**
(SaveGame11.sav is a near copy).

Old block sizes (constant in all 13 saves unless noted):

| Block | Old bytes | Contents seen in the 13 saves |
|---|---|---|
| Bullet | 4 | count 0 in all |
| Physics | 4 | count 0 in all |
| Air Raid | 132 | no raid in progress, sRaidSoldierID = -1 |
| Team Turn | 272 | ubOutOfTurnPersons 0 in all |
| Explosion | 488 | queue 0, explosions 0 in all |
| Creature Spreading | 17 | all zero (no lair) |
| Strategic Status | 16124 | VIP bytes (old padding) are 0 |
| Strategic AI | 6054 | 97 garrisons, 29 patrols, SAI version 29, first 4 padding bytes 0 |
| Lighting | 0 | nothing written |
| Watched Locs | 3810 | |
| Item cursor | 64 (3 + empty OBJECTTYPE 61) | never active; soldier byte 254 (= old NOBODY) in three saves; one inactive cursor still holds item 320 |
| Civ quotes | 4160 | |
| Backed-up NPC info | 255 + 2000 per backed-up profile | 2, 3 or 16 profiles (58-73, 84, 97, 157) |
| Meanwhile defs | 136 | NPC byte 75 or 0 |
| Schedules | 1 + 52·n | n = 0..11 |
| Extra vehicle info | 10 | groups 50..59 |
| Contract renewal | 153 (38·4+1) | 0 renewals |
| Leave list | 190 (38 flags + 38·4) | no lists; owner ids 200 or 3 |
| Bobby R (new way) | 4 | 0 orders |
| Dealtar postal | 12 + 24/shipment + 4/package | 0, 1 or 5 shipments |
| New merc profiles | 3060 (255·12) | |
| New-system merc profiles | 1530 (6·255) | |
| Lua global | 8000 | all 1000 entries zero in every save |
| Save data | 5 | |
| New email data | 48000 | |
| Hidden towns | 150 | |
| Briefing room | 24480 | |
| Encyclopedia | 16001 | |
| Campaign stats | 260 + 212·incidents | 55..824 incidents |
| Current incident | 212 | |

The JA25 blocks are not in any old save (`JA2UB` undefined in the old writer, `source\SaveLoadGame.cpp:4121-4136`)
and the new reader skips them too (`vr\Ja2\SaveLoadGame.cpp:7550-7578`, same `#ifdef`).

Soldier numbers. Old: TOTAL_SOLDIERS 254 = 32 mercs + 6 vehicles + 64 + 40 + 64 + 40 + 8 planning,
NOBODY = 254 (`source\Tactical\Overhead Types.h:278-299,34`). New: 254 + 32 + 4·256 = 1310, NOBODY = 1310
(`vr\Tactical\Overhead Types.h:280-302,489`). Every saved soldier number needs the old-slot to new-slot map
that the soldier-structure audit defines; old NOBODY 254 and 0xFF/0xFFFF go to NOBODY.

Profiles: old NUM_PROFILES 255 (`source\Tactical\soldier profile type.h:8`), new 1000 (`vr\...:8`); NO_PROFILE stays 200.

## 1. Bullet Information

- Old: `SaveBulletStructureToSaveGameFile`, `source\Tactical\bullets.cpp:578` — UINT32 count + count·sizeof(BULLET).
- New: `vr\Ja2\SaveLoadGame.cpp:7120` (>=24) → `LoadBulletStructureFromSavedGame`, `vr\Tactical\bullets.cpp:599`.
- Bytes match while the count is 0, which it is in all 13 saves. BULLET's firer id became a SoldierID, so a
  non-zero count would misread.
- Minimal change: for VR0, read the count; if it is not 0, skip count·(old sizeof BULLET) and clear the table. Bullets only exist mid-flight.
- Remap: none. **Reads correctly** (count 0).

## 2. Physics table

- Old: `SavePhysicsTableToSaveGameFile`, `source\TileEngine\physics.cpp:2693` — count + REAL_OBJECT::Save each.
- New: `vr\Ja2\SaveLoadGame.cpp:7141` → `LoadPhysicsTableFromSavedGame`, `vr\TileEngine\physics.cpp:2864`.
- Count 0 in all saves, so **reads correctly**. A thrown object in flight would carry an OBJECTTYPE and an owner
  (layout changed); for VR0, treat count != 0 as "discard" (best done by failing over to a clean table; it never happens in practice).

## 3. Air Raid

- Old: `SaveAirRaidInfoToSaveGameFile`, `source\Tactical\Air Raid.cpp:1309`; struct at `:81-124`, 132 bytes; always writes `sRaidSoldierID = -1` (`:1356`).
- New: `vr\Ja2\SaveLoadGame.cpp:7162` → `LoadAirRaidInfoFromSaveGame`, `vr\Tactical\Air Raid.cpp:1369`; struct `:77-120`, also 132 bytes
  (ubAttackerID became SoldierID, which only swaps bytes 79-83, used only when a raid soldier exists).
- **Diverges in meaning:** the old -1 reads as SoldierID 0xFFFF, which is not NOBODY (1310), so `:1405-1407` does
  `gpRaidSoldier = sRaidSoldierID`, i.e. `MercPtrs[65535]` (`vr\Tactical\Overhead Types.h:416`), and then writes ten fields
  through that pointer. Out-of-bounds read and write on every old save.
- Fix: VR0 branch before the test: `if (sRaidSoldierID >= 254 /*old NOBODY*/ ) sRaidSoldierID = NOBODY;` (the old writer never stores anything else).
- Remap: AirRaidDef sector x/y/z only if sectors moved (they did not).

## 4. Team Turn Info

- Old: `SaveTeamTurnsToTheSaveGameFile`, `source\Tactical\TeamTurns.cpp:2699` — UINT8 gubOutOfTurnOrder[246] + 26-byte TEAM_TURN_SAVE_STRUCT (`:118-129`: UINT8, INT16, INT16, BOOL, BOOL, UINT8, filler 16) = 272.
- New: `vr\Ja2\SaveLoadGame.cpp:7182` → `LoadTeamTurnsFromTheSavedGame`, `vr\Tactical\TeamTurns.cpp:2619` — UINT16[1310] + 26-byte struct of UINT16/SoldierID (`:111-122`) = 2646.
- **Diverges at the first byte** (2646 vs 272; everything after shifts).
- Fix: VR0 reads 246 bytes + the old struct, maps each id through the slot map (255 = END_OF_INTERRUPTS stays 255),
  widens InterruptOnlyGuynum / sWhoThrewRock / ubLastInterruptedGuy (old NOBODY 254 → NOBODY). Simplest safe alternative:
  skip 272 bytes and reset interrupts (ubOutOfTurnPersons is 0 in all saves).
- Side note (new code, not the old save): new END_OF_INTERRUPTS is still 255 (`vr\Tactical\TeamTurns.cpp:94`), which is now also a valid soldier number.

## 5. Explosion Table

- Old: `SaveExplosionTableToSaveGameFile`, `source\TileEngine\Explosion Control.cpp:4664` — UINT32 queue count, 40 × 12-byte ExplosionQueueElement, UINT32 explosion count + EXPLOSIONTYPE each.
- New: `vr\Ja2\SaveLoadGame.cpp:7203` → `LoadExplosionTableFromSavedGame`, `vr\TileEngine\Explosion Control.cpp:5121`. Same queue layout.
- **Reads correctly** while the explosion count is 0 (all saves). EXPLOSION_PARAMS.ubOwner became SoldierID
  (`vr\TileEngine\Explosion Control.h:14-28`), so live explosions would misalign: VR0 should skip and drop them if count != 0.
- Queue entries hold world-bomb indices of the loaded sector; harmless when the sector is reloaded.

## 6. Creature Spreading

- Old: `SaveCreatureDirectives`, `source\Strategic\Creature Spreading.cpp:1808` (4+4+4+1+4 = 17).
- New: `vr\Ja2\SaveLoadGame.cpp:7225` (>=27) → `LoadCreatureDirectives`, `vr\Strategic\Creature Spreading.cpp:2123`; destroyed-lair field read at >=82.
- **Reads correctly.** giLairID / giDestroyedLairID index the lair list from the Lua/XML creature setup; remap only if V:R's lair list changed. All saves hold 0.

## 7. Strategic Status (STRATEGIC_STATUS)

- Old: `SaveStrategicStatusToSaveGameFile`, `source\Strategic\Strategic Status.cpp:31`; struct `source\Strategic\Strategic Status.h` (16124 bytes, MAXITEMS 16001 both trees).
- New: `vr\Ja2\SaveLoadGame.cpp:7247` → `LoadStrategicStatusFromSaveGame`, `vr\Strategic\Strategic Status.cpp:46`. The new struct only turns 2 of the 70 padding bytes into usVIPsTotal/usVIPsLeft; same size.
- **Reads correctly.** VIP bytes are 0 in every save, and 151 < ENEMY_VIPS (154), so `InitVIPSectors()` runs (`:53-57`): **new state** — enemy generals get placed. Decide whether V:R wants that feature on for converted games.
- Remap: `fWeaponDroppedAlready[MAXITEMS]` is indexed by item number → item map. `ubStandardArmyGunIndex` indexes the army gun tables (remap if those tables changed). Kill counters, reputation, flags unchanged.

## 8. Strategic AI (garrisons, patrols, queen's decisions, ARMY_COMPOSITION)

- Old: `SaveStrategicAI`, `source\Strategic\Strategic AI.cpp:3402`: 144-byte header (… gfUseAlternateQueenPosition, 97 padding bytes, `SAI_PADDING_BYTES` `:223`), 60 × ARMY_COMPOSITION (20), 50 × PATROL_GROUP (20), 256 × GARRISON_GROUP (14), patrol-denied bytes (giPatrolArraySize), garrison-denied bytes (giGarrisonArraySize).
- New: `vr\Ja2\SaveLoadGame.cpp:7267` → `LoadStrategicAI`, `vr\Strategic\Strategic AI.cpp:3765`. Reads giTotalRecruitsInTraining (4 bytes) unconditionally, but padding shrank 97→93 (`:219`), so the header is the same 144 bytes. Structs identical (`Strategic AI.h` diff empty).
- **Reads correctly**, with two conditions verified:
  - giTotalRecruitsInTraining comes from old padding = 0 in every save.
  - `:3846-3849` forces `giGarrisonArraySize = iOrigGarrisonArraySize` when the saved size is smaller, and then reads that many "garrison reinforcements denied" bytes, which would shift every later block. The new data has 97 garrisons and 29 patrols (`gamedir-vr\Data-Vengeance\TableData\Army\GarrisonGroups.xml`, `PatrolGroups.xml`), equal to all saves. **Keep them equal**, or add a VR0 guard that reads the saved count of denied bytes.
- Remap: garrison/patrol ubSectorID (sector numbers, unchanged), ubComposition (index into the saved gArmyComp, self-consistent), ubGroupID/ubPendingGroupID (strategic group ids from the groups block; consistent if that block keeps ids).
- gArmyComp from the save replaces the XML compositions (as in 1.13).

## 9. Lighting Effects

- Old writer writes nothing (body commented out, `source\TileEngine\LightEffects.cpp:306-347`); new reader reads only below version 76 (`vr\TileEngine\LightEffects.cpp:339`). **Absent in 151, skipped.** Lights live in the l_ temp files (section 33).

## 10. Watched Locs

- Old: `SaveWatchedLocsToSavedGame`, `source\SaveLoadGame.cpp:7637`: TOTAL_SOLDIERS·3 × sizeof(INT16) of the INT32 array (a 1.13 bug: half the array), then 3 byte arrays = 254·3·5 = 3810.
- New: `vr\Ja2\SaveLoadGame.cpp:7307` → `vr\Ja2\SaveLoadGame.cpp:9627`: 1310·3·5 = 19650.
- **Diverges** (reads 15840 bytes too many).
- Fix: VR0 skips 3810 bytes and clears the watched locations (they are per-soldier tactical memory; the saved INT32 halves are garbage anyway).

## 11. Item cursor

- Old: `SaveItemCursorToSavedGame`, `source\Tactical\Interface Items.cpp:12878` → `ITEM_CURSOR_SAVE_INFO::Save`, `source\SaveLoadGame.cpp:1080`: 3 bytes (UINT8 soldier, slot, active) + OBJECTTYPE.
- New: `vr\Ja2\SaveLoadGame.cpp:7327` → `ITEM_CURSOR_SAVE_INFO::Load(CHAR8**)`, `vr\Ja2\SaveLoadGame.cpp:1157`: `SIZEOF_ITEM_CURSOR_SAVE_INFO_POD` = 4 bytes (SoldierID) (`vr\Tactical\Interface Items.h:154-175`).
- **Diverges by 1 byte**, and the soldier byte (254 = old NOBODY) would become a soldier pointer.
- Fix: VR0 reads 3 bytes, maps the soldier (254 → NOBODY), then `OBJECTTYPE::Load`. The cursor was never active in any save; resetting it (gpItemPointer = NULL) is enough.
- OBJECTTYPE itself is byte-compatible (5-byte POD + count + 48-byte ObjectData + attachments); ObjectData.ubImprintID is now a two-byte ProfileID over old imprint + old endOfPOD (seen 0) (`vr\Tactical\Item Types.h:495-553`): remap usItem and imprint profile.

## 12. Civ Quote System

- Old `source\Tactical\Civ Quotes.cpp:1082`, new `vr\Ja2\SaveLoadGame.cpp:7347` → `vr\Tactical\Civ Quotes.cpp:1077`. NUM_CIV_QUOTES is the same enum length in both (V:R's removed named entries were explicit numbers). 1040 × 4 bytes.
- **Reads correctly.** Contents are marked "not used".

## 13. Backed up NPC Info

- Old: `SaveBackupNPCInfoToSaveGameFile`, `source\TacticalAI\NPC.cpp:3553`: for each of 255 profiles a flag byte, plus 50 × 40-byte NPCQuoteInfo when set. These are the original scripts of recruited RPCs (`BackupOriginalQuoteFile`, `source\TacticalAI\NPC.cpp:404-458`).
- New: `vr\Ja2\SaveLoadGame.cpp:7367` → `LoadBackupNPCInfoFromSavedGame`, `vr\TacticalAI\NPC.cpp:3572`, loops NUM_PROFILES = 1000 (`:3581-3584`). NPCQuoteInfo still 40 bytes; V:R splits the trigger NPC into low byte + the old filler byte (0).
- **Diverges after the 255th flag** (reads 745 extra flags out of the next blocks).
- Fix: VR0 loops 255 profiles (like the NUM_PROFILES_v111 branch), stores each entry at the remapped profile.
- Remap inside records: ubTriggerNPC (profile), sRequiredItem/usGiftItem (items), usFactMustBeTrue/False and usSetFactTrue (facts), ubQuest/ubStartQuest/ubEndQuest (quests), sRequiredGridNo/usGoToGridNo (gridnos of the converted maps).
  The records must also line up with the **new** script file of that NPC record for record. Simpler and safer: drop the backups and copy only the "said" flags onto the new script if its record numbering is unchanged.

## 14. Meanwhile definitions

- Old: `SaveMeanwhileDefsFromSaveGameFile`, `source\SaveLoadGame.cpp:8945`: 17 × 8 bytes (ubNPCNumber UINT8).
- New: `vr\Ja2\SaveLoadGame.cpp:7388` → `LoadMeanwhileDefsFromSaveGame`, `vr\Ja2\SaveLoadGame.cpp:10794`: 17 × 10 bytes (ProfileID, `vr\Strategic\Meanwhile.h`).
- **Diverges** (34 bytes too many).
- Fix: VR0 reads 17 old 8-byte records and widens ubNPCNumber through the profile map (saves hold 75 and 0). NUM_MEANWHILES is the same.
- The meanwhile in progress also sits in the general-info block (another part).

## 15. Schedules

- Old: `SaveSchedules`, `source\Strategic\Scheduling.cpp:576` → `SCHEDULENODE::Save`, `:509`: count byte + 52-byte nodes (UINT8 ubSoldierID).
- New: `vr\Ja2\SaveLoadGame.cpp:7414` → `LoadSchedulesFromSave`, `vr\Strategic\Scheduling.cpp:363`: raw `sizeof(SCHEDULENODE)` = 56 (SoldierID, `vr\Strategic\Scheduling.h:66-81`).
- **Diverges** whenever a save holds schedules (0..11 in the real saves).
- Fix: VR0 reads `_OLD_SCHEDULENODE_PRE_ITS` (exactly the old 52-byte layout, `vr\Strategic\Scheduling.h:56-65`) and uses the existing `operator=`; map ubSoldierID.
- Schedules belong to the **currently loaded sector** only; usData1/usData2 are gridnos of the old map and the IDs link to placements.
  If that sector is reloaded from the new map, discard them (`DestroyAllSchedulesWithoutDestroyingEvents`) and let the new map's schedules load.

## 16. Extra Vehicle Info (vehicle movement groups)

- Old: `NewSaveVehicleMovementInfoToSavedGameFile`, `source\Tactical\Vehicles.cpp:2430`: 10 bytes (MAX_VEHICLES 10).
- New: `vr\Ja2\SaveLoadGame.cpp:7435` (>=84) → `NewLoadVehicleMovementInfoFromSavedGame`, `vr\Tactical\Vehicles.cpp:2691`, which first reads a count byte (`VRLoadVehicleGroupCount`, `vr\Vengeance\VRVehicleList.cpp:196`; `ubCount < MAX_VEHICLES` fails).
- **Diverges**: old byte 50 is read as the count and every later byte shifts by 1.
- Fix: in `VRLoadVehicleGroupCount`, if `gubVRLoadingSaveGameVersion < VR_SAVE_VEHICLE_GROUPS`, `assign(MAX_VEHICLES, 0)` without reading. Group ids 50..59 refer to the groups block.

## 17. Contract renewal

- Old: `SaveContractRenewalDataToSaveGameFile`, `source\Strategic\Merc Contract.cpp:96`: giMAXIMUM_NUMBER_OF_PLAYER_SLOTS (ini; 38 in these saves) × 4 bytes + count byte.
- New: `vr\Ja2\SaveLoadGame.cpp:7471` → `vr\Strategic\Merc Contract.cpp:116`: the new ini's slot count × 6 bytes (ProfileID, `Merc Contract.h:18-23`).
- **Diverges.**
- Fix: VR0 reads 38 × {UINT8 profile, 3 filler} + 1. 38 is the old player-slot count; derive it from the old tactical team ranges if another old ini could have been used. Map profiles; 0 renewals in all saves.

## 18. Leave List

- Old: `SaveLeaveItemList`, `source\Strategic\Map Screen Interface.cpp:6533`; NUM_LEAVE_LIST_SLOTS = CODE_MAXIMUM_NUMBER_OF_PLAYER_SLOTS = 38 (`:80`): 38 × (flag [+count + OBJECTTYPEs]) + 38 × UINT32 owner profile.
- New: `vr\Ja2\SaveLoadGame.cpp:7491` → `LoadLeaveItemList`, `vr\Strategic\Map Screen Interface.cpp:6952`, with 254+32 = 286 slots.
- **Diverges.**
- Fix: VR0 loops 38 slots. Map owner profile ids (UINT32; 200 = none) and the items of any list.

## 19. Bobby R mail orders (new way)

- Old `source\Laptop\BobbyRMailOrder.cpp:2875`, new `vr\Ja2\SaveLoadGame.cpp:7511` (>=85) → `vr\Laptop\BobbyRMailOrder.cpp:3054`. Same 824-byte NewBobbyRayOrderStruct.
- **Reads correctly** (0 orders in all saves). Remap usItemIndex/usBobbyItemIndex and ubDeliveryLoc if any.

## 20. Dealtar's airport shipments

- Old `CPostalService::SaveShipmentListToSaveGameFile`, `source\Laptop\PostalService.cpp:853`; new `vr\Ja2\SaveLoadGame.cpp:7531` (header version >= 106) → `vr\Laptop\PostalService.cpp:815`. Save structs identical (12-byte header, 24-byte shipment, 4-byte package).
- **Reads correctly.** SaveGame12 holds 5 shipments in transit, SaveGame04 one (to destination 5, method 0).
- Remap: package usItemIndex (items). usDestinationID indexes `ShippingDestinations.xml`, identical in old and new data (same MD5). Arrival is a strategic event in the events block.

## 21. Ja25 blocks

**Absent in 151, skipped** (`#ifdef JA2UB` on both sides).

## 22. Mercs Profiles ("Load Mercs Profiles")

- Old: `SaveNewMercsToSaveGameFile`, `source\Laptop\mercs.cpp:344`: CONTITION_FOR_MERC_AVAILABLE[255] × 12 bytes.
- New: `vr\Ja2\SaveLoadGame.cpp:7582` (>=113) → `LoadNewMercsFromSavedGame`, `vr\Laptop\mercs.cpp:350`: [1000] × 14 bytes (ProfilId became ProfileID, `vr\Laptop\mercs.h:49-62`).
- **Diverges** (reads 10940 bytes too many).
- Fix: VR0 reads 255 old 12-byte records into a temporary array, widens ProfilId through the profile map, then runs the existing match loop (it copies only NewMercsAvailable/StartMercsAvailable onto the XML table, so the new MercAvailability.xml stays authoritative).

## 23. New System Mercs Profiles

- Old: `SaveNewSystemMercsToSaveGameFile`, `source\Tactical\Soldier Profile.cpp:375`: 6 × 255 one-byte ids, in the order AIM, MERC, **NPC, RPC**, Vehicle, IMP.
- New: `vr\Ja2\SaveLoadGame.cpp:7599` (113 <= v < 180) → `LoadNewSystemMercsFromSaveGame`, `vr\Tactical\Soldier Profile.cpp:245`: 6 × 1000 bytes, assigned in PROFILETYPE order AIM, MERC, **RPC, NPC** (an inherited 1.13 swap), and it overwrites `gMercProfiles[i].Type`.
- **Diverges** (reads 4470 bytes too many).
- Fix: VR0 skips 1530 bytes and leaves the profile types from the new XML; no game state is lost.

## 24. Lua Global System

- Old `source\Strategic\LuaInitNPCs.cpp:12887`, new `vr\Ja2\SaveLoadGame.cpp:7618` (>=114) → `vr\Strategic\LuaInitNPCs.cpp:11134`. LUA_GLOBAL[1000] × 8 bytes, same.
- **Reads correctly.** All entries are zero in every save, so there is nothing to remap; otherwise slot meanings follow V:R's Lua scripts.

## 25. New Vehicles

- Read only for 124 <= v < 144 (`vr\Ja2\SaveLoadGame.cpp:7636`); the old writer does not write it (log shows 0 bytes). **Absent in 151, skipped.**

## 26. Load Save Data

- Old `source\SaveLoadScreen.cpp:2951`, new `vr\Ja2\SaveLoadGame.cpp:7650` → `vr\Ja2\SaveLoadScreen.cpp:2978`. BOOLEAN AutoSaveToSlot[5]. **Reads correctly.**

## 27. New Email Data

- Old `source\Laptop\email.cpp:6555`, new `vr\Ja2\SaveLoadGame.cpp:7667` → `vr\Laptop\email.cpp:6354`. EMAIL_TYPE[4000] × 12 bytes, same.
- **Reads correctly.** EmailVersion is copied onto the email list in list order; it is right as long as the email block keeps the order.

## 28. Hidden Towns

- Old `source\Strategic\Map Screen Interface Map.cpp:7384`, new `vr\Ja2\SaveLoadGame.cpp:7683` → `vr\Strategic\Map Screen Interface Map.cpp:7931`. 3 × BOOLEAN[MAX_TOWNS 50].
- **Reads correctly.** Indexed by town id; remap only if V:R's town list was renumbered.

## 29. Briefing Room

- Old `source\Laptop\BriefingRoom_Data.cpp:1064` (only the two mission arrays; the reserved arrays are commented out), new `vr\Ja2\SaveLoadGame.cpp:7699` (> 129) → `vr\Laptop\BriefingRoom_Data.cpp:1150`. 2 × 1020 × 12 bytes; ENABLE_BRIEFINGROOM on in both (`source\builddefines.h:12`, `vr\CMakeLists.txt:110`).
- **Reads correctly.**

## 30. Encyclopedia item visibility

- Old `source\Laptop\Encyclopedia_new.cpp:360`, new `vr\Ja2\SaveLoadGame.cpp:7715` (>=148) → `vr\Laptop\Encyclopedia_new.cpp:308`. MAXITEMS (16001) bytes.
- **Reads correctly.** Indexed by item number → item map.

## 31. Campaign Stats and Current Incident

- Old: `gCampaignStats.Save || gCurrentIncident.Save`, `source\SaveLoadGame.cpp:4220`; `source\Laptop\CampaignStats.cpp:580,100`. POD 260 + incidents × 212, then 212.
- New: `vr\Ja2\SaveLoadGame.cpp:7734-7759` (>=150) → `vr\Laptop\CampaignStats.cpp:608,113`. The header part is identical (diff empty).
- **Reads correctly**, and it is the last thing the old file holds. Incident usSector is a sector number; usCivFactionFought is a civilian group index (remap if V:R's civ groups were renumbered).

## 32. Everything the new loader reads after that

| Block | New code | At 151 / VR0 | Verdict |
|---|---|---|---|
| Dynamic Dialogue | `:7762`, >= 157 | skipped | absent in 151, skipped; new state empty |
| PMC data | `:7778` → `vr\Laptop\PMC.cpp:815`, checks >= 160 inside | skipped, `GameInitPMC()` | absent, skipped; new state initialised |
| Arulco special division | `:7791`, >= 164, else `InitASD()`; `< ASD_INIT_FIX` re-adds the periodic ASD event (`:7809-7814`) | skipped | absent, skipped; **new feature switches on** if the ini enables it |
| Individual militia | `:7820`, >= 166, else `InitIndividualMilitiaData()` | skipped | absent, skipped; new state starts empty |
| Militia movement (between Vehicle and Bullet) | `:7102` → `vr\Strategic\MilitiaSquads.cpp:1649`, checks >= 162 inside | skipped | absent, skipped |
| Rebel Command | `:7839` → `vr\Strategic\Rebel Command.cpp:4101`, >= 183, else `Init()` | skipped | absent, skipped; new state from `Init()` |
| V:R own blocks | `:7849` → `VRLoadOwnBlocks`, `vr\Vengeance\VRSaveGame.cpp:31` | see below | **diverges** |

`VRLoadOwnBlocks` starts with `VRLoadGameOptions` (`vr\Vengeance\VRGameOptions.cpp:38`), which reads
`gVRGameOptions` **without a version check**. On a VR0 save the buffer is already at its end, so
`LoadDataFromBuffer` sets gfBufferLoadFailed (`vr\sgp\BufferMan.cpp:19-22`) and the whole load fails at the last step.
Fix: `if (gubVRLoadingSaveGameVersion < VR_SAVE_GAME_OPTIONS) { keep defaults (Die Hard off); return TRUE; }`.
The other five V:R loaders already return early for older versions (`VRSightingLists.cpp:236`, `VRDrugs.cpp:353,396`,
`VRMilitiaCommand.cpp:1128`, `VRMilitiaCommander.cpp:953`).

## 33. The map temp files ("All the Map Temp files")

### Writing (2014) and reading (now)

- Old writer: `SaveMapTempFilesToSavedGameFile`, `source\Tactical\Tactical Save.cpp:161`, called from `source\SaveLoadGame.cpp:3749`.
  For sectors (x 1..16, y 1..16, z 0), then for every node of `gpUndergroundSectorInfoHead`, and for each kind whose
  `SF_*_TEMP_FILE_EXISTS` bit is set in that sector's `uiFlags`, it appends the file as UINT32 size + raw bytes
  (`SaveFilesToSavedGame`, `source\SaveLoadGame.cpp:6734`). Order inside a sector: i_, r_, m_, d_, v_, ds_, e_, cc_, sm_, l_.
- New reader: `LoadMapTempFilesFromSavedGameFile(CHAR8**)`, `vr\Tactical\Tactical Save.cpp:331`, called from
  `vr\Ja2\SaveLoadGame.cpp:6835`. Same loops (x/y 1..MAP_WORLD_X-2 = 16), same order, same flag bits
  (`Campaign Types.h` values identical), same container format (`LoadFilesFromSavedGame`, `vr\Ja2\SaveLoadGame.cpp:8805`).
  **The container reads correctly**, provided the SectorInfo flags and the underground list (strategic and underground
  blocks, another part) are loaded as saved.
- Verified on SaveGame01.sav: the block (1265306..15183653) is 1164 size-prefixed records that end exactly at the
  logged boundary. Rough kinds by content: about 290 ds_, 174 m_, ~170 v_ (3200 bytes = 160×160/8), ~250 i_,
  60-130 r_, 58 d_, a few sm_, and the e_/cc_ files.
  Several i_ files have count 0 followed by stale bytes: files are opened with FILE_OPEN_ALWAYS and not truncated.
  This is harmless because readers go by the count.
- **Version trap**: only i_ files are parsed during the load at version 151 (`LoadWorldItemsFromTempFiles`,
  `vr\Tactical\Tactical Save.cpp:379,473,3217`). Everything else is parsed later, when a sector loads, at
  `guiCurrentSaveGameVersion = SAVE_GAME_VERSION` and `gubVRLoadingSaveGameVersion = VR_SAVE_GAME_VERSION`.
  The current sector does this right away (`vr\Ja2\SaveLoadGame.cpp:7975-7994`); the others after the load
  resets both versions (`:8266-8267`). e_/cc_ remember the saved 1.13 version per sector
  (`gEnemyPreservedTempFileVersion` / `gCivPreservedTempFileVersion`, `vr\Tactical\Tactical Save.cpp:418,438`) but no V:R version.
  **So any old-format file left in the temp folder is later read as the newest V:R format.** Every file must be converted
  or deleted inside the VR0 temp-file pass, before line 7975.

### File by file

| File | Old content (writer) | Changed in new? | Map/tileset dependence | Keep or drop |
|---|---|---|---|---|
| **i_** items | UINT32 count + WORLDITEM (16-byte POD: fExists, INT32 gridno, level, flags, …, INT8 soldierID) + OBJECTTYPE (`source\Tactical\Tactical Save.cpp:620`, `source\SaveLoadGame.cpp:2672`) | POD now 18 bytes (soldierID SoldierID, `vr\Tactical\World Items.h:44-58`); `WORLDITEM::Load(HWFILE)` reads 18 at >=102 (`vr\Ja2\SaveLoadGame.cpp:4409`) → **misreads** | gridno (items may land in moved walls), item numbers, imprint profile, owner soldier id | **Keep and convert**: VR0 branch in `WORLDITEM::Load(HWFILE)` reads `_SIZEOF_WORLDITEM_INT8_ID_POD` (16) and turns soldierID -1 into NOBODY (other values: slot map, else NOBODY); remap usItem/imprint in `gAllWorldItems`; then call `SaveWorldItemsToTempFiles()` (`vr\Tactical\Tactical Save.cpp:3237`) so the files on disk are in the new format. Other readers open i_ files straight from disk (`vr\Strategic\Map Screen Interface Map Inventory.cpp:2198,5977`, `Tactical Save.cpp:556,566`). Check reachability/gridno on first entry. These are the player's stashes, so dropping them is costly. |
| **r_** rotting corpses | UINT32 count + ROTTING_CORPSE_DEFINITION, 184 bytes (`source\Tactical\Tactical Save.cpp:1717`) | ubProfile became ProfileID → 188 bytes; reader not versioned (`vr\Tactical\Tactical Save.cpp:1764`) → **misreads** | gridno (re-placed by sweetspot only if the flag is set), body/palette names, profile | **Drop** (cosmetic, they rot away). Convert only if wanted: per record, insert a byte after ubProfile and map the profile. |
| **m_** map modifications | MODIFY_MAP records, 12 bytes: gridno, usImageType/usSubImageIndex (tile type + sub index), layer type, extra (`source\TileEngine\SaveLoadMap.cpp:238`) | layout same (`vr\TileEngine\SaveLoadMap.h:56-64`); SLM enum adds SLM_DECAL at the end | **tile type numbers depend on the tileset** (the new game uses V:R's converted tilesets / megatileset), gridnos, damaged or openable structure ids, added exit grids | **Drop.** Lost: blown walls, opened structures, blood and smell, script-added exit grids or tiles. Re-apply story changes made through map mods in the post-load pass, from facts and quests. |
| **d_** door table | UINT8 count + DOOR (12 bytes: gridno, locked, trap level/id, lock id, perceived, damage) (`source\Tactical\Keys.cpp:1065`) | layout same; it **replaces** the map's door table on load | door gridnos and lock ids (NUM_LOCKS 64 → 255, locks now externalised) | **Drop**, or merge: for each new-map door at the same gridno copy fLocked / trap / damage / perceived; ignore the rest. |
| **v_** revealed | NUM_REVEALED_BYTES bitmap, 1 bit per gridno (`source\TileEngine\SaveLoadMap.cpp:835`) | same (`vr\TileEngine\SaveLoadMap.cpp:943`) | map size only; room layout for which roofs show | **Keep** while map dimensions are unchanged (all are 3200 bytes = 160×160). Wrong room reveals are cosmetic. Drop where a map changed size. |
| **ds_** door status | UINT8 count + DOOR_STATUS (INT32 gridno, flags) (`source\Tactical\Keys.cpp:1892`) | same | door gridnos | **Keep only where the door gridnos are unchanged**, else drop. Safest: keep entries whose gridno has a door in the new map. |
| **e_** enemies preserved | sector y, soldier-init-list links (placement indices of the map), sector x, slots, timestamp, z, then SOLDIERCREATE_STRUCT + checksum per generic (NO_PROFILE) soldier, sector id (`source\Tactical\Enemy Soldier Save.cpp:1323-1560`) | SOLDIERCREATE POD is V:R's two-byte-profile layout; `SOLDIERCREATE_STRUCT::Load(HWFILE,int,bool)` (`vr\Ja2\SaveLoadGame.cpp:1268`) reads the current POD at >=102 → **misreads** | placement links tied to the old map's placement list, gridnos, item numbers | **Drop** (clear SF_ENEMY_PRESERVED). The sector repopulates from the strategic enemy counts. Lost: positions and inventories of generic enemies left in a sector. |
| **cc_** civilians preserved | same format for civilian/militia teams | same problem | same | **Drop.** Generic civilians come back from the map; profiled NPCs are not in these files (only NO_PROFILE soldiers are written). |
| **sm_** smoke | UINT32 count + SMOKEEFFECT (28 bytes) (`source\TileEngine\SmokeEffects.cpp:809`) | same size; owner became SoldierID (old owner + padding), new ubGeneration reads a padding byte | gridno, owner soldier | **Drop** (transient). |
| **l_** light effects | UINT32 count + LIGHTEFFECT (32 bytes) | same size; owner is SoldierID | gridno, owner | **Drop** (transient flares). |

Dropping a file still means consuming it: let `RetrieveTempFileFromSavedGameBuffer` write it out (the records are
gated by the flags), then `FileDelete` it and clear the flag in `SectorInfo[].uiFlags` or in the underground node.

Profile numbers in temp files: e_/cc_ hold only NO_PROFILE (200, unchanged); i_ holds imprint profiles; r_ holds a
corpse profile. Soldier slots: i_ soldierID, sm_/l_ owners. Items: i_, e_/cc_ inventories.

## 34. Minimal loader changes, collected

All are `gubVRLoadingSaveGameVersion == VR_SAVE_PLAIN_113` (0) branches, plus letting VR0 past `VRCanLoadSaveGameVersion`.

1. Air raid: map sRaidSoldierID >= 254 to NOBODY (`vr\Tactical\Air Raid.cpp:1405`).
2. Team turns: read 246 + 26 old bytes, remap, or skip and reset (`vr\Tactical\TeamTurns.cpp:2619`).
3. Watched locs: skip 3810, clear (`vr\Ja2\SaveLoadGame.cpp:9627`).
4. Item cursor: 3-byte header (`vr\Ja2\SaveLoadGame.cpp:1157`).
5. Backup NPC: 255 profiles (`vr\TacticalAI\NPC.cpp:3581`).
6. Meanwhile: 17 × 8 old records (`vr\Ja2\SaveLoadGame.cpp:10794`).
7. Schedules: `_OLD_SCHEDULENODE_PRE_ITS` (`vr\Strategic\Scheduling.cpp:363`), or discard with the sector.
8. Vehicle groups: no count byte, 10 entries (`vr\Vengeance\VRVehicleList.cpp:196`).
9. Contract renewal: 38 × 4 + 1 (`vr\Strategic\Merc Contract.cpp:116`).
10. Leave list: 38 slots (`vr\Strategic\Map Screen Interface.cpp:6952`).
11. New merc profiles: 255 × 12-byte records (`vr\Laptop\mercs.cpp:350`).
12. New-system mercs: skip 1530 (`vr\Tactical\Soldier Profile.cpp:245`).
13. V:R game options: no read below VR_SAVE_GAME_OPTIONS (`vr\Vengeance\VRGameOptions.cpp:38`).
14. Temp files: WORLDITEM 16-byte POD branch; drop r_/m_/d_/e_/cc_/sm_/l_ (ds_ conditionally); rewrite i_ with `SaveWorldItemsToTempFiles()`; all before `vr\Ja2\SaveLoadGame.cpp:7975`.
15. Guards: bullets/physics/explosions — skip and drop if count != 0. Strategic AI — keep the 97/29 garrison/patrol counts, or read the saved denied-byte counts.

## 35. Post-load remap list for these blocks

- Items: fWeaponDroppedAlready, encyclopedia visibility, postal packages, Bobby R orders, NPC backup records, item cursor, leave lists, i_ files (usItem and attachments).
- Profiles: meanwhile NPC, contract renewals, leave-list owners, merc availability, NPC backup index and trigger NPC, OBJECTTYPE imprint ids.
- Soldier slots: team turns, item cursor, schedules, i_ soldierID.
- Facts / quests: NPC backup records only.
- Sectors / towns / civ groups: unchanged numbering assumed (garrisons, patrols, hidden towns, briefing room, incidents).
- Tiles: only m_ (dropped).

## 36. New state that starts at its initial value

Enemy VIPs (`InitVIPSectors`), PMC (`GameInitPMC`), ASD plus its periodic event (`InitASD`, ASD_INIT_FIX), individual
militia, Rebel Command (`Init` if enabled), dynamic dialogue (empty), militia paths (none), V:R game options (defaults,
Die Hard off), V:R sighting lists, drug lists, militia orders and commanders (empty), giTotalRecruitsInTraining (0),
VIP counters (0), watched locations (cleared).

The new game has no place for: the old new-system profile-type table (types come from the XML), old explosion and
bullet records (always empty), and the item data in the dropped temp files listed above.
