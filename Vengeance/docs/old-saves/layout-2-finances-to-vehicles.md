# Old V:R saves, part 2: Finances .. Militia Movement

> Read from the 2014 source, today's source and 13 real old saves. `../../tools/oldsave_reader.py` walks this
> layout. File:line citations may have moved since; `source/` is the 2014 source, `vr/` this repository.

Scope: the blocks from "Finances Data File" to "Militia Movement" of `LoadSavedGame`
(`vr/Ja2/SaveLoadGame.cpp:6660-7100`), for a save with `guiCurrentSaveGameVersion == 151`
and `gubVRLoadingSaveGameVersion == 0`. Old writer: `source/SaveLoadGame.cpp:3648-3923`.

Trees: **old** = 2014 V:R, **new** = this repository.
Build: both 32-bit MSVC, natural alignment, JA2UB off (`source/builddefines.h:19`; the UB
fields of `GENERAL_SAVE_INFO` are not in either save).

## How it was checked

Scripts find the Finances
block in each save and walk every block in this part, up to the Bullet block. They skip the
map temp files by working out from the sector flags which ones were written. All 12 saves
parse cleanly. In SaveGame01/SaveGame11 every block end matches
`LoadGameFilePos 8.txt` (whose labels mark where each block *ends*):

| Block | Old size in SaveGame01 | Formula (old) |
|---|---|---|
| Finances | 137 712 | 4 + 4 + 14·n |
| History | 28 552 | 4 + 12·n |
| Laptop FILES | 1 845 | 4 + 263·n |
| Email | 1 638 | 4 + Σ(4 + subjLen + 52) |
| Strategic Information | 43 305 | 324·41 + 256·116 + 324 + 1 |
| UnderGround | 2 740 | 4 + 38·72 |
| Squad Info | 2 420 | 20·10·12 + 20 |
| Strategic Movement Groups | 5 607 | 4 + Σ(84 + members/29 + 4 + 8·wp) + 32 |
| Quest Info | 955 | 255 + 700 |
| OppList | 201 952 | 3·254² + 3·11·254 + 2·11 |
| MapScreen Messages | 19 331 | 3 + 256·4 + Σ(len + 28) |
| NPC Info | 204 275 | 255 + 20 flags + 102·2000 |
| KeyTable | 512 | 64·8 |
| NPC Temp Quote File | 153 004 | 4 + 255·50·12 |
| PreGenerated Random | 1 028 | 4 + 256·4 |
| Smoke | 0 | (written to temp files) |
| Arms Dealers | 2 024 538 | 4 + 40·48 020 + Σ(4 + items) |
| Misc info | 2 252 | sizeof(old GENERAL_SAVE_INFO) |
| Mine Status | 420 | 4 + 6·52 + 4 + 14·4 + 4 + 5·8 |
| Town Loyalty | 1 300 | 50·26 |
| Vehicle Information | 278 | 1 + Σ(1 [+132 + 4 + 20·nodes]) |
| Militia Movement | 0 | not in a 151 save |

Profile numbers below follow `vr/Vengeance/VRProfiles.h:55-122`. A V:R character in a
1.13 slot moves to the old slot + 500. The I.M.P.-slot characters move from 202..219 to
702..719. Six characters were merged onto 1.13 numbers. The vehicles move from 160/162 to
660/662, and the I.M.P. ladies from 50/163/164/178 to 550/663/664/678. "Profile remap"
below means that table. Soldier-slot remap means old slots 0-31 (mercs) stay; old 32-37
(player vehicles) become 254-285; enemies, creatures, rebels and civilians move to their
new team starts (old `Overhead Types.h:278-299`, new `:280-302`).

---

## 1. Finances Data File

1. **Old:** `SaveFilesToSavedGame(FINANCES_DATA_FILE)` (`source/SaveLoadGame.cpp:6734`)
   writes a UINT32 size, then the raw `finances.dat`. Its layout is an INT32 balance
   (`source/Laptop/finances.cpp:1655`), then 14-byte records: UINT8 ubCode, **UINT8**
   ubSecondCode, UINT32 date, INT32 amount, INT32 balance (`:1732-1736`). SaveGame01 has
   137 708 bytes, which is 4 + 9 836·14.
2. **New:** `LoadFilesFromSavedGame` (`vr/Ja2/SaveLoadGame.cpp:8805`) consumes the same
   bytes and writes the file back unchanged, so the block reads correctly. The *file
   format* diverges, though: new records are 15 bytes, because ubSecondCode is ProfileID
   (`vr/Laptop/finances.cpp:96, 1106-1110, 1672`). The laptop would read the old file
   misaligned.
