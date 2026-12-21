# Old V:R saves, part 1: header to soldier structure

> Read from the 2014 source, today's source and 13 real old saves. `../../tools/oldsave_reader.py` walks this
> layout. File:line citations may have moved since; `source/` is the 2014 source, `vr/` this repository.

Scope: save header and its GAME_OPTIONS, the GAME_OPTIONS copy read at version 151, Tactical Status,
Game Clock, Strategic Events, Laptop Info, Merc Profiles, Soldier Structure.

Trees: OLD = the 2014 source (writer `SaveGame`, source/SaveLoadGame.cpp:3238). NEW = this repository
(loader `LoadSavedGame`, vr/Ja2/SaveLoadGame.cpp:6243). Both are 32-bit MSVC builds (vr/CMakePresets.json:15-16
"x86"), so pointer members are 4 bytes in both and raw struct dumps keep the same padding rules.

Method: struct layouts computed with natural alignment from the headers, then checked against the 12 real saves.
All 12 saves walk cleanly from byte 0 to the end of the soldier block with the
layouts below. SaveGame01.sav (and its copy SaveGame11.sav) reproduces every block boundary in
`LoadGameFilePos 8.txt` exactly (13298 / 271138 / 681943 / 1041487), so that log belongs to SaveGame01.

All 12 saves: uiSavedGameVersion 151, zGameVersionNumber "Build 22.07.24", V:R byte (header offset 1321) = 0.

Byte budget of SaveGame01.sav:

| Block | Old offset | Size | Formula |
|---|---|---|---|
| Header | 0 | 1324 | sizeof(SAVED_GAME_HEADER) |
| GAME_OPTIONS copy | 1324 | 515 | sizeof(GAME_OPTIONS) |
| Tactical Status | 1839 | 669 | 664 + 2 + 2 + 1 |
| Game Clock | 2508 | 62 | fixed |
| Strategic Events | 2570 | 10728 | 4 + 28 * 383 |
| Laptop Info | 13298 | 257840 | 257840 + 804 * orders + 8 * payouts |
| Merc Profiles | 271138 | 410805 | 255 * (951 + 12 * invsize), invsize 55 in every save |
| Soldier Structure | 681943 | 359544 | 254 flags + per active soldier (see section 7) |

---

## 1. Save header (SAVED_GAME_HEADER)

### 1.1 What the old exe writes
Raw `FileWrite(&SaveGameHeader, sizeof(SAVED_GAME_HEADER))`, source/SaveLoadGame.cpp:3551; struct
source/SaveLoadGame.h:39-77. Size 1324 (confirmed: GAME_OPTIONS copy starts at 1324 in every save).

| Field | Old offset | New offset (vr/Ja2/SaveLoadGame.h:39-66) |
|---|---|---|
| uiSavedGameVersion | 0 | 0 |
| zGameVersionNumber[16] | 4 | 4 |
| sSavedGameDesc[128] (CHAR16) | 20 | 20 |
| uiFlags | 276 | 276 |
| uiDay | 280 | 280 |
| ubHour, ubMin | 284, 285 | 284, 285 |
| sSectorX, sSectorY | 286, 288 | 286, 288 |
| bSectorZ | 290 | 290 |
| **ubNumOfMercsOnPlayersTeam** | **291, UINT8** | **292, UINT16** |
| iCurrentBalance | 292 | 296 |
| uiCurrentScreen | 296 | 300 |
| fAlternateSector, fWorldLoaded, ubLoadScreenID | 300, 301, 302 | 304, 305, 306 |
| sInitialGameOptions (515) | 303 | 307 |
| uiRandom | 820 | 824 |
| ubFiller | 824..1323 (500) | 828..1320 (493) |
| ubVRSaveGameVersion | (filler, 0) | 1321 |

Total 1324 in both, so the buffer position after the header is right, and the V:R byte at 1321 really reads 0
(it is inside the old filler, which is zero in all 12 saves).

### 1.2 What the new loader reads
`LoadDataFromBuffer(&SaveGameHeader, ..., sizeof(SAVED_GAME_HEADER))`, vr/Ja2/SaveLoadGame.cpp:6380. Same byte
count, but every field from `ubNumOfMercsOnPlayersTeam` on is misplaced: the UINT8 became UINT16 (1.13's change,
no version branch), shifting the rest by 4. Consequences in `LoadSavedGame`:
- `ubLoadScreenID` (6479) reads old GAME_OPTIONS byte 3 (ubDifficultyLevel).
- `fAlternateSector` (6517) reads old GAME_OPTIONS byte 1 (fAirStrikes); `fWorldLoaded` (6534, 6577) reads old byte 2
  (ubGameStyle, 0 in these saves), so the loader would believe no world was loaded.
- `CalcJA2EncryptionSet` (6393, def. 11143) gets garbage. Harmless at 151: nothing in the old writer or the new loader
  uses the encrypted read/write functions at this version (no call sites outside the version<87/<102 branches).
- The save/load screen (`LoadSavedGameHeader`, vr/Ja2/SaveLoadScreen.cpp:1785; display at 1621-1629) shows wrong
  difficulty, Bobby Ray settings and balance. uiDay, ubHour, ubMin, sector and description are still right.
- Before any of that, `VRCanLoadSaveGameVersion` (6398) refuses VR byte 0 (`VR_SAVE_OLDEST_LOADABLE` =
  `VR_SAVE_PLAYER_VEHICLES_32`, vr/Vengeance/VRSaveGame.h:80).

