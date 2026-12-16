#ifndef VR_VEHICLE_LIST_H
#define VR_VEHICLE_LIST_H

// More vehicles than 1.13 allows (Andrzej, 15 December 2026: "Personally I see no point in hard caps
// for mercs and vehicles - they're soft capped by wages and maintenance."; to lifting both limits
// below, the same day: "Yes, and yes."; to how many the player may own, 20, 32 or 50, on
// 16 December 2026: "I like round numbers. Let's do 32.").
//
// 1.13 has two limits on vehicles:
//
//   1. How many the player may own: CODE_MAXIMUM_NUMBER_OF_PLAYER_VEHICLES (Tactical/Overhead Types.h),
//      6 in 1.13, 32 in V:R. Each one is a soldier slot at the end of the player's team, kept whether used or
//      not, so the number stays a number; V:R raises it there. What a game uses is the setting
//      MAX_NUMBER_PLAYER_VEHICLES of Ja2_Options.INI, up to that number.
//
//   2. How many vehicles can exist at once, of all sides. Every vehicle that exists has a slot in
//      the game's vehicle list (pVehicleList, Tactical/Vehicles.cpp): the player's, the helicopter,
//      and every soldier with a vehicle's body on the loaded map, enemy tanks and jeeps included.
//      Slot N travels the map as travel group N of a table (gubVehicleMovementGroups). 1.13 makes
//      ten groups when a game starts and never more, but lets the list grow without end, so the
//      eleventh vehicle read past the end of the table. V:R lets the table grow with the list: the
//      group of a slot that has none yet is made when the slot is first used, and kept (slots and
//      their groups are used again when a vehicle is gone). A game that never has more than ten
//      vehicles at once is as it was.
//
// What still limits the list:
//   - VR_MAX_VEHICLES_AT_ONCE slots, because a soldier's record holds its vehicle's number in one
//     signed byte (SOLDIERTYPE::bVehicleID, bVehicleUnderRepairID);
//   - travel group numbers, one byte (1 to 255) shared with the squads, the enemy's and the
//     militia's groups: a new slot needs a free one.
// A vehicle past either is refused: it is not created, a red line in the message log says so, and
// nothing is read or written out of bounds. Auto-resolve is the one place that does not expect the
// refusal (Strategic/Auto Resolve.cpp takes the tank or jeep it asked for without looking); the
// ceiling is far above what a battle can hold, so it has no guard of its own.
//
// Not a limit of this file, but shared with it: a vehicle with somebody in it takes one of the 40
// squads for itself (AddCharacterToUniqueSquad), so squads on foot and occupied vehicles together
// are at most 40, as in 1.13. A merc who would need the 41st does not get in (VRVehicleGetsNoSquad).
//
// Faults of 1.13's that more vehicles reach, fixed where they are (each marked // VR:): a free place 0
// of the list made AddVehicleToList throw the whole list away; Tactical/Squads.cpp found a vehicle's
// travel group by its profile, so the first vehicle of a profile answered for all of them; the map
// screen's repair, enter-vehicle and facility menus (Strategic/Assignments.cpp) mixed up vehicle
// numbers, menu lines and their markers.
//
// Saved games: the table is saved with its length (V:R save version VR_SAVE_VEHICLE_GROUPS); the
// higher number of player vehicles moves every soldier slot behind the player's team, so saves
// from before it are refused (VR_SAVE_OLDEST_LOADABLE). The same again when the number went from a
// provisional 20 to 32 (VR_SAVE_PLAYER_VEHICLES_32).

#include "types.h"
#include "FileMan.h"

class SOLDIERTYPE;

// The most vehicles of all sides that can exist at once.
#define VR_MAX_VEHICLES_AT_ONCE		100

// Is there a place in the vehicle list for one more vehicle? Does not say why not.
BOOLEAN VRRoomForVehicle( void );

// Hook of TacticalCreateSoldier, before the soldier gets a slot: a soldier with a vehicle's body
// that needs a place in the vehicle list (it brings none along, as a vehicle changing teams does)
// is not created when there is no place. Says so in the message log.
BOOLEAN VRVehicleSoldierMayBeCreated( UINT8 ubBodyType, BOOLEAN fUseGivenVehicle );