3. **Fix:** after the finances `LoadFilesFromSavedGame` call (`SaveLoadGame.cpp:6663`),
   when `gubVRLoadingSaveGameVersion < VR_SAVE_PROFILEID_16BIT`, rewrite the dat file:
   keep the 4-byte header, then widen byte 1 of each record to two bytes.
4. **Remap:** ubSecondCode is a profile for the merc-payment codes (hire, contract,
   medical deposit, insurance, and so on). Apply the profile remap per code.
5. Nothing lost. No new state.

## 2. History

1. **Old:** blob, 12-byte records: UINT8 code, **UINT8** secondCode, UINT32 date, INT16 x,
   INT16 y, INT8 z, UINT8 colour (`source/Laptop/history.cpp:783-789`). No header. 28 548
   bytes is 2 379 records.
2. **New:** the block reads correctly. The file format diverges: 13-byte records
   (`vr/Laptop/history.cpp:48, 780-786`).
3. **Fix:** as for Finances. After `LoadFilesFromSavedGame(HISTORY_DATA_FILE)`
   (`SaveLoadGame.cpp:6683`), widen byte 1 of each record when VR < 2.
4. **Remap:** history codes 80/81/82 become 200/201/202 (`VRStoryNumbers.h:199-201`).
   secondCode becomes a new profile for merc codes.
5. Nothing lost.

## 3. Laptop FILES

1. **Old:** blob, 263-byte records: UINT8 code, UINT32 date, 128+128 path bytes, UINT8
   format, UINT8 read (`source/Laptop/files.cpp:648-653`). 1 841 bytes is 7 records.
2. **New:** reads correctly. The record layout is identical (`vr/Laptop/files.cpp:870-875`).
3. No change needed.
4. No remap. V:R's MIA files keep the old numbers 7..13 (`vr/Vengeance/VRFiles.h:12-22`).
5. Nothing lost.

## 4. Email

1. **Old:** UINT32 count, then per email: UINT32 subject length, the UTF-16 subject, and a
   raw 52-byte `SavedEmailStruct` (`source/SaveLoadGame.cpp:6922-7005`; struct at
   `source/Laptop/email.h:468-491`). That struct has **UINT8 ubSender at offset 4 followed
   by 3 padding bytes of stack garbage**. The real saves show `cc cc cc`, `ae 02 15` and
   `28 02 2b` there.
2. **New:** `LoadEmailFromSavedGame` (`vr/Ja2/SaveLoadGame.cpp:8998`) consumes the same
   52 bytes. However, `vr/Ja2/SaveLoadGame.cpp:9047` reads ubSender as `sizeof(ProfileID)`
   with ProfileID alignment (new struct at `vr/Laptop/email.h:464-487`). The **sender's
   high byte is therefore the garbage padding byte.** The byte count still agrees, because
   iDate realigns to offset 8. The BobbyR body (`:9110`) is skipped at 151 (< 187).
3. **Fix:** at `:9047`, when `gubVRLoadingSaveGameVersion < VR_SAVE_PROFILEID_16BIT`, read
   one UINT8 with element size 1 into a temporary and widen it. This mirrors
   `source/SaveLoadGame.cpp:7066`.
4. **Remap** (after load, once EmailVersion/EmailType are known from the "New Email Data"
   block, which another auditor covers):
   - V:R's own email records are offset +1000 (`VRStoryNumbers.h:206-245`). Saves hold
     old usOffset 233/238/243 (the MIA notices), which become 1233/1238/1243. The Weekly
     Leaks and Conman emails were at old offsets "one too low" (`:209-214`), so map them
     by exact old offset, not by a flat +1000.
   - V:R senders 61/62/63 become 400/401/402 (`:250-255`).
   - uiSecondData holds a profile for AIM death, refund, lost and regained notices and
     insurance mails (`vr/Strategic/Merc Contract.cpp:1107-1153`,
     `vr/Tactical/Campaign.cpp:1359-1365`, `vr/Laptop/insurance Contract.cpp:1366-1494`).
     Saves show 1, 2, 15, 29, 34, 172, 173, 187 and 250.
   - The AIM-available and level-up emails (`TYPE_EMAIL_AIM_AVAILABLE`,
     `vr/Laptop/email.h:581,663`) store the merc's profile in **usOffset, usLength and
     ubSender**. Saves show (249,248,248) and (234,233,233). All three need the profile
     remap.
   - iFirstData of V:R death mails is VRCauseAndPlace (values 101, 105, 511, 1417). Keep
     it as is if the cause and place tables kept their order.
