#include "VRVehicleList.h"
#include "VROldSave.h"	// VR: campaigns saved in old V:R
#include "VRSaveGame.h"
#include "VRText.h"
#include "Vehicles.h"
#include "Soldier Control.h"
#include "Soldier Create.h"
#include "Soldier Add.h"
#include "Soldier Profile.h"
#include "Soldier macros.h"
#include "Overhead.h"
#include "Overhead Types.h"
#include "Animation Data.h"
#include "Strategic Movement.h"
#include "strategicmap.h"
#include "strategic.h"
#include "Squads.h"
#include "Assignments.h"
#include "Map Screen Helicopter.h"
#include "GameSettings.h"
#include "Isometric Utils.h"
#include "worlddef.h"
#include "message.h"
#include "Font Control.h"
#include "BufferMan.h"
#include "FileMan.h"
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// a soldier's record holds its vehicle's number in one signed byte, -1 meaning none
static_assert( VR_MAX_VEHICLES_AT_ONCE <= 127, "a vehicle's number must fit SOLDIERTYPE::bVehicleID" );
// the list's length and the table's length are saved in one byte each
static_assert( VR_MAX_VEHICLES_AT_ONCE <= 255, "the number of vehicles is saved in one byte" );
static_assert( MAX_VEHICLES <= VR_MAX_VEHICLES_AT_ONCE, "1.13's ten travel groups must fit under the ceiling" );
static_assert( CODE_MAXIMUM_NUMBER_OF_PLAYER_VEHICLES < VR_MAX_VEHICLES_AT_ONCE, "the player's vehicles and the helicopter must fit under the ceiling" );

// travel groups are numbered 1 to 255 (AddGroupToList, Strategic/Strategic Movement.cpp)
#define TRAVEL_GROUP_NUMBERS	255

enum { ROOM_YES, ROOM_NO_SLOT, ROOM_NO_GROUP_NUMBER };

// how often a vehicle was refused in this run of the game, and why the last time (for the test step)
static INT32 giRefusals = 0;
static INT32 giLastRefusal = ROOM_YES;

static BOOLEAN TravelGroupNumberFree( void )
{
	INT32 iGroups = 0;
	for ( GROUP* pGroup = gpGroupList; pGroup; pGroup = pGroup->next )
		++iGroups;
	return( iGroups < TRAVEL_GROUP_NUMBERS );
}

static INT32 Room( void )
{
	// the slot of a vehicle that is gone is used again, and its travel group with it
	for ( INT32 iSlot = 0; iSlot < ubNumberOfVehicles; ++iSlot )
	{
		if ( !pVehicleList[ iSlot ].fValid )
			return( ROOM_YES );
	}

	// the list has to grow
	if ( ubNumberOfVehicles >= VR_MAX_VEHICLES_AT_ONCE )
		return( ROOM_NO_SLOT );

	// the new slot's travel group exists already, or the game has no travel groups at all (the map editor)
	if ( (size_t)ubNumberOfVehicles < gubVehicleMovementGroups.size() || !gpGroupList )
		return( ROOM_YES );

	return( TravelGroupNumberFree() ? ROOM_YES : ROOM_NO_GROUP_NUMBER );
}

static void Refuse( INT32 iWhy )
{
	++giRefusals;
	giLastRefusal = iWhy;

	if ( iWhy == ROOM_NO_SLOT )
		ScreenMsg( FONT_MCOLOR_RED, MSG_INTERFACE, VRText( VR_TEXT_VEHICLE_LIST_FULL ), (INT32)VR_MAX_VEHICLES_AT_ONCE );
	else
		ScreenMsg( FONT_MCOLOR_RED, MSG_INTERFACE, VRText( VR_TEXT_VEHICLE_NO_TRAVEL_GROUP ), (INT32)TRAVEL_GROUP_NUMBERS );
}

BOOLEAN VRRoomForVehicle( void )
{
	return( Room() == ROOM_YES );
}

BOOLEAN VRVehicleListTakesAnother( void )
{
	const INT32 iRoom = Room();
	if ( iRoom == ROOM_YES )
		return( TRUE );

	Refuse( iRoom );
	return( FALSE );
}

