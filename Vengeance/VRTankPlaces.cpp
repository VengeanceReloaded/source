#include "VRTankPlaces.h"
#include <vector>
#include <algorithm>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "worlddef.h"
#include "worldman.h"
#include "tiledef.h"
#include "structure.h"
#include "Structure Internals.h"
#include "Isometric Utils.h"
#include "Exit Grids.h"
#include "Map Information.h"
#include "Soldier Control.h"
#include "Soldier Create.h"
#include "Soldier Init List.h"
#include "Soldier macros.h"
#include "Overhead Types.h"
#include "Animation Data.h"
#include "Animation Control.h"
#include "PATHAI.H"
#include "Campaign Types.h"
#include "Strategic Movement.h"

// the rules (VRTankPlaces.h says why)
static const INT16 VR_TANK_NEAR_GARRISON		= 12;	// an enemy placement this near
static const INT16 VR_TANK_APART			= 8;	// from any other tank place
static const INT16 VR_TANK_FROM_ENTRY		= 10;	// from the player's entry points
static const INT16 VR_TANK_FROM_PLACEMENT	= 2;	// no placement of anyone this near
static const INT32 VR_TANK_FROM_DOOR		= 3;	// no door or exit grid this near
static const INT32 VR_TANK_FROM_EDGE		= 6;	// the visible map goes on this far
static const INT32 VR_TANK_ROAD_BONUS		= 3;	// a road tile counts as this many enemy placements more

BOOLEAN VRIsTankPlace( const SOLDIERINITNODE* curr )
{
	if ( !curr || !curr->pBasicPlacement || curr->pBasicPlacement->bTeam != ENEMY_TEAM )
		return( FALSE );
	const INT8 bBody = curr->pDetailedPlacement ? curr->pDetailedPlacement->ubBodyType : curr->pBasicPlacement->ubBodyType;
	return( bBody == TANK_NW || bBody == TANK_NE );
}

BOOLEAN VRIsVehicleOnlyPlace( const SOLDIERINITNODE* curr )
{
	return( VRIsTankPlace( curr ) && ( curr->pBasicPlacement->ubSoldierClass == SOLDIER_CLASS_TANK || curr->pBasicPlacement->ubSoldierClass == SOLDIER_CLASS_JEEP ) );
}

// the tiles a walker reaches from the map's entry points; the game's own MAPELEMENT_REACHABLE marks are put back
static void VRReachableFromEntries( std::vector<UINT8>& reach )
{
	reach.assign( WORLD_MAX, 0 );
	std::vector<UINT8> before( WORLD_MAX, 0 );
	for ( INT32 i = 0; i < WORLD_MAX; ++i )
		before[ i ] = ( gpWorldLevelData[ i ].uiFlags & MAPELEMENT_REACHABLE ) ? 1 : 0;

	const INT32 entries[] = { gMapInformation.sNorthGridNo, gMapInformation.sEastGridNo, gMapInformation.sSouthGridNo,
		gMapInformation.sWestGridNo, gMapInformation.sCenterGridNo, gMapInformation.sIsolatedGridNo };

	const INT16 sSaveAPBudget = gubNPCAPBudget;
	const UINT8 ubSaveDistLimit = gubNPCDistLimit;
	gubNPCAPBudget = 0;
	gubNPCDistLimit = 0;
	for ( size_t e = 0; e < sizeof( entries ) / sizeof( entries[ 0 ] ); ++e )
	{
		if ( TileIsOutOfBounds( entries[ e ] ) || reach[ entries[ e ] ] )
			continue;
		for ( INT32 i = 0; i < WORLD_MAX; ++i )
			gpWorldLevelData[ i ].uiFlags &= ~MAPELEMENT_REACHABLE;
		SOLDIERTYPE walker;
		walker.bTeam = ENEMY_TEAM;
		walker.pathing.bLevel = 0;
		walker.sGridNo = entries[ e ];
		FindBestPath( &walker, GRIDSIZE, 0, WALKING, COPYREACHABLE, PATH_THROUGH_PEOPLE );
		for ( INT32 i = 0; i < WORLD_MAX; ++i )
			if ( gpWorldLevelData[ i ].uiFlags & MAPELEMENT_REACHABLE )
				reach[ i ] = 1;
	}
	gubNPCAPBudget = sSaveAPBudget;
	gubNPCDistLimit = ubSaveDistLimit;

	for ( INT32 i = 0; i < WORLD_MAX; ++i )
	{
		if ( before[ i ] )
			gpWorldLevelData[ i ].uiFlags |= MAPELEMENT_REACHABLE;
		else
			gpWorldLevelData[ i ].uiFlags &= ~MAPELEMENT_REACHABLE;
	}
}

