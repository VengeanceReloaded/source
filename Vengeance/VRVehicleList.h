#ifndef VR_VEHICLE_LIST_H
#define VR_VEHICLE_LIST_H

// More vehicles than 1.13 allows. Slot N of pVehicleList uses travel group N of gubVehicleMovementGroups;
// 1.13 makes only ten, so the eleventh vehicle read past the end. Here the table grows with the list.
// Also limited by travel group numbers (255, shared with squads, enemies and militia) and the 40 squads.
// A vehicle past a limit is refused with a message; Auto Resolve.cpp does not check for that.

#include "types.h"
#include "FileMan.h"

class SOLDIERTYPE;

// all sides; bVehicleID and bVehicleUnderRepairID are signed bytes
#define VR_MAX_VEHICLES_AT_ONCE		100

BOOLEAN VRRoomForVehicle( void );

// Hook of TacticalCreateSoldier, before it takes a slot: FALSE, with a message, when the list has no room.
BOOLEAN VRVehicleSoldierMayBeCreated( UINT8 ubBodyType, BOOLEAN fUseGivenVehicle );

// Hook of AddVehicleToList, before it changes anything: FALSE, with a message, when full.
BOOLEAN VRVehicleListTakesAnother( void );

// Hook of AddVehicleToList: the slot's travel group, made if missing; 0 in the map editor.
UINT8 VRVehicleGroupForSlot( INT32 iSlot );

// Hook of InitAllVehicles: back to 1.13's ten entries.
void VRResetVehicleGroups( void );

// Hook of AddEnemiesToBattle: TRUE when only vehicles without room are left; 1.13 looped for ever there.
BOOLEAN VRArrivingVehiclesHaveNoRoom( UINT16 usTanks, UINT16 usJeeps, UINT16 usLeft );

// Hook of AddSoldierToVehicle: TRUE, with a message, when an empty vehicle finds no free squad. 1.13 then used
// its assignment as a squad number.
BOOLEAN VRVehicleGetsNoSquad( INT32 iVehicleId, SOLDIERTYPE* pSoldier, SOLDIERTYPE* pVehicleSoldier );

// The saved table: length in one byte, then 1.13's one byte per entry.
BOOLEAN VRSaveVehicleGroupCount( HWFILE hFile );
BOOLEAN VRLoadVehicleGroupCount( CHAR8** ppBuffer );

// Group members in a save. 1.13 stores only the profile, which mixes up two vehicles of one profile. V:R puts
// the soldier's number plus one in the upper two bytes; zero there means search by profile.
UINT32 VRGroupMemberForSave( UINT32 uiProfile, SOLDIERTYPE* pSoldier );
UINT16 VRGroupMemberFromSave( UINT32 uiSaved );

// Test step "vehiclelist":
// state <label>          limits, vehicles, and whether list and table agree
// spawn <profile> ...    puts vehicles near the first merc
// take <merc profile>    the merc gets into and out of every vehicle not the player's
// fill                   adds vehicles without soldiers until refused, then removes them
typedef void ( *VRVehicleListLog )( const char* format, ... );
void VRVehicleListTest( const char* szLine, VRVehicleListLog Log );

#endif