BOOLEAN VRVehicleSoldierMayBeCreated( UINT8 ubBodyType, BOOLEAN fUseGivenVehicle )
{
	// a vehicle that changes teams keeps its place in the list
	if ( fUseGivenVehicle )
		return( TRUE );

	// the bodies TacticalCreateSoldier adds to the vehicle list
	switch ( ubBodyType )
	{
		case HUMVEE:
		case ELDORADO:
		case ICECREAMTRUCK:
		case JEEP:
		case TANK_NW:
		case TANK_NE:
		case COMBAT_JEEP:
			return( VRVehicleListTakesAnother() );
	}

	return( TRUE );
}

UINT8 VRVehicleGroupForSlot( INT32 iSlot )
{
	if ( iSlot < 0 || iSlot >= VR_MAX_VEHICLES_AT_ONCE )
		return( 0 );

	while ( (size_t)iSlot >= gubVehicleMovementGroups.size() )
	{
		// no travel groups at all: the map editor, where a vehicle has none in 1.13 either. (No free number: the
		// vehicle was refused before it got here, see VRVehicleListTakesAnother.)
		if ( !gpGroupList || !TravelGroupNumberFree() )
			return( 0 );

		// as InitAVehicle makes 1.13's ten; AddVehicleToList then moves the group to the vehicle's sector
		const UINT8 ubGroup = CreateNewVehicleGroupDepartingFromSector( 1, 1, (UINT32)gubVehicleMovementGroups.size() );
		GROUP* pGroup = GetGroup( ubGroup );
		if ( !pGroup )
			return( 0 );
		pGroup->fPersistant = TRUE;

		gubVehicleMovementGroups.push_back( (INT8)ubGroup );
	}

	return( (UINT8)gubVehicleMovementGroups[ iSlot ] );
}

void VRResetVehicleGroups( void )
{
	gubVehicleMovementGroups.assign( MAX_VEHICLES, 0 );
}

BOOLEAN VRArrivingVehiclesHaveNoRoom( UINT16 usTanks, UINT16 usJeeps, UINT16 usLeft )
{
	if ( !usLeft || usLeft != usTanks + usJeeps )
		return( FALSE );

	const INT32 iRoom = Room();
	if ( iRoom == ROOM_YES )
		return( FALSE );

	Refuse( iRoom );
	return( TRUE );
}

BOOLEAN VRVehicleGetsNoSquad( INT32 iVehicleId, SOLDIERTYPE* pSoldier, SOLDIERTYPE* pVehicleSoldier )
{
	// as AddSoldierToVehicle decides that the vehicle needs a squad
	if ( !pSoldier || !pVehicleSoldier || pSoldier->bTeam != gbPlayerNum || GetNumberInVehicle( iVehicleId ) != 0 )
		return( FALSE );

	// a squad the vehicle is on already is given up before the new one is looked for
	if ( pVehicleSoldier->bTeam == gbPlayerNum && pVehicleSoldier->bAssignment >= 0 && pVehicleSoldier->bAssignment < NUMBER_OF_SQUADS )
		return( FALSE );

	for ( INT8 bSquad = 0; bSquad < NUMBER_OF_SQUADS; ++bSquad )
	{
		if ( SquadIsEmpty( bSquad ) )
			return( FALSE );
	}

	ScreenMsg( FONT_MCOLOR_RED, MSG_INTERFACE, VRText( VR_TEXT_VEHICLE_NO_SQUAD ), (INT32)NUMBER_OF_SQUADS );
	return( TRUE );
}

BOOLEAN VRSaveVehicleGroupCount( HWFILE hFile )
{
	UINT32 uiWritten = 0;
	const UINT8 ubCount = (UINT8)gubVehicleMovementGroups.size();

	FileWrite( hFile, &ubCount, sizeof( ubCount ), &uiWritten );
	return( uiWritten == sizeof( ubCount ) );
}

