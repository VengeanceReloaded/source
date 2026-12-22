# Fixes that could go to 1.13

Faults in 1.13's own code found while porting Vengeance: Reloaded. The code fixes are in place here, marked `// VR:`, unless the row says **open**. Many were found by reading and not reproduced in a running game. **W** marks faults that show only with V:R's additions (profiles above 255, more tiles, rival groups on one team).

Some fixes call V:R code; a pull request needs a plain version. See [overview.md](overview.md) for the layout.

## Saves and loading

| Where | Fault | Fix |
|---|---|---|
| `SaveLoadScreen.cpp` | ENTER that closes a message box also acts on the screen | only ENTER pressed on the screen counts |
| `LoadStrategicAI` | refused reinforcements read at today's garrison count, not the save's | read the saved count |
| `SaveOppListInfoToSavedGame` and loader | byte counts treat four-byte elements as one; three quarters of the last known locations are lost | **open**, changes the save layout |
| `MERCPROFILESTRUCT` save and load | growth modifiers have two bytes, one is saved; negative values break | **open**, same reason |
| `SavePlayerGroupList` and loaders | members saved by profile; two vehicles of one profile get mixed up | soldier number in the unused upper half |

## Vehicles and squads

| Where | Fault | Fix |
|---|---|---|
| `AddVehicleToList` | the eleventh vehicle reads past the group table | group made on demand |
| `AddVehicleToList` | reusing free place 0 replaces the whole list | test for a found place |
| `AddEnemiesToBattle` | endless loop when only vehicles are left and no place is free | leave the loop |
| `AddCharacterToSquad`, `CheckSquadMovementGroups` | vehicle found by profile, so the wrong one of two | compare `bVehicleID` |
| `AddSoldierToVehicle` | no free squad gives index -1 | refuse the merc first |
| `HandleSoldierAI` | an unarmed car runs AI when enemy tanks may move | test for unarmed vehicles alone |
| `GetSectorMvtTimeForGroup` | vehicles use the survivalists and background of the last group on foot | own passengers count |
| same | "diminishing returns" applied again to its own result | **open** for groups on foot |
| `MercArrivesCallback` | squad joined before the sector is set, so groups stay in the wrong sector | set the sector first |
| `CODE_MAXIMUM_NUMBER_OF_PLAYER_SLOTS` | sum without brackets | brackets |

## Assignment menus (`Assignments.cpp`)

| Where | Fault | Fix |
|---|---|---|
| Repair menu | vehicle numbers 3 to 6 clash with SAM, robot, items, cancel | markers above all vehicle numbers |
| Vehicle menu | the seventh vehicle's line cancels; click tables unchecked | same; larger tables |
| Facility menu | shading counts vehicles out of reach; `fFoundVehicle` unset | count reachable ones; set it |
| `DoInterrogation` | militia website email sent with `INDIVIDUAL_MILITIA` off | check the option. Repeated emails until read: **open** |
| `INTEL_MAXINFO` | 128 offers; a team above about 120 crowds out hideouts and raids | 512 |

## Enemy strategy

| Where | Fault | Fix |
|---|---|---|
| `ASD.cpp` | helicopters keep refuelling and raiding from a captured base; the enemy pays for vehicles that cannot arrive | parked ones captured, nothing ordered while the base is lost |
| `IsSectorEnemyControlled` | wrong index into `StrategicMap` | `CALCULATE_STRATEGIC_INDEX` |
| `EnemyHeliMANPADSCheck`, `EnemyHeliSAMCheck` | fire on after the helicopter is down; dead or underground mercs fire | stop; brackets |
| `UpdateEnemyHeli` | every repair counts as affordable | brackets |
| `CreateDownedPilot` | turns the prisoners' group hostile | use the pilots' group |
| `ProcessTransportGroupReachedDestination` | a town in the headquarters' row or column counts as home | use the convoy's own flag |
| Transport groups | convoys leave a headquarters the player holds | check who holds it |
| `StrategicAILookForAdjacentGroups` | convoys turn aside to attack and lose their loot | convoys keep to their route |
| `PrepareEnemyForSectorBattle` | inactive slots and earlier groups counted | count per group |
| `AddPossiblePendingEnemiesToBattle` | assert on a group without orders | skip it |
| `AddAdvancedStrategicEvent` | arrivals posted for the current minute rejected | accept them |
| Militia paths, `mapscreen.cpp` | replotting on the march keeps sectors already left | drop them |
| `GetHeadMinerIndexForMine` | -1 in an unsigned byte; the caller reads entry 255 | **open** |