5. Nothing lost.

## 5. Strategic Information

1. **Old:** `SaveStrategicInfoToSavedFile` (`source/Strategic/strategicmap.cpp:5569-5615`)
   writes:
   - `StrategicMapElement[324]`, 41 bytes each (`source/Strategic/strategic.h`): 16 eta
     and bad-sector bytes, bNameId, fEnemyControlled, **fEnemyAirControlled**, unused,
     bSAMCondition, padding[20];
   - `SECTORINFO[256]`, **116 bytes** each (`source/Strategic/Campaign Types.h:433-507`),
     with all troop, creature and militia counts as UINT8 and the field bLastKnownEnemies;
   - 324 skipped bytes, then fFoundOrta.
2. **New:** `LoadStrategicInfoFromSavedFile` (`vr/Strategic/strategicmap.cpp:5520`).
   - **StrategicMap reads correctly:** 41 bytes for < MILITIA_MOVEMENT (`:5524`). usFlags is
     cleared, and sSamHackStatus is set to 100 for < HACKABLE_SAMS.
   - **SECTORINFO diverges completely.** For < ENEMY_JEEPS it memcpy's the 116 old bytes
     into the start of the new 160-byte struct (`:5550-5555`). The new struct
     (`vr/Strategic/Campaign Types.h:483-590`) has UINT16 ubNumTroops/Elites/Admins/
     Creatures and the four InBattle counts at 14..29, no bLastKnownEnemies, INT16
     bloodcats, UINT16 ubNumberOfCivsAtLevel[3], prisoner arrays [8], and more. Upstream
     commit 508310be3 (Asdow, 10 Nov 2024, "Change UINT8 to UINT16 ... hostiles in sector")
     changed the layout without a version branch, so every old 1.13 save is broken here
     too. Every field from offset 14 on is garbage. The PRISONER_EXPANSION remap at
     `:5560-5568` then shuffles garbage.
   - Byte count: the new code still consumes 116·256, so the block *length* is right and
     the following blocks stay aligned.
3. **Fix:** add a V:R-0 reader `VRReadOldSectorInfo(ppBuffer, SECTORINFO*)` that reads the
   116-byte old layout and copies field by field. Old offsets:
   - 0 uiFlags; 4..9 investigative state … training hundredths; 10 fPlayer[4];
   - 14..21 eight UINT8 counts; 22 bLastKnownEnemies;
   - 24 creature-attack day; 28 facilities flags; 32 traversability[5];
   - 37 bNameId, 38 unused, 39 bloodcats, 40 placements, 41 unused, 42 travel rating;
   - 43 militia[3]; 46..48 mobile training (dropped);
   - 52 last-loaded time; 56 unused; 60 liberated time; 64 surface ever controlled;
     65 detection level; 68 world items; 72 POW[4]; 76 interrogation; 80 artillery
     time; 84 padding.
   Use it instead of the memcpy when `gubVRLoadingSaveGameVersion == 0`, and skip the
   PRISONER_EXPANSION shuffle. Keep the WORKERS and CORPSE_DISPOSAL initialisation.
4. **Remap:**
   - Old fEnemyAirControlled (1 or 0) lands in usAirType as AIRSPACE_ENEMY_ACTIVE; the
     player bit is never set. Call `UpdateAirspaceControl()` after load.
   - SF bit 0x8000 meant ASSIGN_NOTICED_ENEMIES_KNOW_DIRECTION in old and
     PERMAINFO_ENEMIES_HERE in new (`Campaign Types.h` old:100, new). Clear it.
   - ubGarrisonID indexes the Strategic AI garrison table (another block).
   - Sector numbers are unchanged (16×16).
5. **Lost:** bLastKnownEnemies; the HAM mobile-militia training progress and paid flag
   (old offsets 46-48); old uiInterrogationHundredsLeft (one byte; put it in [0] or drop
   it). **Left at initial value:** tanks, jeeps, robots, turncoats, corpses and disease,
   fortification, workers (set by the WORKERS branch), weather, burial, exploration
   progress, prisoner types 4-7, usSectorInfoFlag.
   - **Strategic Supply:** commented out in both save and load
     (`vr/Ja2/SaveLoadGame.cpp:5503-5511, 6750-6758`). Nothing to read.

## 6. UnderGround Information