BOOLEAN VRLoadVehicleGroupCount( CHAR8** ppBuffer )
{
	// saves from before VR_SAVE_VEHICLE_GROUPS, which held ten entries without a length, are not loaded at all
	// (VR_SAVE_OLDEST_LOADABLE), except old V:R's, which held the ten of 1.13 (VROldSave.h)
	if ( VRLoadingOldSave() )
	{
		gubVehicleMovementGroups.assign( MAX_VEHICLES, 0 );
		return( TRUE );
	}

	UINT8 ubCount = 0;
	if ( !LoadDataFromBuffer( &ubCount, *ppBuffer, sizeof( ubCount ), "V:R vehicle travel group count" ) )
		return( FALSE );

	if ( ubCount < MAX_VEHICLES || ubCount > VR_MAX_VEHICLES_AT_ONCE )
	{
		gfBufferLoadFailed = TRUE;
		return( FALSE );
	}

	gubVehicleMovementGroups.assign( ubCount, 0 );
	return( TRUE );
}

UINT32 VRGroupMemberForSave( UINT32 uiProfile, SOLDIERTYPE* pSoldier )
{
	uiProfile &= 0xFFFF;
	if ( !pSoldier || pSoldier->ubProfile != uiProfile )
		return( uiProfile );

	const UINT32 uiSoldier = (UINT16)pSoldier->ubID;
	if ( uiSoldier >= TOTAL_SOLDIERS )
		return( uiProfile );

	return( uiProfile | ( ( uiSoldier + 1 ) << 16 ) );
}

UINT16 VRGroupMemberFromSave( UINT32 uiSaved )
{
	const ProfileID usProfile = (ProfileID)( uiSaved & 0xFFFF );
	const UINT32 uiSoldierPlusOne = uiSaved >> 16;

	if ( uiSoldierPlusOne != 0 )
	{
		const UINT32 uiSoldier = uiSoldierPlusOne - 1;
		if ( uiSoldier >= (UINT32)(UINT16)gTacticalStatus.Team[ OUR_TEAM ].bFirstID && uiSoldier <= (UINT32)(UINT16)gTacticalStatus.Team[ OUR_TEAM ].bLastID )
		{
			SOLDIERTYPE* pSoldier = MercPtrs[ uiSoldier ];
			if ( pSoldier && pSoldier->bActive && pSoldier->ubProfile == usProfile )
				return( (UINT16)uiSoldier );
		}
	}

	// 1.13's way: the first of the player's soldiers with that profile
	return( (UINT16)GetSoldierIDFromMercID( usProfile ) );
}

// ---------------------------------------------------------------------------------------------------------------------
// the test step

static const char* RoomText( INT32 iRoom )
{
	switch ( iRoom )
	{
		case ROOM_YES:				return( "none" );
		case ROOM_NO_SLOT:			return( "the list is full" );
		case ROOM_NO_GROUP_NUMBER:	return( "no travel group number is free" );
	}
	return( "?" );
}

static INT32 CountTravelGroups( void )
{
	INT32 iGroups = 0;
	for ( GROUP* pGroup = gpGroupList; pGroup; pGroup = pGroup->next )
		++iGroups;
	return( iGroups );
}

static SOLDIERTYPE* FirstMercInSector( void )
{
	for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife >= OKLIFE && !( pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) &&
			!TileIsOutOfBounds( pSoldier->sGridNo ) )
			return( pSoldier );
	}
	return( NULL );
}

