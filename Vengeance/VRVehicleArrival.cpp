#include "VRVehicleArrival.h"
#include "Soldier Control.h"
#include "Soldier macros.h"
#include "Overhead.h"
#include "Animation Control.h"
#include "Animation Data.h"
#include "structure.h"
#include "worlddef.h"
#include "Isometric Utils.h"
#include "PATHAI.H"
#include "Strategic Movement.h"
#include "Soldier Init List.h"
#include "VRTankPlaces.h"

// the search widens to the next radius only when no tile fits within the one before (1.13 searches 12)
static const INT8 gbVRVehicleArrivalRadii[] = { 12, 24, 40 };

// the identifier the vehicle's own structure carries, so that it does not stand in its own way
static UINT16 VRVehicleOwnStructureID( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->pLevelNode != NULL && pSoldier->pLevelNode->pStructureData != NULL )
		return( pSoldier->pLevelNode->pStructureData->usStructureID );
	return( INVALID_STRUCTURE_ID );
}

BOOLEAN VRVehicleFitsFacing( SOLDIERTYPE* pSoldier, INT32 sGridNo, UINT8 ubDirection )
{
	if ( TileIsOutOfBounds( sGridNo ) || ubDirection >= NUM_WORLD_DIRECTIONS )
		return( FALSE );

	const UINT16 usAnimSurface = DetermineSoldierAnimationSurface( pSoldier, STANDING );
	STRUCTURE_FILE_REF* pStructureFileRef = GetAnimationStructureRef( pSoldier->ubID, usAnimSurface, STANDING );
	if ( !pStructureFileRef )
		return( FALSE );

	return( OkayToAddStructureToWorld( sGridNo, pSoldier->pathing.bLevel, &( pStructureFileRef->pDBStructureRef[ gOneCDirection[ ubDirection ] ] ),
		VRVehicleOwnStructureID( pSoldier ) ) );
}

// the nearest tile within the radius of the edge point that is reachable from it and where the vehicle fits facing
// inward and still fits one and two tiles further in; NOWHERE if there is none
static INT32 VRVehicleArrivalSearch( SOLDIERTYPE* pSoldier, INT32 sSweetGridNo, UINT8 ubInward, INT8 bRadius )
{
	// which tiles near the edge point can be reached from it, as 1.13's search finds them: a one-tile walker's pathing
	const INT16 sSaveNPCAPBudget = gubNPCAPBudget;
	const UINT8 ubSaveNPCDistLimit = gubNPCDistLimit;
	gubNPCAPBudget = 0;
	gubNPCDistLimit = (UINT8)bRadius;

	SOLDIERTYPE walker;
	walker.pathing.bLevel = 0;
	walker.bTeam = ENEMY_TEAM;
	walker.sGridNo = sSweetGridNo;

	for ( INT32 iRow = -bRadius; iRow <= bRadius; ++iRow )
	{
		const INT32 leftmost = ( ( sSweetGridNo + WORLD_COLS * iRow ) / WORLD_COLS ) * WORLD_COLS;
		for ( INT32 iCol = -bRadius; iCol <= bRadius; ++iCol )
		{
			const INT32 sGridNo = sSweetGridNo + WORLD_COLS * iRow + iCol;
			if ( sGridNo >= 0 && sGridNo < WORLD_MAX && sGridNo >= leftmost && sGridNo < leftmost + WORLD_COLS )
				gpWorldLevelData[ sGridNo ].uiFlags &= ~MAPELEMENT_REACHABLE;
		}
	}
	FindBestPath( &walker, GRIDSIZE, 0, WALKING, COPYREACHABLE, ( PATH_IGNORE_PERSON_AT_DEST | PATH_THROUGH_PEOPLE ) );

	gubNPCAPBudget = sSaveNPCAPBudget;
	gubNPCDistLimit = ubSaveNPCDistLimit;

	const INT16 sStep = DirectionInc( ubInward );
	INT32 sBest = NOWHERE;
	INT32 iBestRange = 999999;
	for ( INT32 iRow = -bRadius; iRow <= bRadius; ++iRow )
	{
		const INT32 leftmost = ( ( sSweetGridNo + WORLD_COLS * iRow ) / WORLD_COLS ) * WORLD_COLS;
		for ( INT32 iCol = -bRadius; iCol <= bRadius; ++iCol )
		{
			const INT32 sGridNo = sSweetGridNo + WORLD_COLS * iRow + iCol;
			if ( sGridNo < 0 || sGridNo >= WORLD_MAX || sGridNo < leftmost || sGridNo >= leftmost + WORLD_COLS )
				continue;
			if ( !( gpWorldLevelData[ sGridNo ].uiFlags & MAPELEMENT_REACHABLE ) || !NewOKDestination( pSoldier, sGridNo, TRUE, pSoldier->pathing.bLevel ) )
				continue;

			// it fits here facing into the map, and one and two tiles further in
			const INT32 sNext = NewGridNo( sGridNo, sStep );
			const INT32 sAfter = NewGridNo( sNext, sStep );
			if ( sNext == sGridNo || sAfter == sNext )
				continue;
			if ( !VRVehicleFitsFacing( pSoldier, sGridNo, ubInward ) || !VRVehicleFitsFacing( pSoldier, sNext, ubInward ) ||
				 !VRVehicleFitsFacing( pSoldier, sAfter, ubInward ) )
				continue;

			const INT32 iRange = GetRangeInCellCoordsFromGridNoDiff( sSweetGridNo, sGridNo );
			if ( iRange < iBestRange )
			{
				iBestRange = iRange;
				sBest = sGridNo;
			}
		}
	}
	return( sBest );
}