1. **Old:** UINT32 count, then raw `UNDERGROUND_SECTORINFO`, **72 bytes** each
   (`source/Strategic/Queen Command.cpp:1986-2022`; struct at
   `source/Strategic/Campaign Types.h:518-546`). Old offsets:
   - 7..10 UINT8 elites, troops, admins, creatures; 11 visited; 12 travel rating;
   - 16 last-loaded time; 20 next pointer;
   - 24 bloodcats; 25 habitat; 26..29 InBattle counts; 30 music mode;
   - 32 world items; 36 POW[4]; 40 padding[32].
   Every save has 38 nodes.
2. **New:** reads `sizeof(UNDERGROUND_SECTORINFO)` = **96** per node
   (`vr/Strategic/Queen Command.cpp:2685`). Counts are UINT16, POW is UINT16[8], and there
   are tank, jeep, fortification and robot fields (`vr/Strategic/Campaign Types.h:596-642`).
   This diverges at the first node: it over-reads 24·38 = 912 bytes, and every later
   block is misaligned. The same upstream commit caused it, with no branch.
3. **Fix:** a V:R-0 branch at `:2685`. Read 72 bytes into an old-layout struct and copy
   field by field into a zeroed new node.
4. **Remap:** none (sector coordinates are unchanged).
5. **New state at 0:** tanks, jeeps, robots, fortification, exploration, POW types 4-7.

## 7. Squad Info

1. **Old:** 20 squads × 10 × `SAVE_SQUAD_INFO_STRUCT` (INT16 id + 10 padding bytes = 12),
   then INT8 SquadMovementGroups[20] (`source/Tactical/Squads.cpp:25-31, 1160-1200`;
   20 squads at `source/Tactical/Squads.h:12-34`).
2. **New:** NUMBER_OF_SQUADS is **40** (`vr/Tactical/Squads.h:12-54`, upstream commit
   9b83d6a3b), and it is read with no branch (`vr/Tactical/Squads.cpp:1234, 1253`). It
   reads 4 840 bytes instead of 2 420, which **diverges** and misaligns everything after.
3. **Fix:** a V:R-0 branch that reads 20×10 records and 20 group bytes, then sets squads
   20..39 to NULL. After the groups block, give squads 20..39 a persistent empty player
   group each, the way `InitSquads` does (`vr/Tactical/Squads.cpp:75-79`). Otherwise
   SquadMovementGroups[20..39] stays 0.
4. **Remap:** uiID holds soldier slots. Real saves show only 0..31 (mercs, which stay);
   apply the soldier-slot remap in general. The group ids (30..49 in every save) stay.
5. Nothing lost. Squads 21-40 are new and empty.

## 8. Strategic Movement Groups

1. **Old:** UINT32 count, then per group:
   - a raw **84-byte** GROUP: fPlayer at 1, ubGroupID at 4, **UINT8 ubGroupSize at 5**,
     sector bytes 6..13, times at 20/24, flags at 40, padding at 46;
   - for a player group with members: UINT32 n + n × UINT32 profile;
   - for an enemy group: a raw **29-byte** ENEMYGROUP (all UINT8: troops, elites, admins,
     leader, pending, admins in battle, intention, troops in battle, elites in battle,
     numTanks, padding[19]);
   - UINT32 waypoint count + n × 8-byte WAYPOINT.
   Then uniqueIDMask[8]. Writer: `source/Strategic/Strategic Movement.cpp:3805-3884,
   4029-4060, 4147-4160, 4241-4283`; structs in `Strategic Movement.h`.
2. **New:** `LoadStrategicMovementGroupsFromSavedGameFile`
   (`vr/Strategic/Strategic Movement.cpp:4147`).
   - GROUP is **88** bytes (UINT16 ubGroupSize, so everything after offset 5 is shifted by
     1..4). It is read whole at `:4180`, which **diverges** at the first group.
   - ENEMYGROUP is **46** bytes, with UINT16 counts, tanks, jeeps, turncoats and robots,
     read whole at `:4512`. This diverges too.
   - PLAYERGROUP and WAYPOINT read correctly.
   - The STRATEGIC_TEAM_GROUPS fix (`:4188`) for fPlayer → usGroupTeam is right once the
     GROUP is read correctly.
3. **Fix:** V:R-0 readers for both structs: read 84 or 29 bytes into old-layout copies
   and convert field by field. Old ENEMYGROUP.numTanks (byte 9) becomes ubNumTanks.
4. **Remap:**
   - **PLAYERGROUP profile ids must be remapped *inside* the loader**, before
     `VRGroupMemberFromSave` (`:4432`). It looks the soldier up by profile during the
     load and asserts on NOBODY, so a post-load pass is too late. The old value has no
     soldier part (high 16 bits are 0), so it falls through to `GetSoldierIDFromMercID`.
   - ENEMYGROUP.ubLeaderProfileID (UINT8 in both; usually NO_PROFILE).
   - Group ids, sectors and waypoints stay. Vehicle groups are 50..59 in every save.