### 1.3 Minimal change
- Add `OLD_VR_SAVED_GAME_HEADER` (old layout: UINT8 ubNumOfMercsOnPlayersTeam, ubFiller[500];
  `static_assert(sizeof == 1324)`). Detect old V:R as `uiSavedGameVersion == SNITCH_TRAIT_EXTENDED (151) &&
  ubVRSaveGameVersion == 0`, reinterpret the same 1324 bytes and copy field by field into the new header. Do it in a
  shared helper called from both `LoadSavedGame` (right after 6380) and `LoadSavedGameHeader` (SaveLoadScreen.cpp:1785).
- Let `VRCanLoadSaveGameVersion` accept that combination (it now only checks the byte).
- Set `guiCurrentSaveGameVersion = 151` (already the header value) and `gubVRLoadingSaveGameVersion = 0`.

### 1.4 Remapping
sSectorX/Y/bSectorZ (sector), ubLoadScreenID (load-screen enum, V:R may have new screens). ubNumOfMercsOnPlayersTeam
and iCurrentBalance are display only.

### 1.5 No place for
Nothing.

---

## 2. GAME_OPTIONS (header copy and the copy read at version 151)

### 2.1 What the old exe writes
Twice: inside the header at 303 (source/SaveLoadGame.cpp:3360 memcpy, plus explicit field copies 3385-3399), and as
a standalone copy right after the header, source/SaveLoadGame.cpp:3563 ("CHRISL: Added here so we can get game
options earlier"). The two copies are identical in all 12 saves. Struct source/GameSettings.h:217-248, size 515.

### 2.2 Byte-by-byte comparison (old source/GameSettings.h:217-248, new vr/Ja2/GameSettings.h:310-341)

| Byte | Old | New | Effect when read raw |
|---|---|---|---|
| 0 | fGunNut | fGunNut | same |
| 1 | fAirStrikes | fAirStrikes | same |
| 2 | ubGameStyle | ubGameStyle | same |
| 3 | ubDifficultyLevel | ubDifficultyLevel | same |
| 4 | fTurnTimeLimit | fTurnTimeLimit | same |
| 5 | fIronManMode | fIronManMode | same |
| 6 | ubBobbyRayQuality | ubBobbyRayQuality | same |
| 7 | ubBobbyRayQuantity | ubBobbyRayQuantity | same |
| 8 | ubInventorySystem | ubInventorySystem | same |
| 9 | ubAttachmentSystem | ubAttachmentSystem | same |
| 10 | ubSquadSize | ubSquadSize | same |
| 11 | ubMaxIMPCharacters | ubFiller1 | value lost; V:R now keeps it in gVRGameOptions.ubMaxIMPCharacters |
| 12 | fNewTraitSystem | fNewTraitSystem | same |
| 13 | fEnemiesDropAllItems | ubFiller2 | lost (1.13 moved it to the ini) |
| 14 | ubProgressSpeedOfItemsChoices | ubProgressSpeedOfItemsChoices | same |
| 15 | fInventoryCostsAP | ubFiller3 | lost (ini) |
| 16 | fUseNCTH | ubFiller7 | lost (now gGameExternalOptions.fUseNCTH, ini) |
| 17 | fImprovedInterruptSystem | ubFiller4 | lost (ini) |
| 18 | fBackGround | ubFiller5 | lost (ini) |
| 19 | fFoodSystem | ubFiller6 | lost (ini) |
| 20 | **fDieHardMode** (V:R) | **ubIronManMode** | **misread**: old Die Hard flag becomes 1.13's extra-difficulty level |
| 21..514 | ubFiller[494] | ubFiller[494] | zero in all 12 saves |

Values seen: bytes 0-20 = `1 0 0|1 2 0 0 2 2 0|1 0|1 8 1 1 0 2 0 0 0|1 1 0 0` (Die Hard 0 in every save; SaveGame12 has
BR quality/quantity 10 and squad size 10).

### 2.3 What the new loader reads at 151
`guiCurrentSaveGameVersion >= MOVED_GENERAL_INFO (120)`, so vr/Ja2/SaveLoadGame.cpp:6410-6419 reads the standalone
515-byte copy into gGameOptions. Byte count is exact. The squad-size/resolution and inventory-system checks
(6432-6467) then work on correct values.

### 2.4 Minimal change (post-read, in the VR 0 branch)
- `gVRGameOptions.fDieHardMode = byte 20`; `gVRGameOptions.ubMaxIMPCharacters = byte 11`;
  `gVRGameOptions.fIncrementalIMPPrice` from nothing in the save (old exe took DYNAMIC_IMP_PROFILE_COST from its ini;
  decide a default). vr/Vengeance/VRGameOptions.h:26-32.
- `gGameOptions.ubIronManMode = 0` (or derive from fIronManMode, byte 5). Clear ubFiller1..7.
- Do the same on the header copy for the save/load screen.
- Note: `VRLoadOwnBlocks` (vr/Vengeance/VRSaveGame.cpp, called at vr/Ja2/SaveLoadGame.cpp:7850) is not version gated,
  because nothing below VR 14 loads today. For VR 0 it must be skipped and gVRGameOptions filled as above.

### 2.5 No place for
fEnemiesDropAllItems, fInventoryCostsAP, fUseNCTH, fImprovedInterruptSystem, fBackGround, fFoodSystem: per-game in old
V:R, per-install ini settings in current 1.13. The loader cannot restore them; at most warn if the ini disagrees.

### 2.6 General info at 151 (pointer for whoever owns "Misc info")
The block is written late (source/SaveLoadGame.cpp:3872, raw `sizeof(GENERAL_SAVE_INFO)` at 8272; 2252 bytes in
SaveGame01 per the log) and read at vr/Ja2/SaveLoadGame.cpp:7037 / `LoadGeneralInfo` 10206. It does not consume the
same bytes: first divergence is `ubSMCurrentMercID` (old UINT8, read as UINT16 at 10256), then `ubBoxerID[]` (UINT8 ->
SoldierID, 10261), `bSelectedInfoChar` (INT8 -> INT16, 10339), `HiddenNames[500]` -> `[NUM_PROFILES]` = 1000 (10394,
V:R change), plus fShowAircraftFlag/fShowMobileRestrictionsFlag -> usMapDisplayColourMode/filler1 and
ubManualRestrictMilitia[256] -> ubFiller1. Needs its own VR 0 branch; HiddenNames is profile-indexed (remap).

---

## 3. Tactical Status (TacticalStatusType + world sector)

### 3.1 What the old exe writes
source/SaveLoadGame.cpp:7152-7190: raw `sizeof(TacticalStatusType)` = **664**, then gWorldSectorX (INT16),
gWorldSectorY (INT16), gbWorldSectorZ (INT8) = 669 bytes. Struct source/Tactical/Overhead.h:24-35 (TacticalTeamType,
16 bytes: UINT8 bFirstID, UINT8 bLastID, pad 2, COLORVAL, 6 x INT8/UINT8, pad 2) and 61-170. MAXTEAMS 11
(source/Tactical/Overhead Types.h:28), NUM_CIV_GROUPS 255 in both trees.

Old offsets of the fields that matter: Team[11] 4..179; ubSpottersCalledForBy 206; ubTheChosenOne 207;
fCivGroupHostile[255] 223; ubEnemySightingOnTheirTurnEnemyID 489; ...PlayerID 490; ubEngagedInConvFromActionMercID
495; ubEnemyKilledOnAttack 574; ubLastQuoteProfileNUm 590; ubCantGetThroughID 600; ubLastRequesterTargetID 603;
bNumFoughtInBattle[11] 613; ubPaddingSmall 634; ubEnemyKilledOnAttackKiller 641; ubLastRequesterSurgeryTargetID 660;
ubInterruptPending 661; ubDisablePlayerInterrupts 662; end 664. (Offsets = old struct offset + 0; add 1839 for the file.)

Real data (SaveGame04): Team ranges 0-33, 38-101, 102-141, 142-181, 206-245, 246-253 (planning), teams 6-10 empty;
world sector (9,7,0).

### 3.2 What the new loader reads
`LoadTacticalStatusFromSavedGame`, vr/Ja2/SaveLoadGame.cpp:9211-9333, field by field, **no branch for any of the
widened fields**. New struct vr/Tactical/Overhead.h:24-35 / 61-175; new TacticalTeamType is 20 bytes (SoldierID
bFirstID/bLastID/ubLastMercToRadio, INT16 bMenInSector).
- Diverges at the first field after uiFlags: **Team** is read as `sizeof(gTacticalStatus.Team)` = 220 raw bytes
  (9219) where the file has 176.
- Further unversioned widenings (old UINT8 -> new UINT16): ubSpottersCalledForBy (9227), ubTheChosenOne (9228),
  ubEnemySightingOnTheirTurnEnemyID/PlayerID (9246-9247), ubEngagedInConvFromActionMercID (9252), ubEnemyKilledOnAttack
  (9272), ubCantGetThroughID (9285), ubEnemyKilledOnAttackKiller (9301), ubLastRequesterSurgeryTargetID (9315) - all
  1.13's ITS change (commit history: the `INCREASED_TEAMSIZES` branch pattern removed in f3194718e).
- V:R widenings to ProfileID: ubLastQuoteProfileNUm (9281), ubLastRequesterTargetID (9288).
- `ubPaddingSmall` (old 634, read by the old loader source/SaveLoadGame.cpp:7293) no longer exists and is not read.
- The size check `numBytesRead != sizeof(TacticalStatusType)` (9330: 720 new vs 664 old) fails.
- Then the team-size check (9337-9405) compares file ranges with the ini; an old player team of 34 slots is refused
  if MAX_NUMBER_PLAYER_MERCS + MAX_NUMBER_PLAYER_VEHICLES < 34.

### 3.3 Minimal change
VR 0 branch at the top of `LoadTacticalStatusFromSavedGame`: read 664 bytes into an `OLD_VR_TACTICALSTATUS` mirror
(old layout, `static_assert(sizeof == 664)`), convert field by field into gTacticalStatus, then read the three
sector values as now. (A field-by-field patch is also possible: Team read as 11 x 16 bytes, the 9 soldier-id and 2
profile fields with element size 1, ubPaddingSmall read, size check against 664; the mirror is less error prone.)
Team ranges: rebuild from `bDefaultTeamRanges` + ini as `InitOverhead` does (vr/Tactical/Overhead.cpp:388, 672-705)
rather than keeping the old 0-33 / 38-101 ... ranges, so the new slot layout holds (see 7.4).

### 3.4 Remapping
- Soldier ids (old 254 = NOBODY, map to new NOBODY 1310; others via the slot map of 7.4): Team[].ubLastMercToRadio,
  ubSpottersCalledForBy, ubTheChosenOne, ubEnemySightingOnTheirTurnEnemyID/PlayerID, ubEngagedInConvFromActionMercID,
  ubEnemyKilledOnAttack, ubEnemyKilledOnAttackKiller, ubCantGetThroughID, ubLastRequesterSurgeryTargetID.
- Profiles: ubLastQuoteProfileNUm, ubLastRequesterTargetID (both hold profile numbers, vr/Tactical/Handle UI.cpp:2898).
- Civ groups: fCivGroupHostile[255] is indexed by civ group (remap if V:R renumbered groups, see VRCivGroups).
- Sectors: ubLastBattleSectorX/Y, bGuideDescriptionSectorX/Y, gWorldSectorX/Y/Z.
- Per team: bNumFoughtInBattle[11], Team[].bMenInSector (INT8 -> INT16).

### 3.5 No place for
ubPaddingSmall (padding). Nothing else.

---

## 4. Game Clock

### 4.1 Old
source/Strategic/Game Clock.cpp:871-952: INT32, 4 x 1-byte, 2 x UINT32, UINT8, 2 x UINT32, UINT8, UINT32, 4 x
BOOLEAN, 2 x UINT32, gubUnusedTimePadding[20] = **62 bytes** (confirmed 2508 -> 2570).

### 4.2 New
vr/Strategic/Game Clock.cpp:950-970: identical sequence and sizes, TIME_PADDINGBYTES 20 (vr/Strategic/Game Clock.cpp:105).
**Reads correctly.**

### 4.3 Change
None.

### 4.4 Remapping / 4.5 No place for
None.

---

## 5. Strategic Events

### 5.1 Old
source/Strategic/Game Events.cpp:657-700: UINT32 count, then raw `STRATEGICEVENT` per event. Struct
(source/Strategic/Game Events.h): next pointer 4, uiTimeStamp, uiParam, uiTimeOffset, ubEventType, ubCallbackID,
ubFlags, bPadding[6] = 25 -> **28 bytes**. 296-687 events in the samples.

### 5.2 New
vr/Strategic/Game Events.cpp:742-800: same count + raw 28-byte records (struct unchanged, x86). **Reads the right
number of bytes.**

### 5.3 Change
None to the reader. Post-load pass needed (5.4).

### 5.4 Remapping
- **Callback ids** (source/Strategic/Game Event Hook.h vs vr/Strategic/Game Event Hook.h): 1-79 identical
  (EVENT_CHANGELIGHTVAL=1 .. EVENT_POSTAL_SERVICE_SHIPMENT=79). Old 80 EVENT_PARATROOPERS_FLIGHT and 81
  EVENT_PARATROOPERS_ATTACK do not exist in the new game (V:R has no paratroopers any more) -
  delete them. Old 82 EVENT_HELICOPTER_HOVER_FOR_A_MINUTE -> new 80; old 83 EVENT_HELICOPTER_REFUEL_FOR_A_MINUTE -> new 81.
  New 82-114 have no old counterpart. None of 80-83 occur in the 12 samples, but the remap is still required.
- **uiParam carrying ids** (handler in vr/Strategic/Game Event Hook.cpp):
  - soldier id: EVENT_DELAYED_HIRING_OF_MERC (223, MercArrivesCallback(SoldierID)), EVENT_MERC_CONTRACT_OVER (249),
    EVENT_ADDSOLDIER_TO_UPDATE_BOX (252), EVENT_RPC_WHINE_ABOUT_PAY (430). All player-team slots; identity if player
    slots keep their numbers (7.4).
  - profile: EVENT_AIM_RESET_MERC_ANNOYANCE (182), EVENT_MERC_COMPLAIN_EQUIPMENT (271), EVENT_REMOVE_ASSASSIN (424),
    EVENT_MERC_MERC_WENT_UP_LEVEL_EMAIL_DELAY (442).
  - item: EVENT_UPDATE_BOBBY_RAY_INVENTORY (199, usItemIndex) - 2127 such events across the samples, item remap needed.
  - fact / NPC action: EVENT_SET_BY_NPC_SYSTEM (293): `< 10000` = fact number, `>= 10000` = 10000 + NPC action
    (NPC_SYSTEM_EVENT_ACTION_PARAM_BONUS, both trees); V:R's own are caught first by VRNPCSystemEvent.
  - group id: EVENT_GROUP_ARRIVAL (266) - must match the groups block.
  - sector (SECTOR(x,y)): EVENT_CHECK_ENEMY_CONTROLLED_SECTOR (372), EVENT_CREATURE_ATTACK (366),
    EVENT_INVESTIGATE_SECTOR (417).
  - other tables: EVENT_PROCESS_TACTICAL_SCHEDULE (schedule id), EVENT_MAKE_CIV_GROUP_HOSTILE (civ group),
    EVENT_MEANWHILE (meanwhile id), EVENT_POSTAL_SERVICE_SHIPMENT (shipment id), EVENT_PAY_LIFE_INSURANCE /
    INSURANCE_INVESTIGATION_* (index into the laptop payout array), EVENT_MERC_LEAVE_EQUIP_IN_* (leave-list slot),
    EVENT_AMBIENT (runtime sound handle; stale in old and new alike).
- Recurring events that a new V:R game schedules at start (ASD, weather, raids, mini events, rebel command ...) are
  absent from old saves; the post-load pass has to add them as new-game init does.

### 5.5 No place for
The two paratrooper events.

---

## 6. Laptop Info (LaptopSaveInfoStruct)

### 6.1 Old
source/Laptop/laptop.cpp:6834-6877: raw `sizeof(LaptopSaveInfoStruct)` = **257840** (struct
source/Laptop/LaptopSave.h:24-171; MAXITEMS 16001, STORE_INVENTORY 8 bytes), then
`804 * usNumberOfBobbyRayOrderItems` if usNumberOfBobbyRayOrderUsed, then `8 * ubNumberLifeInsurancePayouts` if
ubNumberLifeInsurancePayoutUsed. All 12 samples: no orders, payouts used 0 or 1 with count 0 (so 0 bytes).
Key offsets: iBookMarkList 24; ubDead/Left/OtherCharactersList (INT16[256] each) 110/622/1134;
BobbyRayInventory 1654; BobbyRayUsedInventory 129662; order pointer 257672, counts 257676/257677; payout pointer 257680,
counts 257684/257685 (struct offsets); sLastHiredMerc 257716; ubLastMercAvailableId 257752; uiJohnEscortedDate 257756;
bJohnEscorted 257760; ubJohnPossibleMissedFlights 257761; bPadding[77] 257762-257838.

### 6.2 New
vr/Laptop/laptop.cpp:7201-7270, raw `sizeof(LaptopSaveInfoStruct)` (vr/Laptop/laptopsave.h:70-191), also **257840**:
identical up to ubLastMercAvailableId, which is now ProfileID (old byte + one padding byte); the old bPadding[77] region
now holds dMilitiaVolunteerPool, dMilitiaGun/Armour/MiscPool, dIntelPool, usMapIntelFlags, sIntelInfoForThisHour[2],
sRaidBloodcats/Zombies/Bandits and bPadding[36] - all read from old zero padding, i.e. zero.
- BobbyRayOrderStruct: 804 in both - reads correctly.
- **LIFE_INSURANCE_PAYOUT diverges**: old 8 bytes (BOOLEAN, UINT8 ubSoldierID, UINT8 ubMercID, INT32), new 12 bytes
  (BOOLEAN, SoldierID, ProfileID, pad, INT32) - vr/Laptop/laptopsave.h:24-30. With any payout in the file the new loader
  reads 12*n bytes instead of 8*n and everything after is shifted. Not triggered by the 12 samples.

### 6.3 Minimal change
In `LoadLaptopInfoFromSavedGame`, VR 0 branch: after the raw read, `ubLastMercAvailableId &= 0xFF` (high byte is old
padding); read payouts as an `OLD_VR_LIFE_INSURANCE_PAYOUT[ n ]` (8 bytes each) and convert. Zero the new float pools
explicitly rather than trusting the padding.

### 6.4 Remapping
- Profiles: ubDeadCharactersList / ubLeftCharactersList / ubOtherCharactersList (INT16 profile numbers, -1 empty),
  sLastHiredMerc.iIdOfMerc, payout ubMercID; ubLastMercAvailableId and gubLastMercIndex index the M.E.R.C. roster
  (check that the roster order is the same); iIMPIndex.
- Soldier id: payout ubSoldierID.
- Items: BobbyRayInventory[].usItemIndex, BobbyRayUsedInventory[].usItemIndex (and the arrays themselves are indexed by
  item number, so the whole table must be re-keyed), order BobbyRayPurchase[].usItemIndex / usBobbyItemIndex.
- Bookmarks: iBookMarkList values are fine (new bookmarks were appended after the old ones).

### 6.5 No place for
Nothing lost.

---

## 7. Merc Profiles (MERCPROFILESTRUCT)

### 7.1 Old
`SaveMercProfiles` source/SaveLoadGame.cpp:6312-6324 loops NUM_PROFILES = **255** (source/Tactical/soldier profile
type.h:8); `MERCPROFILESTRUCT::Save` source/SaveLoadGame.cpp:1579-1634 writes: raw POD `SIZEOF_MERCPROFILESTRUCT_POD`
= **840**, int invsize, invsize x (int item, int status, int number), STRUCT_Records 104, UINT16 usBackground,
UINT8 ubSnitchExposedCooldown. Record = 951 + 12 * invsize; invsize is 55 for all 255 profiles in all 12 saves
(1611 bytes each, 410805 total, confirmed against the log).
Old POD offsets that matter: ubFaceIndex 108 (UINT8), PANTS 109, bEvolution 232, bLearnToHate 235, bSkillTraits 270,
bBuddy[5] 358, bHated[5] 363, bLearnToLike 494, bMercOpinion[255] 516-770, usStrategicInsertionData 790 (UINT16),
uiProfileChecksum 816, endOfPOD 840.

### 7.2 New
`LoadSavedMercProfiles` vr/Ja2/SaveLoadGame.cpp:8323 loops NUM_PROFILES = **1000** (vr/Tactical/soldier profile
type.h:8). `MERCPROFILESTRUCT::Load(CHAR8**)` 1876-2301 (VR opinion branch at 2162), field by field, new POD 1600:
- **First divergence: ubFaceIndex** (1901), read as UINT16 at old offset 108 (swallows PANTS[0]). V:R change
  (VR_SAVE_WIDE_PROFILE_TABLES, VR 7) with no branch.
- bLearnToHate (1921) ProfileID, bBuddy[5]/bHated[5] (1999-2000) ProfileID, bLearnToLike (2047) ProfileID: V:R changes
  (VR 4), no branch.
- bMercOpinion (2056) reads `sizeof` = 1000 bytes (NUMBER_OF_OPINIONS = NUM_PROFILES, V:R VR 7) where the file has 255;
  the ENLARGED_OPINIONS (141) branch is taken because 151 >= 141.
- POD size check `numBytesRead + buffer != SIZEOF_MERCPROFILESTRUCT_POD` (2116) fails (840 vs 1600).
- Things that do work at 151: bEvolution -> fRegresses (GROWTH_MODIFIERS branch 1909-1918), usStrategicInsertionData
  read as UINT16 (MERC_PROFILE_INSERTION_DATA branch 2079-2087), inventory, records (104 in both; old zFiller1-9 are the
  new usInterrogations..usPointsHealed, all zero), usBackground UINT16 (>= BACKGROUNDS_FIX_UINT8), ubSnitchExposedCooldown
  (>= SNITCH_TRAIT_EXTENDED), no opinion tables / voice / type / growth read (all versions > 151). Checksum formula is
  identical in both trees (Soldier Control.cpp GetChecksum).
- Loop count: after 255 records the new loop keeps reading 745 more, into the soldier block.

### 7.3 Minimal change
- `LoadSavedMercProfiles`: for VR 0 loop 255 and load record N into `gMercProfiles[ map(N) ]` (old->new profile map);
  profiles with no old record keep their data from the XML (the existing "bLifeMax <= 0 -> keep" logic already covers
  empty ones).
- `MERCPROFILESTRUCT::Load`: VR 0 branches reading ubFaceIndex, bLearnToHate, bLearnToLike with element size 1,
  bBuddy/bHated as 5 single bytes each, bMercOpinion as 255 bytes; POD size check against 840. Verify the checksum on
  the raw old values, before any item/profile remap.
- After load: `usVoiceIndex = cnt` (8346, version < SEPARATE_VOICESETS) and `Type = gProfileType[cnt]` (8352, < PROFILETYPE_STORED)
  use the slot number; with remapping they must use the new profile number (or V:R's voice table).

### 7.4 Remapping
- Profile numbers: the record slot itself; bBuddy[5], bHated[5], bLearnToLike, bLearnToHate (old 255 = empty ->
  `VRListedProfileFromData`, vr/Vengeance/VRProfileLists.h, then map); bMercOpinion[255] is indexed by profile -> re-key
  into [1000].
- Face: ubFaceIndex (V:R faces are numbered like profiles now).
- Items: inv[] (and bInvStatus/bInvNumber stay with them).
- Sector: sSectorX, sSectorY, bSectorZ, ubStrategicInsertionCode/usStrategicInsertionData, sGridNo/sPreCombatGridNo
  (gridnos only if a map changed).
- Tables: usBackground (background index), bSkillTraits[30] and bCharacterTrait, bDisability (enums), ubCivilianGroup,
  bTown, ubQuoteRecord/ubQuoteActionID/ubLastQuoteSaid (NPC script state), usRoomRangeStart/End (map rooms),
  bMercTownReputation[20] (town index).

### 7.5 No place for
Nothing in the profile itself; the new profile has extra state (dynamic opinions, voice, type, growth modifiers) that
starts at defaults.

---

## 8. Soldier Structure (SOLDIERTYPE, inventory, path, keys)

### 8.1 Old
`SaveSoldierStructure` source/SaveLoadGame.cpp:6380-6456 loops **TOTAL_SOLDIERS = 254** (8 planning + 32 mercs + 6
vehicles + 64 enemies + 40 creatures + 64 militia + 40 civilians, source/Tactical/Overhead Types.h:278-300): one flag
byte per slot; for an active slot `SOLDIERTYPE::Save` (1637-1680) then the merc path then the key ring.
Per active soldier (confirmed in all 12 saves; SaveGame01 ends exactly at 1041487):

| Part | Size |
|---|---|
| POD, raw `SIZEOF_SOLDIERTYPE_POD` | **1416** |
| Inventory: int count (55), per slot OBJECTTYPE + int bNewItemCount + int bNewItemCycleCount | variable |
| OBJECTTYPE: POD 5 (usItem, ubNumberOfObjects, ubMission, fFlags) + int stack size + per stacked object: ObjectData 48 + int attachment count + attachments (recursive OBJECTTYPE) + LBENODE if active LBE | variable |
| LBENODE: POD 16 (lbeClass, lbeIndex, UINT8 ubID, ZipperFlag, uniqueID, checksum) + int count + OBJECTTYPEs | variable |
| STRUCT_AIData | **624** (bOppList[246] 0, ubLastMercToRadio 272, ubXRayedBy 322, ubCaller 359, ubInterruptCounter[246] 375) |
| STRUCT_Flags | 88 |
| STRUCT_TimeChanges | 44 |
| STRUCT_TimeCounters | 40 |
| STRUCT_Drugs | 192 (6 x DRUG_TYPE_MAX 32) |
| STRUCT_Statistics | 43 |
| STRUCT_Pathing | 92 |
| merc path: UINT32 n + 20 * n (PathSt) | variable |
| key flag byte + 64 * 2 if set (NUM_KEYS 64) | 1 or 129 |

Slots in use in the samples: player 0-32, enemies 38+, creatures 102+, militia 142+, civilians 206+; up to 53 soldiers.
The player team range in the file is 0-33, so slot 32 or 33 is a vehicle slot (vehicles take the last
ubGameMaximumNumberOfPlayerVehicles slots of the team, vr/Tactical/Soldier Create.cpp:805).

### 8.2 New
`LoadSoldierStructure` vr/Ja2/SaveLoadGame.cpp:8462-8620; `SOLDIERTYPE::Load(CHAR8**)` 3459-4300.
- **Slot count**: loops `TOTAL_SOLDIERS` = **1310** (vr/Tactical/Overhead Types.h:281-298: 254 mercs + 32 vehicles + 4 x
  256; no planning slots) instead of 254 flag bytes (8473, 8479).
- **POD, first divergence at ubID**: read as UINT16 (3472) - this happens to swallow old bReserved1 (offset 1, zero), so
  bytes still line up until **ubOppNum** (old offset 53, UINT8; read as UINT16 at 3503). After that the field-by-field
  reader drifts. Full list of differences (old layout parsed from source/Tactical/Soldier Control.h:976-1498, total
  1416 = file; new 1508):
  - widened without a version branch (old UINT8 -> SoldierID/UINT16, 1.13 ITS): ubOppNum 53, ubAttackerID 138,
    ubPreviousAttackerID 139, ubServicePartner 706, ubSuppressorID 978, ubTargetID 1005, ubAutoBandagingMedic 1061,
    ubRobotRemoteHolderID 1062, ubLastEnemyCycledID 1096, ubCTGTTargetID 1108, bOverrideMoveSpeed 1153 (INT8 -> SoldierID),
    ubNextToPreviousAttackerID 1204;
  - widened by V:R: ubProfile 813 (UINT8 -> ProfileID);
  - added in 1.13, read unconditionally: sWalkToAttackMovementMode (3659), sWalkToAttackEndDirection, bAimMeleeLocation
    (3693), ubMilitiaAssists (3847), sNonNPCTraderID, usDragPersonID (3849), sDragCorpseID, usChatPartnerID (3857);
  - removed: bPoisonBleeding 1227, bPoisonLife 1228, bPoisonSum 1229, bPoisonResistance 1230, bPoisonAbsorption 1232
    (V:R/1.13 poison; the new loader no longer reads them);
  - tail: old ubFiller[20] at 1392 + usSoldierFlagMask2 at 1412; the new < DISEASE_SYSTEM branch reads a 10-byte
    ubFiller then usSoldierFlagMask2 (3995-4060), which does not match the old 20-byte filler;
  - final check `numBytesRead != SIZEOF_SOLDIERTYPE_POD` (4110-4112) fails.
  - Still UINT8 in the new struct although it holds a soldier id: ubDelayedMovementCauseMerc (old 166, new 170) - a
    1.13 oversight; ids above 255 truncate.
- **ObjectData**: 48 bytes in both, but the bomb sub-struct moved: old ubBombOwner UINT8 at 7, bActionValue 8,
  ubTolerance 9; new SoldierID ubBombOwner at 8, bActionValue 10, ubTolerance 11 (vr/Tactical/Item Types.h:405-420).
  ubImprintID old UINT8 at 14 + endOfPOD byte 15, new ProfileID 14-15. Old bDirtLevel (FLOAT, 32) is now bFiller.
  1.13 has a converter for the bomb move (`ObjectData::operator=(const ObjectData_PRE_ITS&)`, vr/Tactical/Item Types.cpp:1180,
  with V:R's fix VRMapItemDataFromOldLayout), used only for maps.
- **LBENODE**: POD 16 old vs **20** new (ubID UINT8 -> SoldierID moves uniqueID/checksum), read raw (627-660). Any active
  LBE in a soldier's inventory shifts everything after it. No LBE nodes occur in the 12 samples (two use the new
  inventory), but the format allows them.
- **STRUCT_AIData** (4124-4214): bOppList read as 1310 bytes (old 246), ubXRayedBy and ubCaller as UINT16, ubInterruptCounter
  as 1310 bytes (old 246); size check against sizeof = 2756 fails.
- Flags 88, TimeChanges 44, TimeCounters 40, Statistics 43, Pathing 92: unchanged, read correctly.
- Drugs: < DRUG_SYSTEM_REDONE branch reads and discards 192 bytes (4237) - byte count right, content dropped.
- Merc path: same format. Keys: < MORE_LOCKS_AND_KEYS branch reads 64 x 2 (8548) - right, but it writes to
  `Menptr[cnt].pKeyRing`, i.e. assumes the created soldier's id equals the loop counter.
- `TacticalCreateSoldier` with fUseExistingSoldier (8525) keeps the saved ubID, so the slot is whatever ubID says.

### 8.3 Minimal change
The new soldier reader cannot be made to fit with a couple of branches: some 25 fields differ, there is a
1310-vs-246 array pair in AIData, and the tail filler differs. Recommended:
- VR 0 branch in `LoadSoldierStructure`: loop 254 flag bytes; for each active soldier read the 1416-byte POD into an
  `OLD_VR_SOLDIERTYPE_POD` mirror (generated from source/Tactical/Soldier Control.h:976-1498 with `static_assert(sizeof == 1416)`),
  convert by name into a fresh SOLDIERTYPE, read the inventory with the existing `Inventory::Load` but with a VR 0 branch
  in `LBENODE::Load` (16-byte POD, widen ubID) and an ObjectData fix-up (bomb fields back to their old places, ubImprintID
  low byte, bFiller = 0), read AIData as a 624-byte mirror and re-key bOppList/ubInterruptCounter by the slot map, read
  Flags..Pathing raw, drugs 192 discarded or converted for VRDrugs, then path and keys with `ubId` instead of `cnt`.
- Check `GetChecksum` on the raw old values before remapping items/profile (formula identical in both trees).

### 8.4 Slot map (soldier ids)
Old ranges (default, source/Tactical/Overhead.cpp:367-381): player 0-37, enemy 38-101, creatures 102-141, militia
142-205, civilians 206-245, planning 246-253; NOBODY = 254.
New ranges (vr/Tactical/Overhead.cpp:388-402): player 0-285 (254 mercs + 32 vehicles), enemy 286-541, creatures 542-797,
militia 798-1053, civilians 1054-1309; NOBODY = 1310 (vr/Tactical/Overhead Types.h:489).
Map: player s -> s (but player vehicles: new vehicle search starts at bLastID - maxVehicles + 1; old vehicle slots
32/33 fall in the new merc range, which works because occupied slots are skipped, but any code that tests "slot >= first
vehicle slot" would misjudge them - safer to move vehicles to the new vehicle range and remap their ids);
enemy 38+k -> 286+k; creature 102+k -> 542+k; militia 142+k -> 798+k; civilian 206+k -> 1054+k; planning -> drop; 254/255 -> NOBODY.
Alternative: keep the old ranges from the file (the new loader keeps bFirstID from the file and only widens bLastID,
9378-9405) and remap nothing; V:R's own reason for refusing VR < 13/14 saves was that slot numbers moved, so mixing two
layouts is risky. Recommendation: remap.

### 8.5 Remapping (fields)
- Soldier ids: ubID, ubOppNum, ubAttackerID, ubPreviousAttackerID, ubNextToPreviousAttackerID, ubServicePartner,
  ubSuppressorID, ubTargetID, ubAutoBandagingMedic, ubRobotRemoteHolderID, ubLastEnemyCycledID, ubCTGTTargetID,
  bOverrideMoveSpeed, ubDelayedMovementCauseMerc, aiData.ubXRayedBy, aiData.ubCaller, aiData.ubLastMercToRadio,
  aiData.bOppList[] and aiData.ubInterruptCounter[] (index re-key), LBENODE.ubID, ObjectData.misc.ubBombOwner.
- Profiles: ubProfile, ObjectData.ubImprintID (200 = NO_PROFILE in both).
- Items: every OBJECTTYPE.usItem (inventory, attachments, LBE contents), gun.usGunAmmoItem, misc.usBombItem,
  usAttackingWeapon, gun.ubGunAmmoType (ammo type enum).
- Groups / vehicles: ubGroupID (old 82), iVehicleId (928), bVehicleID (1027), bVehicleUnderRepairID (1160), pGroup
  (pointer, rebuilt).
- Sectors: sSectorX/Y/bSectorZ (920-924), ubPrevSectorID (1097), usItemMoveSectorID (1270), ubStrategicInsertionCode
  (744) / usStrategicInsertionData (748).
- Enums: bAssignment / bOldAssignment (917/918): old SQUAD_1..SQUAD_20 = 0-19 stay; old 20-47 -> +20 (new has 40
  squads); old 29 TRAIN_MOBILE -> new 49 is ASSIGNMENT_UNUSED (choose TRAIN_TOWN or ON_DUTY); old 48
  FACILITY_MANAGE_MINE and 49 FACILITY_MANAGE_OIL_RIG -> new 53 FACILITY_STAFF with the same sFacilityTypeOperated
  (vr/Vengeance/VRForemen.h:24-30). ubDesiredSquadAssignment (979) is a squad number (0-19, fine).
  Also ubBodyType, ubWhatKindOfMercAmI, ubCivilianGroup (984), ubScheduleID (993), ubQuoteRecord/ubQuoteActionID,
  stats.ubSkillTraits[30], usSoldierProfile (militia/enemy profile index), sFacilityTypeOperated.

### 8.6 No place for
bPoisonBleeding/Life/Sum/Resistance/Absorption (poison is now 1.13's diseases; could seed
sDiseasePoints, not required); old drug effects STRUCT_Drugs (new DRUGS has another shape); ObjectData.bDirtLevel (dirt
removed from 1.13); planning-team soldiers (none in the samples); old bReserved1/ubFiller.

---

## 9. Hardest problems

1. Soldier structure: 1.13's ITS widening (UINT8 -> UINT16 soldier ids) and V:R's ProfileID went in without version
   branches in SOLDIERTYPE, AIData (two 246-byte arrays became 1310), LBENODE, ObjectData's bomb fields and
   TacticalStatus. Only a dedicated old-layout mirror reader is safe.
2. Slot layout: 254 old slots vs 1310 new, team ranges move for every team but the player's; every saved soldier id
   (here and in the later blocks: opplists, groups, items' bomb owners, events) needs one consistent map.
3. Profile renumbering (V:R merged characters onto 1.13 numbers): profile records must be loaded into remapped slots and
   every profile-indexed array re-keyed (bMercOpinion, HiddenNames, buddy/hated lists, laptop personnel lists).
4. Items: profile and soldier inventories, Bobby Ray tables (indexed by item number) and 2000+ Bobby Ray restock events
   carry old item numbers.
5. Header field shift makes fWorldLoaded/fAlternateSector/ubLoadScreenID wrong; must be fixed before LoadSavedGame
   decides whether to load a world.
6. Game options: old Die Hard flag lands in ubIronManMode; six per-game options of old V:R are ini settings now.