static void WriteState( const char* szLabel, VRVehicleListLog Log )
{
	INT32 iUsed = 0;
	for ( INT32 iSlot = 0; iSlot < ubNumberOfVehicles; ++iSlot )
	{
		if ( pVehicleList[ iSlot ].fValid )
			++iUsed;
	}

	const INT32 iFirst = (INT32)gTacticalStatus.Team[ OUR_TEAM ].bFirstID;
	const INT32 iLast = (INT32)gTacticalStatus.Team[ OUR_TEAM ].bLastID;
	Log( "VEHICLELIST %s: the code allows the player %d vehicles, the setting %d; the player's team is soldier slots %d to %d, its vehicles from slot %d; "
		 "%d slots in the vehicle list, %d in use, at most %d; %d travel groups in the table; %d travel groups of all kinds exist, of %d; "
		 "the helicopter is vehicle %d; vehicles refused in this run: %d (last reason: %s); room for one more: %d",
		szLabel, (INT32)CODE_MAXIMUM_NUMBER_OF_PLAYER_VEHICLES, (INT32)gGameExternalOptions.ubGameMaximumNumberOfPlayerVehicles, iFirst, iLast,
		iLast - (INT32)gGameExternalOptions.ubGameMaximumNumberOfPlayerVehicles + 1,
		(INT32)ubNumberOfVehicles, iUsed, (INT32)VR_MAX_VEHICLES_AT_ONCE, (INT32)gubVehicleMovementGroups.size(), CountTravelGroups(), (INT32)TRAVEL_GROUP_NUMBERS,
		iHelicopterVehicleId, giRefusals, RoomText( giLastRefusal ), (INT32)VRRoomForVehicle() );

	INT32 iFaults = 0;
	INT32 iPlayers = 0;
	INT32 iOnMap = 0;
	std::string faults;
	char part[ 200 ];

	if ( gubVehicleMovementGroups.size() < (size_t)ubNumberOfVehicles && gpGroupList )
	{
		++iFaults;
		sprintf( part, " the table (%d) is shorter than the list (%d);", (INT32)gubVehicleMovementGroups.size(), (INT32)ubNumberOfVehicles );
		faults += part;
	}

	for ( INT32 iSlot = 0; iSlot < ubNumberOfVehicles; ++iSlot )
	{
		const VEHICLETYPE& vehicle = pVehicleList[ iSlot ];
		if ( !vehicle.fValid )
			continue;

		SOLDIERTYPE* pSoldier = GetSoldierStructureForVehicle( iSlot );
		GROUP* pGroup = GetGroup( vehicle.ubMovementGroup );
		const INT32 iTable = ( (size_t)iSlot < gubVehicleMovementGroups.size() ) ? (INT32)(UINT8)gubVehicleMovementGroups[ iSlot ] : -1;

		// a vehicle's travel group holds the people in it and, while somebody is in it, the vehicle's own soldier
		// once; another vehicle's soldier in it is what loading by profile alone did (VRGroupMemberFromSave)
		INT32 iMembers = 0;
		INT32 iOwn = 0;
		INT32 iForeign = -1;
		if ( pGroup && pGroup->usGroupTeam == OUR_TEAM )
		{
			for ( PLAYERGROUP* pPlayer = pGroup->pPlayerList; pPlayer; pPlayer = pPlayer->next )
			{
				++iMembers;
				if ( pPlayer->pSoldier && pPlayer->pSoldier == pSoldier )
					++iOwn;
				else if ( pPlayer->pSoldier && ( pPlayer->pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
					iForeign = (INT32)pPlayer->pSoldier->ubID;
			}
		}

		if ( pSoldier && pSoldier->bTeam == OUR_TEAM )
			++iPlayers;
		if ( pSoldier && pSoldier->bInSector )
			++iOnMap;

		Log( "  vehicle %d: profile %d, soldier %d on team %d facing %d (in the loaded sector %d), sector %c%d, travel group %d (the table's entry: %d; exists %d, a vehicle's %d, kept when empty %d, members %d)",
			iSlot, (INT32)vehicle.ubProfileID, pSoldier ? (INT32)pSoldier->ubID : -1, pSoldier ? (INT32)pSoldier->bTeam : -1, pSoldier ? (INT32)pSoldier->ubDirection : -1, pSoldier ? (INT32)pSoldier->bInSector : 0,
			(char)( 'A' + vehicle.sSectorY - 1 ), (INT32)vehicle.sSectorX, (INT32)vehicle.ubMovementGroup, iTable,
			(INT32)( pGroup != NULL ), pGroup ? (INT32)pGroup->fVehicle : 0, pGroup ? (INT32)pGroup->fPersistant : 0, iMembers );

		// the faults 1.13's ten-entry table led to: a vehicle without a travel group of its own
		if ( gpGroupList && ( vehicle.ubMovementGroup == 0 || !pGroup ) )
		{
			++iFaults;
			sprintf( part, " vehicle %d has no travel group;", iSlot );
			faults += part;
		}
		else if ( pGroup && !pGroup->fVehicle )
		{
			++iFaults;
			sprintf( part, " vehicle %d's travel group %d is not a vehicle's;", iSlot, (INT32)vehicle.ubMovementGroup );
			faults += part;
		}
		if ( iOwn > 1 )
		{
			++iFaults;
			sprintf( part, " vehicle %d's soldier is in its travel group %d times;", iSlot, iOwn );
			faults += part;
		}
		if ( iForeign >= 0 )
		{
			++iFaults;
			sprintf( part, " vehicle %d's travel group holds another vehicle's soldier %d;", iSlot, iForeign );
			faults += part;
		}
		for ( INT32 iOther = 0; iOther < iSlot; ++iOther )
		{
			if ( pVehicleList[ iOther ].fValid && vehicle.ubMovementGroup != 0 && pVehicleList[ iOther ].ubMovementGroup == vehicle.ubMovementGroup )
			{
				++iFaults;
				sprintf( part, " vehicles %d and %d share travel group %d;", iOther, iSlot, (INT32)vehicle.ubMovementGroup );
				faults += part;
			}
		}
	}

	Log( "VEHICLELIST %s check: %d vehicles exist, %d of them the player's, %d in the loaded sector: %s%s",
		szLabel, iUsed, iPlayers, iOnMap, iFaults ? "FAULT:" : "ok", faults.c_str() );
}

// Tiles around the first merc, eight apart, where the vehicles are asked to stand; the game moves each to
// the nearest tile where its shape fits.
static INT32 SpawnTile( SOLDIERTYPE* pMerc, INT32 iNumber )
{
	static const INT32 offsets[][ 2 ] = { { 8, 0 }, { -8, 0 }, { 0, 8 }, { 0, -8 }, { 8, 8 }, { -8, 8 }, { 8, -8 }, { -8, -8 },
		{ 16, 0 }, { -16, 0 }, { 0, 16 }, { 0, -16 }, { 16, 8 }, { -16, 8 }, { 16, -8 }, { -16, -8 } };
	const INT32 iCount = (INT32)( sizeof( offsets ) / sizeof( offsets[ 0 ] ) );

	for ( INT32 iTry = 0; iTry < iCount; ++iTry )
	{
		const INT32* offset = offsets[ ( iNumber + iTry ) % iCount ];
		const INT32 iX = (INT32)( pMerc->sGridNo % WORLD_COLS ) + offset[ 0 ];
		const INT32 iY = (INT32)( pMerc->sGridNo / WORLD_COLS ) + offset[ 1 ];
		if ( iX < 1 || iY < 1 || iX >= WORLD_COLS - 1 || iY >= WORLD_ROWS - 1 )
			continue;

		const INT32 sGridNo = iX + iY * WORLD_COLS;
		if ( GridNoOnVisibleWorldTile( sGridNo ) )
			return( sGridNo );
	}

	return( pMerc->sGridNo );
}

static void Spawn( const std::vector<INT32>& profiles, VRVehicleListLog Log )
{
	SOLDIERTYPE* pMerc = FirstMercInSector();
	if ( !pMerc )
	{
		Log( "VEHICLELIST spawn: no merc stands in the loaded sector" );
		return;
	}

	static INT32 iSpawned = 0;	// so that a second "spawn" does not ask for the first one's tiles

	for ( size_t uiProfile = 0; uiProfile < profiles.size(); ++uiProfile )
	{
		const INT32 iProfile = profiles[ uiProfile ];
		if ( iProfile < 0 || iProfile >= NUM_PROFILES || !gNewVehicle[ iProfile ].bNewVehicle )
		{
			Log( "VEHICLELIST spawn profile %d: not a vehicle of Vehicles.xml", iProfile );
			continue;
		}

		const INT32 sGridNo = SpawnTile( pMerc, iSpawned++ );

		// as a map placement of the profile is created (AddPlacementToWorld): the body comes from the profile,
		// the vehicle is a civilian's until a merc gets in
		SOLDIERCREATE_STRUCT create;
		create.initialize();
		create.bTeam = CIV_TEAM;
		create.ubProfile = (ProfileID)iProfile;
		create.sSectorX = gWorldSectorX;
		create.sSectorY = gWorldSectorY;
		create.bSectorZ = gbWorldSectorZ;
		create.sInsertionGridNo = sGridNo;

		SoldierID id = NOBODY;
		SOLDIERTYPE* pVehicle = TacticalCreateSoldier( &create, &id );
		if ( !pVehicle )
		{
			Log( "VEHICLELIST spawn profile %d: NOT CREATED (vehicles refused in this run: %d, last reason: %s)", iProfile, giRefusals, RoomText( giLastRefusal ) );
			continue;
		}

		pVehicle->ubStrategicInsertionCode = INSERTION_CODE_GRIDNO;
		pVehicle->usStrategicInsertionData = sGridNo;
		pVehicle->sInsertionGridNo = sGridNo;
		AddSoldierToSector( id );

		Log( "VEHICLELIST spawn profile %d: soldier %d on team %d, body %d, a vehicle %d, vehicle number %d, asked for tile %d, stands on %d",
			iProfile, (INT32)pVehicle->ubID, (INT32)pVehicle->bTeam, (INT32)pVehicle->ubBodyType, (INT32)( ( pVehicle->flags.uiStatusFlags & SOLDIER_VEHICLE ) != 0 ),
			(INT32)pVehicle->bVehicleID, sGridNo, (INT32)pVehicle->sGridNo );
	}
}

static INT32 CountPlayersVehicles( void )
{
	INT32 iCount = 0;
	for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( pSoldier->bActive && ( pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
			++iCount;
	}
	return( iCount );
}

static void Take( INT32 iMercProfile, VRVehicleListLog Log )
{
	SOLDIERTYPE* pMerc = ( iMercProfile >= 0 && iMercProfile < NUM_PROFILES ) ? FindSoldierByProfileID( (ProfileID)iMercProfile, TRUE ) : NULL;
	if ( !pMerc )
	{
		Log( "VEHICLELIST take: profile %d is not on the team", iMercProfile );
		return;
	}

	INT32 iTaken = 0;
	INT32 iRefused = 0;
	for ( INT32 iSlot = 0; iSlot < ubNumberOfVehicles; ++iSlot )
	{
		if ( !pVehicleList[ iSlot ].fValid || iSlot == iHelicopterVehicleId )
			continue;

		SOLDIERTYPE* pVehicle = GetSoldierStructureForVehicle( iSlot );
		if ( !pVehicle || !pVehicle->bInSector || pVehicle->bTeam == OUR_TEAM || pVehicle->bTeam == ENEMY_TEAM )
			continue;

		// as assigning him to the vehicle on the map screen does (the test step "board"), and out again the way
		// the map screen takes him out (the test step "unboard")
		const INT32 iBefore = CountPlayersVehicles();
		const BOOLEAN fIn = AddSoldierToVehicle( pMerc, iSlot );
		const BOOLEAN fOut = ( fIn && pMerc->bAssignment == VEHICLE ) ? ( AddCharacterToAnySquad( pMerc ) != FALSE ) : FALSE;

		// the vehicle changing teams gives it another soldier slot
		pVehicle = GetSoldierStructureForVehicle( iSlot );
		const BOOLEAN fOurs = ( pVehicle && pVehicle->bTeam == OUR_TEAM );
		if ( fOurs )
			++iTaken;
		else
			++iRefused;

		Log( "VEHICLELIST take vehicle %d (profile %d): %s; the player had %d vehicles, has %d; the vehicle's soldier is now %d on team %d; the merc got out again %d",
			iSlot, (INT32)pVehicleList[ iSlot ].ubProfileID, fIn ? "in" : "REFUSED", iBefore, CountPlayersVehicles(),
			pVehicle ? (INT32)pVehicle->ubID : -1, pVehicle ? (INT32)pVehicle->bTeam : -1, (INT32)fOut );
	}

	Log( "VEHICLELIST take: %d vehicles became the player's, %d did not; the player has %d, the setting allows %d",
		iTaken, iRefused, CountPlayersVehicles(), (INT32)gGameExternalOptions.ubGameMaximumNumberOfPlayerVehicles );
}

static void Fill( VRVehicleListLog Log )
{
	// vehicles without soldiers, of the first kind Vehicles.xml has; each is taken out again
	INT32 iKind = -1;
	for ( INT32 iProfile = 0; iProfile < NUM_PROFILES && iKind < 0; ++iProfile )
	{
		if ( gNewVehicle[ iProfile ].bNewVehicle && iProfile != HELICOPTER )
			iKind = iProfile;
	}
	if ( iKind < 0 )
	{
		Log( "VEHICLELIST fill: Vehicles.xml has no vehicle" );
		return;
	}

	const INT32 iSlotsBefore = (INT32)ubNumberOfVehicles;
	const INT32 iTableBefore = (INT32)gubVehicleMovementGroups.size();
	const INT32 iGroupsBefore = CountTravelGroups();
	const INT32 iRefusalsBefore = giRefusals;

	std::vector<INT32> added;
	INT32 iWithoutGroup = 0;
	for ( INT32 iTry = 0; iTry < VR_MAX_VEHICLES_AT_ONCE + 10; ++iTry )
	{
		const INT32 iVehicle = AddVehicleToList( gWorldSectorX, gWorldSectorY, 0, (ProfileID)iKind );
		if ( iVehicle < 0 )
			break;
		added.push_back( iVehicle );
		if ( gpGroupList && !GetGroup( pVehicleList[ iVehicle ].ubMovementGroup ) )
			++iWithoutGroup;
	}

	Log( "VEHICLELIST fill: %d vehicles of profile %d added before one was refused (refusals %d, reason: %s); the list went from %d slots to %d, "
		 "the table from %d travel groups to %d, the travel groups of all kinds from %d to %d; added vehicles without a travel group: %d (%s)",
		(INT32)added.size(), iKind, giRefusals - iRefusalsBefore, RoomText( giRefusals > iRefusalsBefore ? giLastRefusal : ROOM_YES ),
		iSlotsBefore, (INT32)ubNumberOfVehicles, iTableBefore, (INT32)gubVehicleMovementGroups.size(), iGroupsBefore, CountTravelGroups(),
		iWithoutGroup, ( iWithoutGroup == 0 && giRefusals > iRefusalsBefore && ubNumberOfVehicles <= VR_MAX_VEHICLES_AT_ONCE ) ? "ok" : "FAULT" );

	for ( size_t uiAdded = 0; uiAdded < added.size(); ++uiAdded )
		RemoveVehicleFromList( added[ uiAdded ] );
}

void VRVehicleListTest( const char* szLine, VRVehicleListLog Log )
{
	std::vector<std::string> words;
	std::string word;
	for ( const char* p = szLine ? szLine : ""; ; ++p )
	{
		if ( *p == ' ' || *p == '\t' || *p == 0 )
		{
			if ( !word.empty() )
				words.push_back( word );
			word.clear();
			if ( *p == 0 )
				break;
		}
		else
			word += *p;
	}

	if ( words.empty() || words[ 0 ] == "state" )
	{
		WriteState( words.size() >= 2 ? words[ 1 ].c_str() : "", Log );
	}
	else if ( words[ 0 ] == "spawn" && words.size() >= 2 )
	{
		std::vector<INT32> profiles;
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			profiles.push_back( atoi( words[ uiWord ].c_str() ) );
		Spawn( profiles, Log );
	}
	else if ( words[ 0 ] == "take" && words.size() == 2 )
	{
		Take( atoi( words[ 1 ].c_str() ), Log );
	}
	else if ( words[ 0 ] == "fill" )
	{
		Fill( Log );
	}
	else
		Log( "VEHICLELIST: unknown: %s", szLine ? szLine : "" );
}