// the tile dx, dy away; NOWHERE off the grid
static INT32 VRTileAt( INT32 sGridNo, INT32 dx, INT32 dy )
{
	const INT32 x = sGridNo % WORLD_COLS + dx;
	const INT32 y = sGridNo / WORLD_COLS + dy;
	if ( x < 0 || y < 0 || x >= WORLD_COLS || y >= WORLD_ROWS )
		return( NOWHERE );
	return( x + y * WORLD_COLS );
}

static BOOLEAN VROpenGround( INT32 sGridNo )
{
	// GridNoOnVisibleWorldTile also asks for the ground's height to be the map centre's
	if ( TileIsOutOfBounds( sGridNo ) || GridNoIndoors( sGridNo ) || !GridNoOnVisibleWorldTile( sGridNo ) )
		return( FALSE );
	switch ( GetTerrainType( sGridNo ) )
	{
		case FLAT_GROUND:
		case PAVED_ROAD:
		case DIRT_ROAD:
		case LOW_GRASS:
		case HIGH_GRASS:
			return( TRUE );
	}
	return( FALSE );
}

static BOOLEAN VRShapeFitsEveryWay( INT32 sGridNo, INT8 bBody )
{
	STRUCTURE_FILE_REF* pRef = gAnimStructureDatabase[ bBody ][ S_STRUCT ].pStructureFileRef;
	if ( !pRef )
		return( FALSE );
	for ( UINT8 ubDir = 0; ubDir < NUM_WORLD_DIRECTIONS; ++ubDir )
	{
		const UINT8 ubIndex = gOneCDirection[ ubDir ];
		if ( ubIndex >= pRef->usNumberOfStructures )
			return( FALSE );
		if ( !OkayToAddStructureToWorld( sGridNo, 0, &( pRef->pDBStructureRef[ ubIndex ] ), INVALID_STRUCTURE_ID ) )
			return( FALSE );
	}
	return( TRUE );
}

struct VRTankCandidate
{
	INT32 sGridNo;
	INT32 iScore;
	INT16 sNearest;
};

static bool VRBetterCandidate( const VRTankCandidate& a, const VRTankCandidate& b )
{
	if ( a.iScore != b.iScore )
		return( a.iScore > b.iScore );
	if ( a.sNearest != b.sNearest )
		return( a.sNearest < b.sNearest );
	return( a.sGridNo < b.sGridNo );
}