## Rebel Command (`Rebel Command.cpp`)

| Fault | Fix |
|---|---|
| Generic agent's missions always fail and use profile 0's skills | he is no longer looked up |
| "Send Supplies" loyalty reaches no town | event carries the town |
| `GetASDIncomeModifier` ignores agents without a trait; `ApplySoldierBounty` ignores the payout bonus | both apply |
| Turncoat count has a wrong sign, list may be empty | corrected |
| Five loops stop before row P; reactivation shows half the cost | corrected |
| Old missions survive a new game; switching the feature on later leaves loyalty caps at 0 | set up in `Init` and `Load` |
| `ApplyEnemyPenalties` sets wisdom from strength and breath to 25; `SetupInfo` uses the Technician's value for Demolitions | **open** |

## Mini events and factories

| Where | Fault | Fix |
|---|---|---|
| `l_AddSkill` | trait given to the profile only; may write past the list | soldier too; bound |
| `l_AdjustVehicleFuel`, `l_AdjustVehicleHealth` | first vehicle changed, not the merc's | his own |
| `l_CheckForSkill` | profile in a signed byte; nobody above 127 is found | `ProfileID` |
| `MiniEvents.lua` | `Get2RandomMercs` and hidden event 3 fail with few mercs; no team is not handled; wrong arguments (event 10), wrong merc (9), known trait taught (hidden 10); `ASSIGNMENTS` 20 too low, so event 16 never comes | **open** in 1.13's script; fixed in V:R's |
| `strategicmap.lua` | T-shirt factory has 15 lines, the script nine numbers; upgrade is line 7, not 6 | **open** |

## Tactical

| Where | Fault | Fix |
|---|---|---|
| `TileIsClear` | endless recursion when two people block each other and one's goal is the other's tile | such a detour does not count; he waits |
| `GetGearAPBonus` | worn piece's action points shown, never applied; scaled twice when `AP_MAXIMUM` is not 100 | piece counted; scaled once |
| `CreatePrisonerOfWar` | no prisoner in cells of 2 x 2 tiles | any free tile of the room |
| `UIHandleEndTurn` | freeze with the squad list open and auto-collapse on | panel not set again |
| `AutoPlaceObject` | draws backpack buttons with pictures unloaded | parameter |
| `Faces.cpp` | closed eyes over face gear | drawn under it |
| `FindSpotMaxDistFromOpponents` | civilians flee into water | water excluded |
| `AdjustBreathPts`, `CalcChanceHTH` | bandaged count wraps below zero | limited |
| `InARoom`, `InAHiddenRoom` | null pointer without a map | checked |
| `AttachObjectNAS` | grenade packs drained by the gun's magazine size | launcher's share |
| `PrepareCreaturesForBattle` | creature music on blue-lit surface maps | underground only |
| `ManLooksForOtherTeams` | rival groups of one team skipped (**W**) | test by side |
| `SwapToProfile` | gains added twice (Larry) | **open** |
| `HandleUnhiredMercDeaths`, `MercDailyUpdate` | a merc killed elsewhere may take a new job the same night | dead mercs excluded |
| `ObjectData` from `ObjectData_PRE_ITS` | gun data shifted in maps older than 8.0 | guns, launchers, money, carrying gear kept as they are |
| `GetDiseaseContactProtection` | integer division: gear at 99% protects from nothing | **open** |
| `HandleDynamicOpinionsDailyRefresh` | one of five event groups never remembered alone | **open** |
| `SaveSectorFortificationPlan` | an emptied plan returns; plans shared by campaigns | **open** |
| `ForecastDayEvents` | snow chance rolled twice | **open** |
| `TellPlayerAboutNoise` | `FindHearingAid` tested as true or false, but it returns -1 for none, so every very loud noise shows the locator with or without a hearing aid | `!= NO_SLOT` **open** |
| `AddRottingCorpse` | `usFlags \|= ROTTING_CORPSE_USE_XY_PROVIDED` in the test sets the flag, so a corpse is always drawn at the given position, at the map's corner if none is given | `&` **open** |
| `x + 0.5` roundings in many formulas; diagonal steps in `PATHAI.cpp` | integer division before the 0.5, so nothing rounds; diagonal path costs cut off | divide as floats first; round diagonal costs (old V:R had it) **open** |
| Corpses, blood, locators; an unseen shooter | an unseen soldier is given away by his blood, his corpse or a locator, and by where the view goes when he fires | blood and corpse take his visibility, a hidden corpse shows once a merc or militia sees it, the view goes to the spot fired at (old V:R had it) **open** |