BOOLEAN VRVehicleArrivalSpot( SOLDIERTYPE* pSoldier, INT32* psGridNo, UINT8* pubDirection )
{
	// only an enemy tank or jeep of an arriving group; a map's own placements (no group yet) keep 1.13's way
	if ( !pSoldier || pSoldier->bTeam != ENEMY_TEAM || !ARMED_VEHICLE( pSoldier ) || pSoldier->ubGroupID == 0 )
		return( FALSE );

	const INT32 sSweetGridNo = pSoldier->sInsertionGridNo;
	const UINT8 ubInward = pSoldier->ubInsertionDirection;
	if ( TileIsOutOfBounds( sSweetGridNo ) || ubInward >= NUM_WORLD_DIRECTIONS )
		return( FALSE );

	for ( size_t i = 0; i < sizeof( gbVRVehicleArrivalRadii ) / sizeof( gbVRVehicleArrivalRadii[ 0 ] ); ++i )
	{
		const INT32 sBest = VRVehicleArrivalSearch( pSoldier, sSweetGridNo, ubInward, gbVRVehicleArrivalRadii[ i ] );
		if ( !TileIsOutOfBounds( sBest ) )
		{
			*psGridNo = sBest;
			*pubDirection = ubInward;
			return( TRUE );
		}
	}
	return( FALSE );
}

BOOLEAN AddPlacementToWorld( SOLDIERINITNODE* curr, GROUP* pGroup );	// Tactical/Soldier Init List.cpp

void VRPlaceVehiclesOnMappedTankPlaces( UINT16& usTanks, UINT16& usJeeps, UINT16& usMaxNum )
{
	// the mappers' own tank places first (soldier placements drawn as tanks), then the vehicle-only places the map
	// editor's batch wrote in (VRTankPlaces.h)
	for ( int iPass = 0; iPass < 2; ++iPass )
	{
		for ( SOLDIERINITNODE* curr = gSoldierInitHead; curr && usMaxNum && ( usTanks || usJeeps ); curr = curr->next )
		{
			if ( curr->pSoldier || !VRIsTankPlace( curr ) || VRIsVehicleOnlyPlace( curr ) != ( iPass == 1 ) )
				continue;

			if ( usTanks )
			{
				// the place's own hull stays
				curr->pBasicPlacement->ubSoldierClass = SOLDIER_CLASS_TANK;
				if ( curr->pDetailedPlacement )
					curr->pDetailedPlacement->ubSoldierClass = SOLDIER_CLASS_TANK;
				if ( !AddPlacementToWorld( curr, NULL ) )
					return;
				VRTankPlacesNote( "tank on a %s tank place, tile %d", iPass ? "written" : "mappers'", curr->pBasicPlacement->usStartingGridNo );
				--usTanks;
			}
			else
			{
				curr->pBasicPlacement->ubSoldierClass = SOLDIER_CLASS_JEEP;
				curr->pBasicPlacement->ubBodyType = COMBAT_JEEP;
				if ( curr->pDetailedPlacement )
				{
					curr->pDetailedPlacement->ubSoldierClass = SOLDIER_CLASS_JEEP;
					curr->pDetailedPlacement->ubBodyType = COMBAT_JEEP;
				}
				if ( !AddPlacementToWorld( curr, NULL ) )
					return;
				VRTankPlacesNote( "jeep on a %s tank place, tile %d", iPass ? "written" : "mappers'", curr->pBasicPlacement->usStartingGridNo );
				--usJeeps;
			}
			--usMaxNum;
		}
	}
}