UINT8 VRFindTankPlaces( UINT8 ubWanted, INT32* psPlaces, UINT8* pubDirections, const INT32* psAlsoApart, UINT8 ubAlsoApart )
{
	if ( ubWanted > VR_TANK_PLACES_MAX )
		ubWanted = VR_TANK_PLACES_MAX;
	if ( !ubWanted || !gpWorldLevelData )
		return( 0 );

	// the placements: the garrison's own (enemies not drawn as tanks), the tank places, everyone
	std::vector<INT32> garrison, apart, everyone;
	for ( SOLDIERINITNODE* curr = gSoldierInitHead; curr; curr = curr->next )
	{
		if ( !curr->pBasicPlacement )
			continue;
		const INT32 sGridNo = curr->pBasicPlacement->usStartingGridNo;
		if ( TileIsOutOfBounds( sGridNo ) )
			continue;
		everyone.push_back( sGridNo );
		if ( VRIsTankPlace( curr ) )
			apart.push_back( sGridNo );
		else if ( curr->pBasicPlacement->bTeam == ENEMY_TEAM )
			garrison.push_back( sGridNo );
	}
	for ( UINT8 i = 0; psAlsoApart && i < ubAlsoApart; ++i )
		if ( !TileIsOutOfBounds( psAlsoApart[ i ] ) )
			apart.push_back( psAlsoApart[ i ] );
	if ( garrison.empty() )
		return( 0 );

	std::vector<INT32> entries;
	const INT32 sides[] = { gMapInformation.sNorthGridNo, gMapInformation.sEastGridNo, gMapInformation.sSouthGridNo, gMapInformation.sWestGridNo };
	for ( size_t e = 0; e < 4; ++e )
		if ( !TileIsOutOfBounds( sides[ e ] ) )
			entries.push_back( sides[ e ] );

	std::vector<UINT8> reach;
	VRReachableFromEntries( reach );

	static const INT32 edge[][ 2 ] = { { VR_TANK_FROM_EDGE, 0 }, { -VR_TANK_FROM_EDGE, 0 }, { 0, VR_TANK_FROM_EDGE }, { 0, -VR_TANK_FROM_EDGE },
		{ 4, 4 }, { -4, 4 }, { 4, -4 }, { -4, -4 } };

	std::vector<VRTankCandidate> found;
	for ( INT32 sGridNo = 0; sGridNo < WORLD_MAX; ++sGridNo )
	{
		if ( !reach[ sGridNo ] )
			continue;

		// outdoors on open ground, and the tiles around it too
		BOOLEAN fOpen = TRUE;
		for ( INT32 dy = -1; dy <= 1 && fOpen; ++dy )
			for ( INT32 dx = -1; dx <= 1 && fOpen; ++dx )
				fOpen = VROpenGround( VRTileAt( sGridNo, dx, dy ) );
		if ( !fOpen )
			continue;

		// near the garrison's placements
		INT32 iNear = 0;
		INT16 sNearest = 32767;
		for ( size_t i = 0; i < garrison.size(); ++i )
		{
			const INT16 sDist = PythSpacesAway( sGridNo, garrison[ i ] );
			if ( sDist <= VR_TANK_NEAR_GARRISON )
				++iNear;
			if ( sDist < sNearest )
				sNearest = sDist;
		}
		if ( !iNear )
			continue;

		BOOLEAN fOk = TRUE;
		for ( size_t i = 0; i < everyone.size() && fOk; ++i )
			fOk = PythSpacesAway( sGridNo, everyone[ i ] ) > VR_TANK_FROM_PLACEMENT;
		for ( size_t i = 0; i < apart.size() && fOk; ++i )
			fOk = PythSpacesAway( sGridNo, apart[ i ] ) >= VR_TANK_APART;
		for ( size_t i = 0; i < entries.size() && fOk; ++i )
			fOk = PythSpacesAway( sGridNo, entries[ i ] ) >= VR_TANK_FROM_ENTRY;
		for ( size_t i = 0; i < sizeof( edge ) / sizeof( edge[ 0 ] ) && fOk; ++i )
		{
			const INT32 sEdge = VRTileAt( sGridNo, edge[ i ][ 0 ], edge[ i ][ 1 ] );
			fOk = !TileIsOutOfBounds( sEdge ) && GridNoOnVisibleWorldTile( sEdge );
		}
		for ( INT32 dy = -VR_TANK_FROM_DOOR; dy <= VR_TANK_FROM_DOOR && fOk; ++dy )
			for ( INT32 dx = -VR_TANK_FROM_DOOR; dx <= VR_TANK_FROM_DOOR && fOk; ++dx )
			{
				const INT32 sNear = VRTileAt( sGridNo, dx, dy );
				if ( !TileIsOutOfBounds( sNear ) )
					fOk = !FindStructure( sNear, STRUCTURE_ANYDOOR ) && !ExitGridAtGridNo( sNear );
			}
		if ( !fOk || !VRShapeFitsEveryWay( sGridNo, TANK_NW ) || !VRShapeFitsEveryWay( sGridNo, COMBAT_JEEP ) )
			continue;

		const UINT8 ubTerrain = GetTerrainType( sGridNo );
		VRTankCandidate c;
		c.sGridNo = sGridNo;
		c.iScore = iNear + ( ( ubTerrain == PAVED_ROAD || ubTerrain == DIRT_ROAD ) ? VR_TANK_ROAD_BONUS : 0 );
		c.sNearest = sNearest;
		found.push_back( c );
	}

	std::sort( found.begin(), found.end(), VRBetterCandidate );

	UINT8 ubFound = 0;
	for ( size_t i = 0; i < found.size() && ubFound < ubWanted; ++i )
	{
		BOOLEAN fApart = TRUE;
		for ( UINT8 k = 0; k < ubFound && fApart; ++k )
			fApart = PythSpacesAway( found[ i ].sGridNo, psPlaces[ k ] ) >= VR_TANK_APART;
		if ( !fApart )
			continue;

		psPlaces[ ubFound ] = found[ i ].sGridNo;

		// facing the nearest entry point, where the player's people come from; the map's centre if it has none
		INT32 sFace = gMapInformation.sCenterGridNo;
		INT16 sBest = 32767;
		for ( size_t e = 0; e < entries.size(); ++e )
		{
			const INT16 sDist = PythSpacesAway( found[ i ].sGridNo, entries[ e ] );
			if ( sDist < sBest )
			{
				sBest = sDist;
				sFace = entries[ e ];
			}
		}
		pubDirections[ ubFound ] = TileIsOutOfBounds( sFace ) ? SOUTH : (UINT8)GetDirectionToGridNoFromGridNo( sFace, found[ i ].sGridNo );
		if ( pubDirections[ ubFound ] >= NUM_WORLD_DIRECTIONS )
			pubDirections[ ubFound ] = SOUTH;
		++ubFound;
	}
	return( ubFound );
}