5. **New state at 0:** tanks in battle, jeeps, robots, turncoats.

## 9. Quest Info (+ LUA Modder Data)

1. **Old:** gubQuest[255] + gubFact[**700**] (old NUM_FACTS is already 700,
   `source/Strategic/Quests.h:15`; writer `source/Strategic/Quests.cpp:1742-1760`). That
   is 955 bytes.
2. **New:** MAX_QUESTS 255 is right (151 ≥ QUESTS_DATATYPE_CHANGE). But
   `VRNumFactsInLoadingSaveGame()` returns **500** for VR 0 (`vr/Vengeance/VRSaveGame.cpp:37-43`,
   used at `vr/Strategic/Quests.cpp:1665`). That **diverges by 200 bytes** and misaligns
   everything after.
   - LUA Modder Data: 151 < LUA_MODDERDATA (171), so nothing is read and
     `InitLUAModderData()` runs (`SaveLoadGame.cpp:6881-6900`). That is correct.
3. **Fix:** in the old-V:R path, return 700 for VR 0. The plain-1.13 value of 500 matters
   only for saves that are refused anyway. Either add an "old V:R" flag or key it on
   guiCurrentSaveGameVersion == 151 with VR 0.
4. **Remap** (`VRStoryNumbers.h:4-49, 50-110`):
   - Quests 30..33 become 130..133. Saves have quest 30 = 1 and quest 33 = 2.
   - Facts 385/386 become 608/609. Facts 510..607 stay. Saves have 518, 570, 571, 574,
     580, 581, 607.
   - The behaviours V:R borrowed from vanilla slots now have copies:
     quest 10 → 140, 5 → 141, 20 → 142; facts 273 → 610, 274 → 611, 307 → 612,
     108 → 613, 109 → 614. Copy the old vanilla-slot state into them. Whether to also
     reset the vanilla slot (which now belongs to 1.13's character) is a design choice.
5. LUA modder data is new and zeroed.

## 10. OppList Info

1. **Old:** sized by old TOTAL_SOLDIERS = 254 (8 planning + 246) and MAXTEAMS = 11
   (`source/SaveLoadGame.cpp:7481-7556`):
   - gbPublicOpplist 11×254;
   - gbSeenOpponents 254²;
   - the first 254² **bytes** of INT32 gsLastKnownOppLoc (an old bug: only a quarter of
     the array);
   - gbLastKnownOppLevel 254²;
   - 11×254 bytes of INT32 gsPublicLastKnownOppLoc, 11×254 of gbPublicLastKnownOppLevel;
   - 11 noise volumes; 11 **bytes** of INT32 gsPublicNoiseGridNo.
   Total 201 952.
2. **New:** the same code with new TOTAL_SOLDIERS = 1 310 (`vr/Tactical/Overhead Types.h:302`)
   reads about 5.2 MB (`vr/Ja2/SaveLoadGame.cpp:9540-9580`). It **diverges** at once.
3. **Fix:** a V:R-0 branch. Minimal: skip 201 952 bytes and zero all eight arrays; they
   are tactical sight data that rebuilds when the sector is looked at again. Faithful:
   read old dimensions and move rows and columns through the soldier-slot remap. Only the
   INT8 tables are complete; the INT32 ones are fragments.
4. **Remap:** soldier slots on both axes, if kept.
5. Saved sight memory is lost if skipped.

## 11. MapScreen Messages

1. **Old:** 3 bytes, then 256 × (UINT32 size, string, 28-byte StringSaveStruct)
   (`source/Utils/message.cpp:30-39, 1244-1318`).
2. **New:** reads correctly. The struct is identical (`vr/Utils/message.cpp:26-35,
   1321-1420`).
3. No change.
4. uiFont holds runtime font handles. They are probably identical; if the new build
   loads fonts in a different order, force them to the map-screen message font.
5. Nothing lost.

## 12. NPC Info

1. **Old:** for each of **255** profiles, a flag byte plus, if set, 50 × 40-byte
   NPCQuoteInfo (2 000 bytes). Then 20 civilian-quote sectors the same way
   (`source/TacticalAI/NPC.cpp:3218-3290`). SaveGame01 has 87 profiles + 15 sectors.
2. **New:** `uiNumberToLoad = NUM_PROFILES` (**1000**) for version ≥ 111
   (`vr/TacticalAI/NPC.cpp:3282`). It reads 745 extra flag bytes, which **diverges** after
   profile 254. The record reader is fine: same 40-byte class, with old ubFiller becoming
   ubTriggerNPCHigh (`vr/TacticalAI/NPC.h`, `SetTriggerNPC`).
3. **Fix:** when VR 0, set uiNumberToLoad = 255. Zero ubTriggerNPCHigh for each record
   (the old ubFiller could be non-zero).
4. **Remap (important):** this block *replaces* the scripts of every profile it holds
   with the old exe's records. These carry old profile numbers (array index,
   ubTriggerNPC), old items (sRequiredItem, usGiftItem), old facts (usFactMustBe*,
   usSetFactTrue), old quests (ubQuest, ubStartQuest, ubEndQuest) and old action numbers
   (sActionData). The data conversion already renumbers all of these in the converted
   scripts. Recommended: do **not** keep the old records. For each saved old profile,
   load the converted script of the new profile and copy only the runtime record flags
   (fFlags, the "said" bits) by record index, provided the conversion keeps record order.
   Civilian quotes the same, by sector index.