// Hook of AddVehicleToList, before anything is changed: FALSE, with a line in the message log,
// when the list cannot take another vehicle.
BOOLEAN VRVehicleListTakesAnother( void );

// Hook of AddVehicleToList: the travel group of a slot of the vehicle list. The table is made
// longer when the slot has no entry yet. 0 where the game has no travel groups at all (the map
// editor), as in 1.13.
UINT8 VRVehicleGroupForSlot( INT32 iSlot );

// Hook of InitAllVehicles: a new game starts with 1.13's ten entries again.
void VRResetVehicleGroups( void );

// Hook of AddEnemiesToBattle's loop (Strategic/Queen Command.cpp): TRUE when only tanks and jeeps
// are left to bring in and the vehicle list has no place for them. 1.13 looped for ever there
// (its own test was "fewer than 9 list slots", with nothing done about the vehicles left over).
BOOLEAN VRArrivingVehiclesHaveNoRoom( UINT16 usTanks, UINT16 usJeeps, UINT16 usLeft );

// Hook of AddSoldierToVehicle: an empty vehicle that one of the player's mercs gets into takes a squad
// of its own (one of the 40). TRUE, with a line in the message log, when no squad is free: the merc
// does not get in. 1.13 went on with the vehicle on no squad and used its assignment as a squad's
// number; 6 vehicles and 34 squads on foot were needed for that, 32 vehicles and 8 squads are
// enough now.
BOOLEAN VRVehicleGetsNoSquad( INT32 iVehicleId, SOLDIERTYPE* pSoldier, SOLDIERTYPE* pVehicleSoldier );

// The table in a saved game: its length in one byte, then 1.13's one byte per entry (hooks of
// NewSaveVehicleMovementInfoToSavedGameFile and NewLoadVehicleMovementInfoFromSavedGame, whose loops
// run over the table's length instead of ten). Loading makes the table as long as the save says.
BOOLEAN VRSaveVehicleGroupCount( HWFILE hFile );
BOOLEAN VRLoadVehicleGroupCount( CHAR8** ppBuffer );

// The members of a travel group in a saved game. 1.13 writes each member as its profile number in
// four bytes and, on loading, takes the first soldier of the player's team with that profile. With
// two of the player's vehicles of one profile, both vehicles' groups then held the first vehicle's
// soldier: the second vehicle's group would move the first vehicle, and getting into the second put
// its soldier into its own group once more (seen in the test of 16 December 2026, which owns three
// vehicles of one profile). V:R writes the soldier's number plus one into the upper two bytes, which
// 1.13 leaves at zero, and on loading takes that soldier if it is one of the player's and has the
// profile; otherwise, and for a save that has zero there, 1.13's search by profile. Hooks of
// SavePlayerGroupList, LoadPlayerGroupList and LoadPlayerGroupListBuffer (Strategic Movement.cpp).
UINT32 VRGroupMemberForSave( UINT32 uiProfile, SOLDIERTYPE* pSoldier );
UINT16 VRGroupMemberFromSave( UINT32 uiSaved );

// The test step "vehiclelist" (VRTest.h):
//   vehiclelist state <label>            the limits, every vehicle with its soldier and travel group, and whether
//                                        list and table agree ("ok" or "FAULT")
//   vehiclelist spawn <profile> ...      each vehicle profile is put on the loaded map near the first merc, as a
//                                        map placement of that profile would be (a civilian's until a merc gets in)
//   vehiclelist take <merc profile>      the merc gets into every vehicle on the map that is not the player's and
//                                        out again, as on the map screen: each becomes the player's, until the
//                                        setting MAX_NUMBER_PLAYER_VEHICLES refuses the next one
//   vehiclelist fill                     vehicles without soldiers are added to the list until it refuses one,
//                                        then taken out again: how many fitted and why the next one did not
typedef void ( *VRVehicleListLog )( const char* format, ... );
void VRVehicleListTest( const char* szLine, VRVehicleListLog Log );

#endif