## Characters and scripts

| Where | Fault | Fix |
|---|---|---|
| `Converse` | assert when a character gives an item he lacks | item created |
| `CalcDesireToTalk` | result above 255 wraps | capped |
| `LoadMercProfiles` | profiles above 170 cannot have talk values | two XML tags |
| `HandleNPCBeingGivenMoneyByPlayer` | unsigned refund falls below zero | **open**; right in V:R's copy |
| `NPCConsiderReceivingItemFromMerc` | answer booked on record 0 | **open**; same |
| `Interface Dialogue.cpp`, Daryl's wedding | merc kept in a signed byte; above 127 there is no wedding | **open**; same |
| `ClosestPC`, `TileIsOutOfBounds` | return nothing, so the hitmen's rule and Mary's arrival in `Overhead.lua` fail | return values; 1.13's script must use them |
| 21 script functions such as `CheckSoldierNeutral`; `LuaAddPhotoData` | profile in one byte (**W**) | `ProfileID` |
| `CheckSoldierubProfile` (script function) | returns the profile through an `INT8`: wrong above 127 (**W**) | `ProfileID` |

## Laptop

| Where | Fault | Fix |
|---|---|---|
| `AddEmailWithSpecialData` | unsigned value compared with -1; emails without an XML number lost | cast |
| `PreProcessEmail` | an empty record disables the next-page arrow | flag not set |
| M.E.R.C. bills | locked entries billed after a hire in person | skipped |
| Bobby Ray's tooltip | attachment listed once per slot | listed once |
| `Intelmarket.cpp` | loops over three buttons, there are two | two |
| Quest debug screen, encyclopedia | read past 30 quest names | bounded |

## Tiles, pictures and map editor

| Where | Fault | Fix |
|---|---|---|
| `CheckForAndDeleteTileCacheStructInfo` | tile numbers from 36000 taken as cache slots (**W**) | start moved; better a flag check |
| `CreateAnimationTile` | tile index in `INT16` (**W**) | `UINT16` |
| `GenerateMapEdgepoints` | all sides spread from the first entry point | each from its own; maps need saving again |
| `CopyOverheadDBShadetablesFromTileset` | 3.7 MB lost per load | one table per picture, freed |
| `MapUtilScreenHandle` | small tiles never freed | `gfSmTileLoaded` set |
| Saved maps | contain uninitialised bytes and pointers | **open**, harmless |
| `vobject.cpp` | 32-bit pictures not clipped | clipped |
| `Loading Screen.cpp` | built-in screens only as .sti | by resolution and PNG |

## Sound and taunts

| Where | Fault | Fix |
|---|---|---|
| `XML_Taunts.cpp` | `<szCensoredText>` read, `<szTextCensored>` written | both read |
| same | militia and green flags put in `uiFlags` | `uiFlags2` |
| same | later files lose taunts after 1,024 | correct bound |
| `StartEnemyTaunt` | missing `break` after `BRAVEAID` | added |
| `PlayVoiceTaunt` | first extra recording never played, one asked for that is missing | index less one |
| `VoiceTauntFileName` | `TAUNT_MISS_BLADE` | `MISS_BLADE` |
| `numBattleSounds_Npc` | 8 sets, 12 in use | 256 |
| `HandleTalkingAutoFace` | pauses between parts of a snitch report | next part timed by length |
| `GetSnitchDialogue` | loads the first recording three times | **open**, harmless |

## Data and XML

| Where | Fault | Fix |
|---|---|---|
| `XML_CivGroupNames.cpp` | missing tags inherit the previous group's values | clean start; `CivGroupNames.xml` must then state `fCanBeCaptured` |
| `XML_Profiles.cpp`, `XML_Opinions.cpp`, `XML_RandomStats.cpp` | index not bounded by the profile limit | bounded |
| `MercProfiles.xml` | `<GrowthModifier...>` written, `<bGrowthModifier...>` read; none counts | **open** in 1.13's data |
| `XML_Items.cpp` | `cigarette` read, `Cigarette` written | both read |
| `Items.xml`, `Attachments.xml` | SPAS-15, XM177E1 and Mauser M-03 list default parts no row allows; three AR57s count their stock twice | **open** in 1.13's data |
