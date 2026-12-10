#include "VRCommonTiles.h"
#include "VRCommonTileList.h"
#include "TileDat.h"
#include "tiledef.h"
#include "worlddef.h"
#include "WorldDat.h"
#include "worldman.h"
#include "Tile Surface.h"
#include "Shade Table Util.h"
#include "Structure Internals.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Overhead.h"
#include "Items.h"
#include "Item Types.h"
#include "Handle Items.h"
#include "Isometric Utils.h"
#include "PATHAI.H"
#include <string.h>

// The common slots stand right after the last slot a map can hold, and the list of tiles has theirs at the same
// place; 1.13's own tile numbers (enum TileDefines) are only right while both hold.
#define FIRST_COMMON_TYPE		( FIRSTSWITCHES + 1 )
static const INT32 COMMON_TYPES = VR_COMMON_TILE_TYPE_COUNT;	// not a macro: the checks below are made by the list's own macro
#define MAP_FILE_FIRST_COMMON	240		// a common slot in a map file: this and up, in the order of the list

#define VR_X_PLACE_CHECK( s, sh, f, fs, n ) \
	static_assert( s >= FIRST_COMMON_TYPE && sh == s + 1 && sh < FIRST_COMMON_TYPE + COMMON_TYPES, "the common tile slots are not where the tile list expects them" ); \
	static_assert( sh##1 == s##LAST + 1, "a common slot's tiles are out of step with its slot" );
VR_COMMON_SLOTS( VR_X_PLACE_CHECK )
static_assert( VRSANDBAG == FIRST_COMMON_TYPE, "the common tile slots must follow the last slot a map can hold" );
static_assert( VRSANDBAG1 == FIRSTSWITCHES21 + 1, "the common tiles must follow the last tile a map can hold" );
static_assert( REVEALEDSLANTROOFS == FIRST_COMMON_TYPE + COMMON_TYPES, "1.13's slots must follow the common slots" );
static_assert( MAP_FILE_FIRST_COMMON + COMMON_TYPES <= 256 && NUMBEROFTILETYPES - COMMON_TYPES <= MAP_FILE_FIRST_COMMON, "a map file's type byte has no room for the common slots" );

void VRNameCommonTileFiles( void )
{
#define VR_X_NAME_FILES( s, sh, f, fs, n ) \
	strncpy( gTilesets[ 0 ].TileSurfaceFilenames[ s ], f, 32 ); \
	strncpy( gTilesets[ 0 ].TileSurfaceFilenames[ sh ], fs, 32 );
	VR_COMMON_SLOTS( VR_X_NAME_FILES )
#undef VR_X_NAME_FILES

	// no other tileset has a row for them: every map takes the base tileset's
	for ( INT32 iSet = 1; iSet < MAX_TILESETS; ++iSet )
		for ( INT32 iType = FIRST_COMMON_TYPE; iType < FIRST_COMMON_TYPE + COMMON_TYPES; ++iType )
			gTilesets[ iSet ].TileSurfaceFilenames[ iType ][ 0 ] = 0;
}

INT32 VRTilesetTableSlot( INT32 iTableIndex )
{
	return( iTableIndex < FIRST_COMMON_TYPE ? iTableIndex : iTableIndex + COMMON_TYPES );
}

UINT8 VRTileTypeFromMapFile( UINT8 ubFileType )
{
	if ( ubFileType < FIRST_COMMON_TYPE )
		return( ubFileType );
	if ( ubFileType >= MAP_FILE_FIRST_COMMON )
	{
		if ( ubFileType < MAP_FILE_FIRST_COMMON + COMMON_TYPES )
			return( (UINT8)( FIRST_COMMON_TYPE + ( ubFileType - MAP_FILE_FIRST_COMMON ) ) );
		return( ubFileType );	// no slot at all, in 1.13 or here; as 1.13 reads it
	}
	return( (UINT8)( ubFileType + COMMON_TYPES ) );
}

INT32 VRCommonStructSlot( INT32 iPair )
{
	return( iPair >= 0 && iPair < COMMON_TYPES / 2 ? FIRST_COMMON_TYPE + 2 * iPair : -1 );
}

void VRRemoveCommonStructs( INT32 sGridNo )
{
	RemoveAllStructsOfTypeRange( sGridNo, FIRST_COMMON_TYPE, FIRST_COMMON_TYPE + COMMON_TYPES - 1 );
}

UINT8 VRTileTypeToMapFile( UINT32 uiType )
{
	if ( uiType < (UINT32)FIRST_COMMON_TYPE )
		return( (UINT8)uiType );
	if ( uiType < (UINT32)( FIRST_COMMON_TYPE + COMMON_TYPES ) )
		return( (UINT8)( MAP_FILE_FIRST_COMMON + ( uiType - FIRST_COMMON_TYPE ) ) );
	return( (UINT8)( uiType - COMMON_TYPES ) );
}

// ---- for tests (VRTest.h: the step commontiles)

static const char* SlotWords( INT32 iType )
{
	return( iType >= 0 && iType < giNumberOfTileTypes ? gTileSurfaceName[ iType ] : "none" );
}

// What stands on the tile, as the game holds it.
static void WriteTile( INT32 sGridNo, const char* szLabel, VRCommonTilesLog Log )
{
	INT32 iNodes = 0;
	for ( LEVELNODE* pNode = gpWorldLevelData[ sGridNo ].pStructHead; pNode; pNode = pNode->pNext )
	{
		if ( pNode->uiFlags & ( LEVELNODE_ITEM | LEVELNODE_SOLDIER ) )
			continue;
		UINT32 uiType = 0;
		UINT16 usSub = 0;
		if ( pNode->usIndex >= giNumberOfTiles || !GetTileType( pNode->usIndex, &uiType ) )
			continue;
		GetTypeSubIndexFromTileIndex( uiType, pNode->usIndex, &usSub );
		const TILE_ELEMENT* pTile = &gTileDatabase[ pNode->usIndex ];
		UINT32 uiBuddyType = 0;
		const BOOLEAN fBuddy = ( pTile->uiFlags & HAS_SHADOW_BUDDY ) && pTile->sBuddyNum != -1 && GetTileType( (UINT16)pTile->sBuddyNum, &uiBuddyType );
		Log( "COMMONTILES   %s: tile %d holds %s/%u (slot %u of the list, file %s), structure data %s, flags %08X, shadow partner in %s",
			 szLabel, sGridNo, SlotWords( (INT32)uiType ), (UINT32)usSub, uiType, TileSurfaceFilenames[ uiType ],
			 pTile->pDBStructureRef && pTile->pDBStructureRef->pDBStructure ? "yes" : "no",
			 pTile->pDBStructureRef && pTile->pDBStructureRef->pDBStructure ? (UINT32)pTile->pDBStructureRef->pDBStructure->fFlags : 0,
			 fBuddy ? SlotWords( (INT32)uiBuddyType ) : "none" );
		++iNodes;
	}
	INT32 iStructures = 0;
	for ( STRUCTURE* pStructure = gpWorldLevelData[ sGridNo ].pStructureHead; pStructure; pStructure = pStructure->pNext )
		++iStructures;
	INT32 iShadows = 0;
	for ( LEVELNODE* pNode = gpWorldLevelData[ sGridNo ].pShadowHead; pNode; pNode = pNode->pNext )
		++iShadows;
	Log( "COMMONTILES   %s: tile %d has %d structure tile(s), %d structure(s) standing, %d shadow tile(s); a step onto it from the west costs %u (%u and up: no way)",
		 szLabel, sGridNo, iNodes, iStructures, iShadows, (UINT32)gubWorldMovementCosts[ sGridNo ][ EAST ][ 0 ], (UINT32)TRAVELCOST_BLOCKED );
}

void VRCommonTilesTest( UINT16 usProfile, BOOLEAN fKeep, VRCommonTilesLog Log )
{
	Log( "COMMONTILES tileset %d (%S); the list has %d tiles in %d slots, the common slots are %d to %d",
		 (INT32)giCurrentTilesetID, gTilesets[ giCurrentTilesetID ].zName, (INT32)gTileDatabaseSize, (INT32)giNumberOfTileTypes,
		 (INT32)FIRST_COMMON_TYPE, (INT32)( FIRST_COMMON_TYPE + COMMON_TYPES - 1 ) );

	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)usProfile, FALSE );
	if ( !pSoldier )
		Log( "COMMONTILES profile %d is not in the sector: nothing is built", (INT32)usProfile );

	INT32 iPlace = 0;
	for ( INT32 iPair = 0; VRCommonStructSlot( iPair ) >= 0; ++iPair )
	{
		const INT32 iSlot = VRCommonStructSlot( iPair );
		const char* szFile = gTilesets[ 0 ].TileSurfaceFilenames[ iSlot ];

		// where the map's own tileset has the file, the base tileset's row counted for the slots it leaves empty
		INT32 iOwn = -1;
		for ( INT32 iType = 0; iType < FIRST_COMMON_TYPE && iOwn < 0; ++iType )
		{
			const char* szRow = gTilesets[ giCurrentTilesetID ].TileSurfaceFilenames[ iType ][ 0 ] ? gTilesets[ giCurrentTilesetID ].TileSurfaceFilenames[ iType ] : gTilesets[ 0 ].TileSurfaceFilenames[ iType ];
			if ( _stricmp( szRow, szFile ) == 0 )
				iOwn = iType;
		}
		const INT32 iFound = GetTileSetTindexToTileSetName( giCurrentTilesetID, szFile );
		Log( "COMMONTILES %s: the tileset's own slots have it in %s; the game's search by file name finds it in %s (slot %d); the common slot %s is loaded with %u pictures",
			 szFile, SlotWords( iOwn ), SlotWords( iFound ), iFound, SlotWords( iSlot ),
			 gTileSurfaceArray[ iSlot ] && gTileSurfaceArray[ iSlot ]->vo ? (UINT32)gTileSurfaceArray[ iSlot ]->vo->usNumberOfObjects : 0 );

		if ( !pSoldier )
			continue;

		// what is built with this picture, and with what
		INT32 iConstruct = -1;
		for ( INT32 i = 0; i < STRUCTURE_CONSTRUCT_MAX && iConstruct < 0; ++i )
			if ( gStructureConstruct[ i ].usCreationItem && _stricmp( gStructureConstruct[ i ].szTileSetName, szFile ) == 0 )
				iConstruct = i;
		if ( iConstruct < 0 )
		{
			Log( "COMMONTILES   %s: nothing in StructureConstruct.xml is built with it", szFile );
			continue;
		}

		// a free tile near him: nothing standing on it or beside it, nobody on it
		INT32 sTile = NOWHERE;
		for ( ; iPlace < 400 && sTile == NOWHERE; ++iPlace )
		{
			const INT32 sTry = pSoldier->sGridNo + 3 + ( iPlace % 20 ) * 2 + ( iPlace / 20 - 10 ) * 2 * WORLD_COLS;
			if ( TileIsOutOfBounds( sTry ) || !GridNoOnVisibleWorldTile( sTry ) || gpWorldLevelData[ sTry ].pStructureHead || gpWorldLevelData[ sTry ].pStructHead
				 || WhoIsThere2( sTry, 0 ) != NOBODY || gubWorldMovementCosts[ sTry ][ EAST ][ 0 ] >= TRAVELCOST_BLOCKED )
				continue;
			sTile = sTry;
		}
		if ( sTile == NOWHERE )
		{
			Log( "COMMONTILES   %s: no free tile near tile %d", szFile, pSoldier->sGridNo );
			continue;
		}

		WriteTile( sTile, "before", Log );
		DeleteObj( &pSoldier->inv[ HANDPOS ] );
		CreateItem( gStructureConstruct[ iConstruct ].usCreationItem, 100, &pSoldier->inv[ HANDPOS ] );
		const BOOLEAN fBuilt = BuildFortification( sTile, pSoldier, &pSoldier->inv[ HANDPOS ] );
		Log( "COMMONTILES   %s: profile %d at tile %d builds \"%s\" with item %u on tile %d through the game's own building: %s",
			 szFile, (INT32)usProfile, pSoldier->sGridNo, gStructureConstruct[ iConstruct ].szTileSetDisplayName,
			 (UINT32)gStructureConstruct[ iConstruct ].usCreationItem, sTile, fBuilt ? "built" : "NOT BUILT" );
		WriteTile( sTile, "built", Log );

		if ( fKeep )
		{
			DeleteObj( &pSoldier->inv[ HANDPOS ] );
			continue;
		}

		// and taken down again with the tool the data names for it
		INT32 iDeconstruct = -1;
		for ( INT32 i = 0; i < STRUCTURE_DECONSTRUCT_MAX && iDeconstruct < 0; ++i )
			if ( gStructureDeconstruct[ i ].usDeconstructItem && _stricmp( gStructureDeconstruct[ i ].szTileSetName, szFile ) == 0 )
				iDeconstruct = i;
		if ( iDeconstruct < 0 )
		{
			Log( "COMMONTILES   %s: nothing in StructureDeconstruct.xml takes it down; it stays on tile %d", szFile, sTile );
			continue;
		}
		DeleteObj( &pSoldier->inv[ HANDPOS ] );
		CreateItem( gStructureDeconstruct[ iDeconstruct ].usDeconstructItem, 100, &pSoldier->inv[ HANDPOS ] );
		const BOOLEAN fRemoved = RemoveFortification( sTile, pSoldier, &pSoldier->inv[ HANDPOS ] );
		Log( "COMMONTILES   %s: taken down with item %u: %s", szFile, (UINT32)gStructureDeconstruct[ iDeconstruct ].usDeconstructItem, fRemoved ? "removed" : "NOT REMOVED" );
		WriteTile( sTile, "after", Log );
		DeleteObj( &pSoldier->inv[ HANDPOS ] );
	}
}
