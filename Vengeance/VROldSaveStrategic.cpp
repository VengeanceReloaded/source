// Old V:R saves: the strategic layer. Layouts: docs/old-saves/layout-2-finances-to-vehicles.md.

#include "VROldSave.h"
#include "VROldSaveStructs.h"
#include "Campaign Types.h"
#include "Strategic Movement.h"
#include "Squads.h"
#include "Vehicles.h"
#include "Strategic Mines.h"
#include "VRProfiles.h"
#include "BufferMan.h"
#include <cstring>

extern INT8 SquadMovementGroups[ NUMBER_OF_SQUADS ];

// Sectors: 116 bytes then, one-byte soldier counts

BOOLEAN VRLoadOldSectorInfo( CHAR8** ppBuffer, SECTORINFO* pSector )
{
	VRNoteOldBlock( "Sector records", ppBuffer );
	VROldSECTORINFO old;
	if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( old ), "old SECTORINFO" ) )
		return( FALSE );

	// not left over from the game played before
	memset( pSector, 0, sizeof( *pSector ) );
	VRCopyOldSECTORINFO( old, *pSector );

	// one counter then, one per kind of prisoner today
	pSector->uiInterrogationHundredsLeft[ 0 ] = old.uiInterrogationHundredsLeft;
	for ( size_t i = 1; i < VR_OLD_COUNT( pSector->uiInterrogationHundredsLeft ); ++i )
		pSector->uiInterrogationHundredsLeft[ i ] = 0;

	// no sector is loaded
	pSector->ubTroopsInBattle = pSector->ubElitesInBattle = pSector->ubAdminsInBattle = pSector->ubCreaturesInBattle = 0;

	// was "direction of noticed enemies known"
	pSector->uiFlags &= ~0x8000;

	return( TRUE );
}

// Underground sectors: 72 bytes then

BOOLEAN VRLoadOldUndergroundSector( CHAR8** ppBuffer, UNDERGROUND_SECTORINFO* pSector )
{
	VRNoteOldBlock( "Underground sectors", ppBuffer );
	VROldUNDERGROUND_SECTORINFO old;
	if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( old ), "old UNDERGROUND_SECTORINFO" ) )
		return( FALSE );

	memset( pSector, 0, sizeof( *pSector ) );
	VRCopyOldUNDERGROUND_SECTORINFO( old, *pSector );
	pSector->ubTroopsInBattle = pSector->ubElitesInBattle = pSector->ubAdminsInBattle = pSector->ubCreaturesInBattle = 0;
	return( TRUE );
}

// 20 squads then; VRResolveOldSquads makes the new ones' travel groups

BOOLEAN VRLoadOldSquads( CHAR8** ppBuffer )
{
	VRNoteOldBlock( "Squads", ppBuffer );
	for ( INT32 iSquad = 0; iSquad < NUMBER_OF_SQUADS; ++iSquad )
	{
		for ( INT32 iSlot = 0; iSlot < NUMBER_OF_SOLDIERS_PER_SQUAD; ++iSlot )
			Squad[ iSquad ][ iSlot ] = NULL;
	}

	struct VROldSquadEntry { INT16 uiID; INT16 sPadding[ 5 ]; };
	static_assert( sizeof( VROldSquadEntry ) == 12, "old squad entry" );
	const INT32 iOldSquads = 20;

	for ( INT32 iSquad = 0; iSquad < iOldSquads; ++iSquad )
	{
		for ( INT32 iSlot = 0; iSlot < NUMBER_OF_SOLDIERS_PER_SQUAD; ++iSlot )
		{
			VROldSquadEntry entry;
			if ( !LoadDataFromBuffer( &entry, *ppBuffer, sizeof( entry ), "old squad entry" ) )
				return( FALSE );
			if ( entry.uiID >= 0 )
			{
				const SoldierID id = VROldSoldierSlot( (UINT32)entry.uiID );
				Squad[ iSquad ][ iSlot ] = ( id != NOBODY ) ? &Menptr[ id.i ] : NULL;
			}
		}
	}

	INT8 groups[ 20 ];
	if ( !LoadDataFromBuffer( groups, *ppBuffer, sizeof( groups ), "old SquadMovementGroups" ) )
		return( FALSE );
	for ( INT32 iSquad = 0; iSquad < NUMBER_OF_SQUADS; ++iSquad )
		SquadMovementGroups[ iSquad ] = ( iSquad < iOldSquads ) ? groups[ iSquad ] : 0;

	return( TRUE );
}