UINT8 VRAddTankPlacesToMap( UINT8 ubTotal, INT32* psAdded, UINT8* pubDirections )
{
	UINT8 ubHas = 0;
	for ( SOLDIERINITNODE* curr = gSoldierInitHead; curr; curr = curr->next )
		if ( VRIsTankPlace( curr ) )
			++ubHas;
	if ( ubHas >= ubTotal )
		return( 0 );

	const UINT8 ubFound = VRFindTankPlaces( ubTotal - ubHas, psAdded, pubDirections );
	for ( UINT8 i = 0; i < ubFound; ++i )
	{
		BASIC_SOLDIERCREATE_STRUCT bp;
		memset( &bp, 0, sizeof( bp ) );
		bp.fDetailedPlacement = FALSE;
		bp.fPriorityExistance = FALSE;
		bp.usStartingGridNo = psAdded[ i ];
		bp.bTeam = ENEMY_TEAM;
		bp.ubSoldierClass = SOLDIER_CLASS_TANK;
		bp.ubBodyType = TANK_NW;
		bp.bOrders = STATIONARY;
		bp.bAttitude = DEFENSIVE;
		bp.bRelativeAttributeLevel = 2;		// the editor's own defaults
		bp.bRelativeEquipmentLevel = 2;
		bp.ubDirection = pubDirections[ i ];
		SOLDIERINITNODE* pNode = AddBasicPlacementToSoldierInitList( &bp );
		if ( !pNode )
			return( i );
	}
	return( ubFound );
}

// ------------------------------------------------------------------------------------------------------------------
// The game

static std::string gsVRTankPlacesReport;

void VRTankPlacesNote( const char* szFormat, ... )
{
	if ( gsVRTankPlacesReport.size() > 4000 )
		return;
	char sz[ 256 ];
	va_list args;
	va_start( args, szFormat );
	vsnprintf( sz, sizeof( sz ), szFormat, args );
	va_end( args );
	sz[ sizeof( sz ) - 1 ] = 0;
	if ( !gsVRTankPlacesReport.empty() )
		gsVRTankPlacesReport += "; ";
	gsVRTankPlacesReport += sz;
}

std::string VRTankPlacesTakeReport( void )
{
	std::string out;
	out.swap( gsVRTankPlacesReport );
	return( out );
}

UINT32 VRMostEnemiesOnMap( UINT32 uiPlacements, INT16 sSectorX, INT16 sSectorY )
{
	UINT32 uiVehicleOnly = 0;
	for ( SOLDIERINITNODE* curr = gSoldierInitHead; curr; curr = curr->next )
		if ( VRIsVehicleOnlyPlace( curr ) )
			++uiVehicleOnly;
	if ( !uiVehicleOnly )
		return( uiPlacements );

	// the tanks and jeeps the sector has: its garrison's and those of enemy groups standing in it
	const SECTORINFO* pSector = &SectorInfo[ SECTOR( sSectorX, sSectorY ) ];
	UINT32 uiVehicles = ( pSector->ubNumTanks - pSector->ubTanksInBattle ) + ( pSector->ubNumJeeps - pSector->ubJeepsInBattle );
	for ( GROUP* pGroup = gpGroupList; pGroup; pGroup = pGroup->next )
	{
		if ( pGroup->usGroupTeam == ENEMY_TEAM && !pGroup->fVehicle && pGroup->pEnemyGroup &&
			 pGroup->ubSectorX == sSectorX && pGroup->ubSectorY == sSectorY )
		{
			uiVehicles += ( pGroup->pEnemyGroup->ubNumTanks - pGroup->pEnemyGroup->ubTanksInBattle ) +
				( pGroup->pEnemyGroup->ubNumJeeps - pGroup->pEnemyGroup->ubJeepsInBattle );
		}
	}

	const UINT32 uiUnused = uiVehicleOnly > uiVehicles ? uiVehicleOnly - uiVehicles : 0;
	return( uiPlacements > uiUnused ? uiPlacements - uiUnused : 0 );
}

BOOLEAN AddPlacementToWorld( SOLDIERINITNODE* curr, GROUP* pGroup );	// Tactical/Soldier Init List.cpp