5. Old script text that the new data has no record for is lost.

## 13. KeyTable

1. **Old:** KEY[64] × 8 bytes (UINT16 item, UINT8 flags, UINT16 sector, UINT16 date)
   (`source/Tactical/Keys.cpp:2028-2040`).
2. **New:** reads correctly. At 151 < MORE_LOCKS_AND_KEYS it reads NUM_KEYS_OLD = 64
   (`vr/Tactical/Keys.cpp:2038-2052`).
3. No change.
4. **Remap:** usItem is an old item number. Better to keep the new table's usItem (from
   the keys XML) and copy only fFlags, usSectorFound and usDateFound.
5. Keys 64..254 keep their initial values.

## 14. NPC Temp Quote File

1. **Old:** blob of `Temp\NpcQuote.tmp`, NUM_PROFILES(255) × 50 × 12 bytes = 153 000
   (`source/Tactical/Tactical Save.cpp:68-75, 3029-3037`). Records are UINT16 flags,
   INT16 required item, INT32 grid, INT32 goto grid. Per-NPC access is at offset
   `(id - FIRST_RPC) × 600`.
2. **New:** reads the block correctly. The file is too short for the new layout: per-NPC
   reads at `(id - 57) × 600` for ids up to 999 (`vr/Tactical/Tactical Save.cpp:2150-2320`)
   fall past the end of the file for every profile from 312 up, which includes all
   500+/700+ V:R characters.
3. **Fix:** after the block, when VR 0, rebuild the file. Call
   `InitTempNpcQuoteInfoForNPCFromTempFile()` for the full size, then write each old chunk
   (spot old - 57) to spot newProfile - 57.
4. **Remap:** profile → file spot; sRequiredItem item numbers.
5. Nothing lost.

## 15. PreGenerated Random

Old and new are both 4 + 256 × 4 (`source/SaveLoadGame.cpp:8856`,
`vr/Ja2/SaveLoadGame.cpp:10773`; BMP_RANDOM in both). Reads correctly. No remap.

## 16. Smoke Effect Structures

Version ≥ 75, so nothing is written or read (`source/TileEngine/SmokeEffects.cpp:692-735`,
`vr/TileEngine/SmokeEffects.cpp:885`). Reads correctly. Note for the map-temp-file
auditor: SMOKEEFFECT itself changed (UINT8 ubOwner became SoldierID, plus ubGeneration),
so the `sm_` temp files differ.

## 17. Arms Dealers Inventory

1. **Old:** int dealers = **40** (`source/Tactical/Arms Dealer Init.h:6, 39`), then
   ARMS_DEALER_STATUS[40] × 48 020 bytes (MAXITEMS 16001 in both). Then per dealer an int
   count and that many items, each a 17-byte DEALER_SPECIAL_ITEM POD (INT16 condition,
   UINT32 repair time, **UINT8 owner + 3 padding bytes**, UINT32 order time, UINT8 qty)
   plus `OBJECTTYPE::Save` (`source/Tactical/Arms Dealer Init.cpp:244-278`,
   `source/SaveLoadGame.cpp:888-900`). Saves have about 20 dealers in use; the highest
   item number is 2881.
2. **New:** the count and statuses read correctly. Because 151 < NONPROFILE_MERCHANTS it
   reads 40 statuses (`vr/Ja2/SaveLoadGame.cpp:736`), and inventory resizes to 80.
   - The item POD is 17 bytes in both, but ubOwnerProfileId is now ProfileID
     (`vr/Tactical/Arms Dealer Init.h`). The memcpy at `vr/Ja2/SaveLoadGame.cpp:930` puts
     a garbage padding byte in its high byte.
   - OBJECTTYPE: the byte shape is the same, but ObjectData's ubImprintID became
     ProfileID and OBJECTTYPE's ubID became SoldierID. That is shared with the inventory
     auditor's OBJECTTYPE fix.