void VRResolveOldSquads( void )
{
	// as InitSquads does
	for ( INT32 iSquad = 20; iSquad < NUMBER_OF_SQUADS; ++iSquad )
	{
		if ( SquadMovementGroups[ iSquad ] && GetGroup( SquadMovementGroups[ iSquad ] ) )
			continue;
		SquadMovementGroups[ iSquad ] = CreateNewPlayerGroupDepartingFromSector( 1, 1 );
		GROUP* pGroup = GetGroup( SquadMovementGroups[ iSquad ] );
		if ( pGroup )
			pGroup->fPersistant = TRUE;
	}
}

// A group was 84 bytes, an enemy group 29, with one-byte counts. Today's team number was a BOOLEAN
// for the player's; 1.13's branch for saves before STRATEGIC_TEAM_GROUPS converts it.

BOOLEAN VRLoadOldGroup( CHAR8** ppBuffer, GROUP* pGroup )
{
	VRNoteOldBlock( "Travel groups", ppBuffer );
	VROldGROUP old;
	if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( old ), "old GROUP" ) )
		return( FALSE );

	memset( pGroup, 0, sizeof( *pGroup ) );
	VRCopyOldGROUP( old, *pGroup );
	pGroup->usGroupTeam = old.fPlayer ? 1 : 0;
	return( TRUE );
}

BOOLEAN VRLoadOldEnemyGroup( CHAR8** ppBuffer, ENEMYGROUP* pEnemyGroup )
{
	VROldENEMYGROUP old;
	if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( old ), "old ENEMYGROUP" ) )
		return( FALSE );

	memset( pEnemyGroup, 0, sizeof( *pEnemyGroup ) );
	VRCopyOldENEMYGROUP( old, *pEnemyGroup );
	pEnemyGroup->ubNumTanks = old.numTanks;
	pEnemyGroup->ubTroopsInBattle = pEnemyGroup->ubElitesInBattle = pEnemyGroup->ubAdminsInBattle = 0;
	return( TRUE );
}

// Vehicles: 132 bytes then and now, fields moved. The type is a profile number of its own meaning:
// 163 and 164 are helicopter and tank here, not I.M.P. slots; pickup and jeep have new numbers.

static UINT16 VROldVehicleType( UINT32 uiOld )
{
	if ( uiOld == 160 )		return( VR_PICKUP );
	if ( uiOld == 162 )		return( VR_JEEP );
	return( (UINT16)uiOld );
}

BOOLEAN VRLoadOldVehicle( CHAR8** ppBuffer, VEHICLETYPE* pVehicle )
{
	VRNoteOldBlock( "Vehicles", ppBuffer );
	VROldVEHICLETYPE old;
	if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( old ), "old VEHICLETYPE" ) )
		return( FALSE );

	VRCopyOldVEHICLETYPE( old, *pVehicle );
	pVehicle->ubVehicleType = VROldVehicleType( old.ubVehicleType );
	pVehicle->ubProfileID = VROldVehicleType( old.ubProfileID );
	pVehicle->pMercPath = NULL;
	for ( UINT32 i = 0; i < MAXPASSENGERS; ++i )
	{
		const UINT32 uiOld = (UINT32)(uintptr_t)old.pPassengers[ i ];
		pVehicle->pPassengers[ i ] = (SOLDIERTYPE*)(uintptr_t)( ( uiOld == NO_PROFILE ) ? NO_PROFILE : VROldProfileNumber( uiOld ) );
	}
	return( TRUE );
}

// only the head miners' profile numbers change
void VRFixOldMines( void )
{
	for ( size_t i = 0; i < gHeadMinerData.size(); ++i )
		gHeadMinerData[ i ].usProfileId = VROldProfileNumber( gHeadMinerData[ i ].usProfileId );
}