// the free enemy placement a vehicle is moved from: one 1.13 would fill last (no priority, no detailed information),
// never a tank place or a character's own
static SOLDIERINITNODE* VRPlacementToMove( void )
{
	SOLDIERINITNODE* pBest = NULL;
	INT32 iBestRank = -1;
	for ( SOLDIERINITNODE* curr = gSoldierInitHead; curr; curr = curr->next )
	{
		if ( curr->pSoldier || !curr->pBasicPlacement || curr->pBasicPlacement->bTeam != ENEMY_TEAM || VRIsTankPlace( curr ) )
			continue;
		if ( curr->pDetailedPlacement && curr->pDetailedPlacement->ubProfile != NO_PROFILE )
			continue;
		const INT32 iRank = ( curr->pBasicPlacement->fPriorityExistance ? 0 : 2 ) + ( curr->pDetailedPlacement ? 0 : 1 );
		if ( iRank >= iBestRank )	// the later of equals: 1.13 fills the list from its head
		{
			iBestRank = iRank;
			pBest = curr;
		}
	}
	return( pBest );
}

void VRPlaceVehiclesOnFoundPlaces( UINT16& usTanks, UINT16& usJeeps, UINT16& usMaxNum )
{
	if ( !usMaxNum || ( !usTanks && !usJeeps ) )
		return;

	UINT8 ubWanted = (UINT8)min( (UINT32)( usTanks + usJeeps ), (UINT32)VR_TANK_PLACES_MAX );
	INT32 sPlaces[ VR_TANK_PLACES_MAX ];
	UINT8 ubDirections[ VR_TANK_PLACES_MAX ];
	const UINT8 ubFound = VRFindTankPlaces( ubWanted, sPlaces, ubDirections );
	if ( ubFound < ubWanted )
		VRTankPlacesNote( "%u tanks or jeeps without a place, %u places found: 1.13's own pass takes the rest", (UINT32)ubWanted, (UINT32)ubFound );

	for ( UINT8 i = 0; i < ubFound && usMaxNum && ( usTanks || usJeeps ); ++i )
	{
		SOLDIERINITNODE* curr = VRPlacementToMove();
		if ( !curr )
			return;

		const BOOLEAN fTank = usTanks > 0;
		const INT32 sFrom = curr->pBasicPlacement->usStartingGridNo;
		const UINT8 ubClass = fTank ? SOLDIER_CLASS_TANK : SOLDIER_CLASS_JEEP;
		const INT8 bBody = fTank ? TANK_NW : COMBAT_JEEP;
		curr->pBasicPlacement->ubSoldierClass = ubClass;
		curr->pBasicPlacement->ubBodyType = bBody;
		curr->pBasicPlacement->usStartingGridNo = sPlaces[ i ];
		curr->pBasicPlacement->ubDirection = ubDirections[ i ];
		curr->pBasicPlacement->bOrders = STATIONARY;
		if ( curr->pDetailedPlacement )
		{
			curr->pDetailedPlacement->ubSoldierClass = ubClass;
			curr->pDetailedPlacement->ubBodyType = bBody;
			curr->pDetailedPlacement->sInsertionGridNo = sPlaces[ i ];
			curr->pDetailedPlacement->ubDirection = ubDirections[ i ];
			curr->pDetailedPlacement->bOrders = STATIONARY;
		}
		if ( !AddPlacementToWorld( curr, NULL ) )
		{
			VRTankPlacesNote( "%s on a found place, tile %d: could not be added", fTank ? "tank" : "jeep", sPlaces[ i ] );
			return;
		}
		VRTankPlacesNote( "%s on a found place, tile %d facing %u (the placement of tile %d moved there)", fTank ? "tank" : "jeep", sPlaces[ i ],
			(UINT32)ubDirections[ i ], sFrom );
		if ( fTank )
			--usTanks;
		else
			--usJeeps;
		--usMaxNum;
	}
}

void VRVehicleOnlyPlacesToSoldierPlaces( void )
{
	for ( SOLDIERINITNODE* curr = gSoldierInitHead; curr; curr = curr->next )
	{
		if ( curr->pSoldier || !VRIsVehicleOnlyPlace( curr ) )
			continue;
		curr->pBasicPlacement->ubSoldierClass = SOLDIER_CLASS_ARMY;
		curr->pBasicPlacement->ubBodyType = -1;		// a soldier's body, chosen when he is made
		if ( curr->pDetailedPlacement )
		{
			curr->pDetailedPlacement->ubSoldierClass = SOLDIER_CLASS_ARMY;
			curr->pDetailedPlacement->ubBodyType = -1;
		}
	}
}