3. **Fix:** when VR < 2, mask ubOwnerProfileId to its low byte (offset 8) after the POD
   read. Use the OBJECTTYPE V:R-0 reader.
4. **Remap:**
   - Item numbers in OBJECTTYPE and attachments. Do this before the CHRISL ammo check
     (`:766-780`), which indexes `Item[]`.
   - ubStrayAmmo[] and fPreviouslyEligible[] are indexed by item number; permute them.
   - ubOwnerProfileId is a profile.
   - Dealers 20..39 are XML merchants; check that the new merchant slots match.
5. **New:** dealers 40..79 stay at their initial values.

## 18. Misc info (GENERAL_SAVE_INFO)

1. **Old:** one raw `FileWrite(sizeof(GENERAL_SAVE_INFO))` = **2 252** bytes
   (`source/SaveLoadGame.cpp:8272`; struct at `:340-498`).
2. **New:** a field-by-field reader that runs until `numBytesRead == sizeof(new) = 3 188`
   (`vr/Ja2/SaveLoadGame.cpp:10206-10410`; struct at `:310-468`). It **diverges at
   offset 602**, because ubSMCurrentMercID went from UINT8 to SoldierID (`:10256`). It
   also differs at:
   - ubBoxerID[3] UINT8 → SoldierID (`:10261`);
   - gCurrentMeanwhileDef 8 → 10 bytes (ubNPCNumber is now ProfileID; `:10292`);
   - sDeadMercs [20][10] → [40][10] (`:10296`);
   - bSelectedInfoChar INT8 → INT16 (`:10339`);
   - HiddenNames [500] → [NUM_PROFILES] (`:10404`);
   - and the filler loop up to 3 188.
   It consumes 936 bytes too many. (The INCREASED_REFUEL_SITES branch does handle 2 → 30.)
3. **Fix:** a V:R-0 branch. Copy the old struct verbatim as `OLD_VR_GENERAL_SAVE_INFO`
   with UINT8/INT16 ids, refuel[2], an 8-byte meanwhile def, sDeadMercs[20][10],
   ubManualRestrictMilitia[256], HiddenNames[500] and ubFiller[266]. Read it with one
   2 252-byte LoadDataFromBuffer, convert into a new `GENERAL_SAVE_INFO`, and continue
   with the existing apply code.
4. **Remap:**
   - Soldier slots: usSelectedSoldier, sContractRehireSoldierID (-1 → NOBODY),
     ubSMCurrentMercID (255 → NOBODY), ubBoxerID[3].
   - Profiles: **sDeadMercs holds profiles** (`vr/Tactical/Squads.cpp:915`) and is -1
     for squads 20..39; HiddenNames is indexed by profile; gCurrentMeanwhileDef.ubNPCNumber.
   - bSelectedInfoChar: sign-extend.
   - iHelicopterVehicleId is a vehicle-list index; it stays if the list order stays.
   - **GameOptions:** old byte 20 fDieHardMode lands in the new ubIronManMode. Move it to
     V:R's own Die Hard option (VRGameOptions, which a VR 0 save does not have) and set
     ubIronManMode from old fIronManMode (byte 5).
   - Old bytes 13 and 15..19 (enemies drop all, inventory costs AP, NCTH, IIS,
     backgrounds, food) and byte 11 (max IMP) are now fillers or ini settings.
   - Old fShowAircraftFlag (byte 21) lands in usMapDisplayColourMode. Set the colour
     mode to 0 instead.
5. **Lost:** ubManualRestrictMilitia[256] (the HAM 4 mobile-militia restrictions),
   fShowMobileRestrictionsFlag, and the old Die Hard and other options unless mapped.
   **New:** refuel sites 3..30 are FALSE.

## 19. Mine Status

1. **Old:** `g_luaMines.Save`: int count + MINE_STATUS_TYPE × 52, int count +
   AssociatedMineSector × 4, int count + HEAD_MINER_TYPE × 8
   (`source/Strategic/Strategic Mines LUA.cpp:498-540`). Saves have 6, 14 or 42, and 5.
2. **New:** reads correctly. The structs are identical
   (`vr/Strategic/Strategic Mines LUA.cpp:439-493`; `Strategic Mines.h:59-115`).
3. No change.
4. **Remap:** HEAD_MINER_TYPE.usProfileId (a profile). Note that the whole vectors are
   replaced by the old game's, overriding the new `initmines.lua`.
5. Nothing lost.

## 20. Town Loyalty

TOWN_LOYALTY[50] × 26 bytes, identical (`source/Strategic/Strategic Town Loyalty.cpp:1481`,
`vr/...:1508`). Reads correctly. Remap only if V:R's town numbering changed between the
old and new Cities data; I assume it did not.

## 21. Vehicle Information

1. **Old:** UINT8 count. Per slot: BOOLEAN fValid, and if valid a raw **132-byte**
   VEHICLETYPE plus UINT32 nodes and nodes × 20-byte PathSt (`source/Tactical/Vehicles.cpp:2101-2186`).
   pPassengers[10] hold **profile numbers** (NO_PROFILE = 200 when empty). Old offsets:
   5 UINT8 ubVehicleType, 6/8/10 sector, 12 fBetweenSectors, 60 UINT8 ubDriver,
   128 UINT8 ubProfileID, 129 fValid. Saves have 3-5 slots, 2 valid: profile 162 (V:R's
   jeep) in group 50 or 51 and 163 (the helicopter) at B13, and Skyrider (97) as a
   passenger.
2. **New:** also 132 bytes, so the byte count matches. The field offsets do not: UINT16
   ubVehicleType at 6, so the sector fields shift by 2; ubDriver is SoldierID; ubProfileID
   is a UINT16 at 128; fValid moved to 130 (`vr/Tactical/Vehicles.h`). The memcpy at
   `vr/Tactical/Vehicles.cpp:2403` **diverges in content**: wrong sectors and types, and
   the profile gets garbage. Then `ubVehicleType = ubProfileID` (`:2500`) spreads the
   error. Nothing at VR version 13 changed this block; the vehicle-group *count* change
   lives in the "Extra Vehicle Info" block (`VRLoadVehicleGroupCount`,
   `vr/Vengeance/VRVehicleList.cpp:196-212`), which refuses a VR 0 save. That is for the
   auditor of that block.
3. **Fix:** a V:R-0 branch. Read 132 bytes into an old-layout struct and convert field by
   field. Remap the passenger profiles *before* `FindSoldierByProfileID` (`:2418-2427`),
   which runs during the load.
4. **Remap:** ubProfileID/ubVehicleType 160 → 660 and 162 → 662. 163 and 164 stay
   helicopter and tank **in this context** (as I.M.P. merc profiles they become 663/664).
   ubDriver is an old soldier slot; its value looks stale (11, 24, 14, 15 with no
   passengers), so set it to NOBODY when no passenger is aboard. ubMovementGroup (50/51)
   stays.
5. Nothing lost.

## 22. Militia Movement

Not in a 151 save. The new loader returns at once for version < MILITIA_PATH_PLOTTING (162)
after `DeleteAllMilitiaPaths()` (`vr/Strategic/MilitiaSquads.cpp:1649-1661`). Reads correctly;
paths start empty. V:R's militia orders and commanders (VR versions 11 and 12) are blocks at
the end of the file, outside this part.

---

## Hardest problems

1. **Three upstream layout changes with no version branch:** SECTORINFO, UNDERGROUND and
   GROUP/ENEMYGROUP (UINT8 → UINT16 counts, commit 508310be3), and 40 squads (commit
   9b83d6a3b). The current loader cannot read *any* pre-2024 save in these blocks, so
   old-layout readers are unavoidable.
2. **Lookups by profile during the load:** PLAYERGROUP (`VRGroupMemberFromSave`) and
   vehicle passengers (`FindSoldierByProfileID`) need the old-to-new profile remap inline,
   not in the post-load pass.
3. **Ambiguous old profile numbers:** 163/164 mean helicopter/tank or the I.M.P. ladies,
   and 140/141/143 mean V:R's Iggy/Morris/Ayala or 1.13's hitmen. A save remap needs
   context (vehicle list, I.M.P. flag, sector). `VRProfileFromOldMap` covers maps only.
4. **NPC Info** overwrites the converted scripts with old-numbered records. Rebuild from
   the new scripts and carry only the "said" flags.
5. **Garbage high bytes** where UINT8 became ProfileID inside a padded struct: email
   ubSender, DEALER_SPECIAL_ITEM owner, NPCQuoteInfo ubFiller/High, VEHICLETYPE. The byte
   counts agree, so the load does not fail; the values are silently wrong.
6. **Finances and history dat files** need re-encoding to 2-byte second codes after they
   are written out.
