#include "types.h"
#include "VRTilePool.h"
#include "TileDat.h"
#include "tiledef.h"
#include "worlddef.h"
#include "WorldDat.h"
#include "worldman.h"
#include "Tile Surface.h"
#include "Tile Cache.h"
#include "Shade Table Util.h"
#include "Structure Internals.h"
#include "FileMan.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Overhead.h"
#include "Items.h"
#include "Item Types.h"
#include "Handle Items.h"
#include "Isometric Utils.h"
#include "PATHAI.H"
#include <string.h>
#include <stdio.h>
#include <vector>

// ---- the lists, checked against 1.13's enums at compile time

// 1.13's types in 1.13's order: the place in this list is a type's number in 1.13, in the tileset table and in a
// map file
static const UINT16 s113Type[] =
{
#define VR_T( name ) name,
	VR_113_TILE_TYPES( VR_T )
#undef VR_T
};
static_assert( sizeof( s113Type ) / sizeof( s113Type[ 0 ] ) == VR_113_TILE_TYPE_COUNT, "VRTilePoolList.h's list of 1.13's types is out of step with itself" );
static_assert( NUMBEROFTILETYPES == VR_113_TILE_TYPE_COUNT + VR_POOL_TYPE_COUNT, "the list of tile types holds something that is neither 1.13's nor the pool's: run Vengeance/tools/tile_pool_make.py" );
static_assert( VR_113_TILE_TYPE_COUNT < 255, "a map file's type byte cannot name every 1.13 type and keep 255 for the pool" );
static_assert( VR_POOL_HIGHEST_NUMBER < 64000, "the pool's own numbers must fit two bytes with room for the save code" );

// every block ends right before its 1.13 type, in the list of types and in the list of tiles
#define VR_B( X, tile ) \
	static_assert( VRPOOL_##X##_END + 1 == X, "a block of pool types is not right before its 1.13 type (TileDat.h, enum TileTypeDefines)" ); \
	static_assert( VRPOOL_##X##_TILEEND + 1 == tile, "a block of pool tiles is not right before its 1.13 type's first tile (TileDat.h, enum TileDefines)" );
VR_POOL_BLOCKS( VR_B )
#undef VR_B

// the pool's tiles all lie below 32767: a shadow's partner and the door lists are kept in 15 bits
static_assert( FIRSTSWITCHES21 < 32767, "the tiles a map can hold no longer fit the 15-bit tile numbers (shadow partners, door lists)" );

struct POOL_RECORD
{
	UINT16		usNumber;			// its own number, for files; never changes (docs/tilesets/pool.tsv)
	UINT16		usBlockType;		// the block's first type
	UINT16		usBlockTypes;		// how many types the block holds
	UINT16		usBlockTile;		// the block's first tile
	UINT16		usBaseType;			// the 1.13 type it behaves like
	UINT8		ubSet;				// the tileset whose folder holds the file
	const char*	szFile;
	UINT16		usPartner;			// a structure's shadow, a shadow's structure: that pool type's number; 0 none
	UINT16		usTiles;
	UINT8		fShadow;
	UINT16		usRoad;				// a road picture's road pieces: that pool type's number; 0 none
};

static const POOL_RECORD sRecord[] =
{
#define VR_POOL_RECORD( number, block, base, set, file, partner, tiles, shadow, road ) \
	{ number, VRPOOL_##block, VR_POOL_COUNT_##block, VRPOOL_##block##_TILE1, base, set, file, partner, tiles, shadow, road },
#include "VRTilePoolData.inc"
#undef VR_POOL_RECORD
	{ 0, 0, 0, 0, 0, 0, "", 0, 0, 0, 0 }	// so that an empty pool still compiles
};
static const INT32 RECORDS = sizeof( sRecord ) / sizeof( sRecord[ 0 ] ) - 1;
static_assert( sizeof( sRecord ) / sizeof( sRecord[ 0 ] ) - 1 == VR_POOL_TYPE_COUNT, "VRTilePoolData.inc and VRTilePoolList.h are out of step: run Vengeance/tools/tile_pool_make.py" );

#define MAP_FILE_POOL_TYPE		255			// a pool tile's type byte in a map file
#define SAVE_FIRST_POOL			1000		// a pool type in a saved game: this plus its own number
static const char MAP_FILE_MARK[ 8 ] = { 'V', 'R', 'P', 'O', 'O', 'L', '0', '1' };	// the last 8 bytes of a map file that holds pool tiles

// ---- made once at the start

static BOOLEAN	sfReady = FALSE;
static UINT16	sTypeOfRecord[ VR_POOL_TYPE_COUNT + 1 ];
static UINT16	sTileOfRecord[ VR_POOL_TYPE_COUNT + 1 ];		// its first tile
static INT16	sRecordOfType[ NUMBEROFTILETYPES ];				// -1: a 1.13 type
static INT16	sRecordOfNumber[ VR_POOL_HIGHEST_NUMBER + 1 ];	// -1: no such pool type (any more)
static UINT8	s113OfType[ NUMBEROFTILETYPES ];				// a 1.13 type's number in 1.13; 255 for a pool type
static UINT16	s113Tiles[ VR_113_TILE_TYPE_COUNT ];			// 1.13's tiles per type, by 1.13's number
static UINT32	s113FirstTile[ VR_113_TILE_TYPE_COUNT + 1 ];	// 1.13's first tile of a type, by 1.13's number
static UINT32	sFirstTileOfType[ NUMBEROFTILETYPES + 1 ];		// the first tile of a type in this build, as the list of tiles has it
static CHAR8	sPoolName[ VR_POOL_TYPE_COUNT + 1 ][ 16 ];
static UINT8	sTerrain[ VR_POOL_TYPE_COUNT + 1 ];			// what its tileset's terrain routine gives its base type; NOT_SET: nothing
static BOOLEAN	sfTerrainKnown = FALSE;
#define NOT_SET	0xFF

static void Complain( const char* format, ... )
{
	FILE* pLog = fopen( "vr_tilepool.log", "a" );
	if ( !pLog )
		return;
	va_list args;
	va_start( args, format );
	vfprintf( pLog, format, args );
	va_end( args );
	fputc( '\n', pLog );
	fclose( pLog );
}

static inline INT32 RecordOf( UINT32 uiType )
{
	return( uiType < NUMBEROFTILETYPES ? sRecordOfType[ uiType ] : -1 );
}

void VRTilePoolInit( void )
{
	if ( sfReady )
		return;
	sfReady = TRUE;

	// 1.13's per-type tables are written out in 1.13's order; spread them to the order of the list
	STR names[ VR_113_TILE_TYPE_COUNT ];
	UINT32 uiTile = 0;
	for ( INT32 n = 0; n < VR_113_TILE_TYPE_COUNT; ++n )
	{
		s113Tiles[ n ] = gNumTilesPerType[ n ];
		names[ n ] = gTileSurfaceName[ n ];
		s113FirstTile[ n ] = uiTile;
		uiTile += s113Tiles[ n ];
	}
	s113FirstTile[ VR_113_TILE_TYPE_COUNT ] = uiTile;
	memset( gNumTilesPerType, 0, sizeof( gNumTilesPerType ) );
	memset( gTileSurfaceName, 0, sizeof( gTileSurfaceName ) );
	memset( s113OfType, 255, sizeof( s113OfType ) );
	memset( sRecordOfType, -1, sizeof( sRecordOfType ) );
	memset( sRecordOfNumber, -1, sizeof( sRecordOfNumber ) );
	for ( INT32 n = 0; n < VR_113_TILE_TYPE_COUNT; ++n )
	{
		gNumTilesPerType[ s113Type[ n ] ] = s113Tiles[ n ];
		gTileSurfaceName[ s113Type[ n ] ] = names[ n ];
		s113OfType[ s113Type[ n ] ] = (UINT8)n;
	}

	// the pool types: block by block as the records stand
	INT32 iInBlock = 0;
	UINT32 uiTilesInBlock = 0;
	for ( INT32 r = 0; r < RECORDS; ++r )
	{
		const POOL_RECORD& rec = sRecord[ r ];
		if ( r > 0 && sRecord[ r - 1 ].usBlockType != rec.usBlockType )
		{
			if ( iInBlock != sRecord[ r - 1 ].usBlockTypes )
				Complain( "the block of pool types at %d holds %d records, the list says %d: run Vengeance/tools/tile_pool_make.py", (INT32)sRecord[ r - 1 ].usBlockType, iInBlock, (INT32)sRecord[ r - 1 ].usBlockTypes );
			iInBlock = 0;
			uiTilesInBlock = 0;
		}
		const UINT16 usType = (UINT16)( rec.usBlockType + iInBlock );
		sTypeOfRecord[ r ] = usType;
		sTileOfRecord[ r ] = (UINT16)( rec.usBlockTile + uiTilesInBlock );
		sRecordOfType[ usType ] = (INT16)r;
		sRecordOfNumber[ rec.usNumber ] = (INT16)r;
		gNumTilesPerType[ usType ] = rec.usTiles;
		sprintf( sPoolName[ r ], "VRPOOL%u", (UINT32)rec.usNumber );
		gTileSurfaceName[ usType ] = sPoolName[ r ];
		++iInBlock;
		uiTilesInBlock += rec.usTiles;
	}

	// every type's first tile, as the list of tiles (enum TileDefines) has it
	uiTile = 0;
	for ( INT32 t = 0; t < NUMBEROFTILETYPES; ++t )
	{
		sFirstTileOfType[ t ] = uiTile;
		uiTile += gNumTilesPerType[ t ];
	}
	sFirstTileOfType[ NUMBEROFTILETYPES ] = uiTile;
	for ( INT32 r = 0; r < RECORDS; ++r )
		if ( sFirstTileOfType[ sTypeOfRecord[ r ] ] != sTileOfRecord[ r ] )
		{
			Complain( "pool type %u: the per-type tile counts put it at tile %u, the list of tiles at %u: run Vengeance/tools/tile_pool_make.py", (UINT32)sRecord[ r ].usNumber, sFirstTileOfType[ sTypeOfRecord[ r ] ], (UINT32)sTileOfRecord[ r ] );
			break;
		}

	// The map editor finds a door's shadow by its place in the run (Editor/edit_sys.cpp, PasteSingleWallCommon):
	// the k-th pool door's shadow has to be the k-th pool door shadow.
	for ( INT32 r = 0; r < RECORDS; ++r )
		if ( sRecord[ r ].usBlockType == VRPOOL_FOURTHDOOR )
		{
			const INT32 iShadow = sRecord[ r ].usPartner ? sRecordOfNumber[ sRecord[ r ].usPartner ] : -1;
			if ( iShadow < 0 || sTypeOfRecord[ iShadow ] - VRPOOL_FOURTHDOORSHADOW != sTypeOfRecord[ r ] - VRPOOL_FOURTHDOOR )
			{
				Complain( "pool door %u and its shadow do not stand at the same place in their blocks: run Vengeance/tools/tile_pool_make.py", (UINT32)sRecord[ r ].usNumber );
				break;
			}
		}

	// the door lists: tiles 1, 6, 11 and 16 of a door type open towards 5, 10, 15 and 20, and back
	INT32 iDoor = 0;
	while ( gOpenDoorList[ iDoor ] != -1 )
		++iDoor;
	for ( INT32 r = 0; r < RECORDS; ++r )
	{
		const POOL_RECORD& rec = sRecord[ r ];
		if ( rec.usBlockType != VRPOOL_FOURTHDOOR )
			continue;
		const INT32 iShadow = rec.usPartner ? sRecordOfNumber[ rec.usPartner ] : -1;
		for ( INT32 i = 0; i < 4; ++i, ++iDoor )
		{
			gOpenDoorList[ iDoor ] = (INT16)( sTileOfRecord[ r ] + 5 * i );
			gClosedDoorList[ iDoor ] = (INT16)( sTileOfRecord[ r ] + 5 * i + 4 );
			gOpenDoorShadowList[ iDoor ] = iShadow < 0 ? -2 : (INT16)( sTileOfRecord[ iShadow ] + 5 * i );
			gClosedDoorShadowList[ iDoor ] = iShadow < 0 ? -2 : (INT16)( sTileOfRecord[ iShadow ] + 5 * i + 4 );
		}
	}
	gOpenDoorList[ iDoor ] = gClosedDoorList[ iDoor ] = gOpenDoorShadowList[ iDoor ] = gClosedDoorShadowList[ iDoor ] = -1;
}

INT32 VRTilesetTableSlot( INT32 iTableIndex )
{
	// past 1.13's list: no such type; the reader of the table drops what is not below the number of types
	return( iTableIndex >= 0 && iTableIndex < VR_113_TILE_TYPE_COUNT ? s113Type[ iTableIndex ] : NUMBEROFTILETYPES );
}

void VRTilePoolNameFiles( void )
{
	VRTilePoolInit();
	for ( INT32 iSet = 0; iSet < MAX_TILESETS; ++iSet )
		for ( INT32 r = 0; r < RECORDS; ++r )
			gTilesets[ iSet ].TileSurfaceFilenames[ sTypeOfRecord[ r ] ][ 0 ] = 0;
	for ( INT32 r = 0; r < RECORDS; ++r )
	{
		strncpy( gTilesets[ 0 ].TileSurfaceFilenames[ sTypeOfRecord[ r ] ], sRecord[ r ].szFile, 31 );
		gTilesets[ 0 ].TileSurfaceFilenames[ sTypeOfRecord[ r ] ][ 31 ] = 0;
	}
}

INT32 VRTilePoolFolder( UINT32 uiType, INT32 iTilesetID )
{
	const INT32 r = RecordOf( uiType );
	return( r < 0 ? iTilesetID : sRecord[ r ].ubSet );
}

const char* VRTilePoolFileName( UINT32 uiType, INT32 iTilesetID )
{
	const INT32 r = RecordOf( uiType );
	if ( r >= 0 )
		return( sRecord[ r ].szFile );
	return( uiType < NUMBEROFTILETYPES && iTilesetID >= 0 && iTilesetID < MAX_TILESETS ? gTilesets[ iTilesetID ].TileSurfaceFilenames[ uiType ] : "" );
}

BOOLEAN VRTilePoolKeepsSurface( UINT32 uiType )
{
	return( RecordOf( uiType ) >= 0 && gTileSurfaceArray[ uiType ] != NULL );
}

const char* VRTilePoolShadeName( UINT32 uiType )
{
	static CHAR8 szName[ 24 ];
	const INT32 r = RecordOf( uiType );
	if ( r < 0 )
		return( TileSurfaceFilenames[ uiType ] );
	sprintf( szName, "%s.sti", sPoolName[ r ] );
	return( szName );
}

void SetTilesetOneTerrainValues();	// TileEngine/WorldDat.cpp: what a tileset without a routine of its own gets

void VRTilePoolSetTerrain( void )
{
	if ( !sfTerrainKnown )
	{
		// Each terrain routine writes the terrain of some of 1.13's slots (the textures, the floors, the roads) into
		// their loaded graphics; the others keep what their file's own properties say. Run every routine a pool
		// type's tileset has, read what it gives the pool type's base type, if anything, and put back what the map's
		// own routine had written.
		UINT8 ubHave[ VR_113_TILE_TYPE_COUNT ];
		for ( INT32 n = 0; n < VR_113_TILE_TYPE_COUNT; ++n )
			ubHave[ n ] = gTileSurfaceArray[ s113Type[ n ] ] ? gTileSurfaceArray[ s113Type[ n ] ]->ubTerrainID : 0;
		std::vector<TILESET_CALLBACK> done;
		for ( INT32 r = 0; r < RECORDS; ++r )
		{
			TILESET_CALLBACK Routine = gTilesets[ sRecord[ r ].ubSet ].MovementCostFnc ? gTilesets[ sRecord[ r ].ubSet ].MovementCostFnc : (TILESET_CALLBACK)SetTilesetOneTerrainValues;
			BOOLEAN fDone = FALSE;
			for ( size_t i = 0; i < done.size() && !fDone; ++i )
				fDone = ( done[ i ] == Routine );
			if ( fDone )
				continue;
			done.push_back( Routine );
			for ( INT32 n = 0; n < VR_113_TILE_TYPE_COUNT; ++n )
				if ( gTileSurfaceArray[ s113Type[ n ] ] )
					gTileSurfaceArray[ s113Type[ n ] ]->ubTerrainID = NOT_SET;
			Routine();
			for ( INT32 q = r; q < RECORDS; ++q )
			{
				TILESET_CALLBACK Other = gTilesets[ sRecord[ q ].ubSet ].MovementCostFnc ? gTilesets[ sRecord[ q ].ubSet ].MovementCostFnc : (TILESET_CALLBACK)SetTilesetOneTerrainValues;
				if ( Other == Routine )
					sTerrain[ q ] = gTileSurfaceArray[ sRecord[ q ].usBaseType ] ? gTileSurfaceArray[ sRecord[ q ].usBaseType ]->ubTerrainID : NOT_SET;
			}
		}
		for ( INT32 n = 0; n < VR_113_TILE_TYPE_COUNT; ++n )
			if ( gTileSurfaceArray[ s113Type[ n ] ] )
				gTileSurfaceArray[ s113Type[ n ] ]->ubTerrainID = ubHave[ n ];
		sfTerrainKnown = TRUE;
	}
	for ( INT32 r = 0; r < RECORDS; ++r )
		if ( gTileSurfaceArray[ sTypeOfRecord[ r ] ] && sTerrain[ r ] != NOT_SET )
			gTileSurfaceArray[ sTypeOfRecord[ r ] ]->ubTerrainID = sTerrain[ r ];
}

void VRTilePoolSetValues( UINT16 usType, UINT16 usTile, void* pTileElement )
{
	const INT32 r = RecordOf( usType );
	if ( r < 0 )
		return;
	TILE_ELEMENT* pTile = (TILE_ELEMENT*)pTileElement;
	const POOL_RECORD& rec = sRecord[ r ];

	// as 1.13's two lists of shadow partners do for its own slots
	const INT32 iPartner = rec.usPartner ? sRecordOfNumber[ rec.usPartner ] : -1;
	if ( iPartner >= 0 )
	{
		pTile->sBuddyNum = (INT16)( sTileOfRecord[ iPartner ] + ( usTile - sTileOfRecord[ r ] ) );
		if ( rec.fShadow )
			pTile->uiFlags |= gTileDatabase[ pTile->sBuddyNum ].uiFlags;	// the structure's; its block stands before the shadows'
		else
			pTile->uiFlags |= HAS_SHADOW_BUDDY;
	}

	// what 1.13 gives one slot by name
	if ( rec.usBaseType == FIRSTROAD )
		pTile->uiFlags |= ROAD_TILE;
}

INT32 VRTilePoolFullnessIndex( UINT16 usType, UINT16 usTile )
{
	const INT32 r = RecordOf( usType );
	const UINT16 usBase = r < 0 ? usType : sRecord[ r ].usBaseType;
	return( (INT32)( s113FirstTile[ s113OfType[ usBase ] ] + ( usTile - gTileTypeStartIndex[ usType ] ) ) );
}

INT32 VRTileFrom113( INT32 iTile )
{
	VRTilePoolInit();
	if ( iTile < 0 )
		return( iTile );
	for ( INT32 n = 0; n < VR_113_TILE_TYPE_COUNT; ++n )
		if ( (UINT32)iTile < s113FirstTile[ n + 1 ] )
			return( (INT32)( sFirstTileOfType[ s113Type[ n ] ] + ( (UINT32)iTile - s113FirstTile[ n ] ) ) );
	return( iTile + VR_POOL_TILE_COUNT );
}

extern UINT32 guiMaxTileCacheSize;	// TileEngine/Tile Cache.cpp; its header does not name it

BOOLEAN VRTilePoolCheckDatabase( void )
{
	BOOLEAN fGood = TRUE;
	// the tile cache's numbers lie between the end of the list and NO_TILE: a real tile numbered from TILE_CACHE_START_INDEX up would be taken for a cached one (the crash on erasing a shown path, 16 December 2026, when that line was still 1.13's 36000)
	if ( giNumberOfTiles > TILE_CACHE_START_INDEX )
	{
		Complain( "the list holds %d tiles; tile numbers from %d up are the tile cache's (TILE_CACHE_START_INDEX) and from %d up are not tiles to the game (NO_TILE): the pool and NUM_P_ITEMS together are too large", (INT32)giNumberOfTiles, (INT32)TILE_CACHE_START_INDEX, (INT32)NO_TILE );
		fGood = FALSE;
	}
	if ( TILE_CACHE_START_INDEX + guiMaxTileCacheSize > NO_TILE )
	{
		Complain( "the tile cache's %d numbers from %d run into NO_TILE (%d)", (INT32)guiMaxTileCacheSize, (INT32)TILE_CACHE_START_INDEX, (INT32)NO_TILE );
		fGood = FALSE;
	}
	// a few of 1.13's fixed tiles, before, between and after the blocks
	static const struct { UINT16 usType; UINT32 uiTile; const char* szName; } check[] =
	{
		{ FIRSTTEXTURE, FIRSTTEXTURE1, "FIRSTTEXTURE1" }, { DEEPWATERTEXTURE, DEEPWATERTEXTURE1, "DEEPWATERTEXTURE1" },
		{ FIRSTWALL, FIRSTWALL1, "FIRSTWALL1" }, { FOURTHWALL, FOURTHWALL1, "FOURTHWALL1" },
		{ FOURTHDOORSHADOW, FOURTHDOORSH1, "FOURTHDOORSH1" }, { FIRSTROAD, FIRSTROAD1, "FIRSTROAD1" },
		{ FIRSTSWITCHES, FIRSTSWITCHES1, "FIRSTSWITCHES1" }, { GUNS, GUN1, "GUN1" },
		{ FIRSTPOINTERS, FIRSTPOINTERS1, "FIRSTPOINTERS1" }, { WIREFRAMES, WIREFRAMES1, "WIREFRAMES1" },
	};
	for ( size_t i = 0; i < sizeof( check ) / sizeof( check[ 0 ] ); ++i )
		if ( gTileSurfaceArray[ check[ i ].usType ] && gTileTypeStartIndex[ check[ i ].usType ] != check[ i ].uiTile )
		{
			Complain( "tileset %d: %s should be tile %u and is %u: the table of tiles is out of step with 1.13's fixed tile numbers", (INT32)giCurrentTilesetID, check[ i ].szName, check[ i ].uiTile, (UINT32)gTileTypeStartIndex[ check[ i ].usType ] );
			fGood = FALSE;
		}
	for ( INT32 r = 0; r < RECORDS; ++r )
		if ( !gTileSurfaceArray[ sTypeOfRecord[ r ] ] || gTileTypeStartIndex[ sTypeOfRecord[ r ] ] != sTileOfRecord[ r ] )
		{
			Complain( "tileset %d: pool type %u (TILESETS\\%d\\%s) %s", (INT32)giCurrentTilesetID, (UINT32)sRecord[ r ].usNumber, (INT32)sRecord[ r ].ubSet, sRecord[ r ].szFile,
					  gTileSurfaceArray[ sTypeOfRecord[ r ] ] ? "does not start at its tile" : "is not loaded" );
			fGood = FALSE;
			break;
		}
	return( fGood );
}

// ---- map files

static std::vector<UINT16>	sSaveNumbers;
static const UINT8*			spLoadNumbers = NULL;
static UINT32				suiLoadNumbersLeft = 0;

void VRTilePoolMapSaveBegin( void )
{
	VRTilePoolInit();
	sSaveNumbers.clear();
}

UINT8 VRTileTypeToMapFile( UINT32 uiType )
{
	const INT32 r = RecordOf( uiType );
	if ( r >= 0 )
	{
		sSaveNumbers.push_back( sRecord[ r ].usNumber );
		return( MAP_FILE_POOL_TYPE );
	}
	return( uiType < NUMBEROFTILETYPES ? s113OfType[ uiType ] : (UINT8)uiType );
}

void VRTilePoolMapSaveEnd( UINT32 hFile )
{
	if ( sSaveNumbers.empty() )
		return;		// no pool tile on the map: the file is what 1.13 writes
	UINT32 uiWritten = 0;
	const UINT32 uiCount = (UINT32)sSaveNumbers.size();
	FileWrite( hFile, &sSaveNumbers[ 0 ], uiCount * sizeof( UINT16 ), &uiWritten );
	FileWrite( hFile, &uiCount, sizeof( UINT32 ), &uiWritten );
	FileWrite( hFile, MAP_FILE_MARK, sizeof( MAP_FILE_MARK ), &uiWritten );
	sSaveNumbers.clear();
}

void VRTilePoolMapLoadBegin( const void* pFile, UINT32 uiSize )
{
	VRTilePoolInit();
	spLoadNumbers = NULL;
	suiLoadNumbersLeft = 0;
	const UINT8* pEnd = (const UINT8*)pFile + uiSize;
	if ( uiSize < sizeof( MAP_FILE_MARK ) + sizeof( UINT32 ) || memcmp( pEnd - sizeof( MAP_FILE_MARK ), MAP_FILE_MARK, sizeof( MAP_FILE_MARK ) ) != 0 )
		return;
	UINT32 uiCount = 0;
	memcpy( &uiCount, pEnd - sizeof( MAP_FILE_MARK ) - sizeof( UINT32 ), sizeof( UINT32 ) );
	if ( (UINT64)uiCount * sizeof( UINT16 ) + sizeof( MAP_FILE_MARK ) + sizeof( UINT32 ) > uiSize )
		return;
	spLoadNumbers = pEnd - sizeof( MAP_FILE_MARK ) - sizeof( UINT32 ) - uiCount * sizeof( UINT16 );
	suiLoadNumbersLeft = uiCount;
}

UINT32 VRTileTypeFromMapFile( UINT8 ubFileType )
{
	if ( ubFileType == MAP_FILE_POOL_TYPE )
	{
		if ( suiLoadNumbersLeft )
		{
			UINT16 usNumber = 0;
			memcpy( &usNumber, spLoadNumbers, sizeof( UINT16 ) );
			spLoadNumbers += sizeof( UINT16 );
			--suiLoadNumbersLeft;
			if ( usNumber <= VR_POOL_HIGHEST_NUMBER && sRecordOfNumber[ usNumber ] >= 0 )
				return( sTypeOfRecord[ sRecordOfNumber[ usNumber ] ] );
			Complain( "a map names pool type %u, which the pool does not hold (any more); a ground tile is put there", (UINT32)usNumber );
		}
		else
			Complain( "a map holds a pool tile and no pool number for it at its end; a ground tile is put there" );
		return( FIRSTTEXTURE );
	}
	return( ubFileType < VR_113_TILE_TYPE_COUNT ? s113Type[ ubFileType ] : ubFileType );
}

// ---- saved games

UINT16 VRTileTypeToSave( UINT32 uiType )
{
	const INT32 r = RecordOf( uiType );
	if ( r >= 0 )
		return( (UINT16)( SAVE_FIRST_POOL + sRecord[ r ].usNumber ) );
	return( uiType < NUMBEROFTILETYPES ? s113OfType[ uiType ] : (UINT16)uiType );
}

UINT32 VRTileTypeFromSave( UINT16 usSaved )
{
	if ( usSaved >= SAVE_FIRST_POOL )
	{
		const UINT32 uiNumber = usSaved - SAVE_FIRST_POOL;
		if ( uiNumber <= VR_POOL_HIGHEST_NUMBER && sRecordOfNumber[ uiNumber ] >= 0 )
			return( sTypeOfRecord[ sRecordOfNumber[ uiNumber ] ] );
		Complain( "a saved game names pool type %u, which the pool does not hold (any more)", uiNumber );
		return( FIRSTTEXTURE );
	}
	return( usSaved < VR_113_TILE_TYPE_COUNT ? s113Type[ usSaved ] : usSaved );
}

// ---- what a pool type is

BOOLEAN VRTilePoolIsPoolType( UINT32 uiType )
{
	return( RecordOf( uiType ) >= 0 );
}

BOOLEAN VRTilePoolIsShadow( UINT32 uiType )
{
	const INT32 r = RecordOf( uiType );
	return( r >= 0 && sRecord[ r ].fShadow );
}

INT32 VRTilePoolBaseType( UINT32 uiType )
{
	const INT32 r = RecordOf( uiType );
	return( r < 0 ? (INT32)uiType : sRecord[ r ].usBaseType );
}

INT32 VRTilePoolRoadPieces( UINT32 uiType )
{
	if ( uiType == FIRSTROAD )
		return( ROADPIECES );
	const INT32 r = RecordOf( uiType );
	if ( r < 0 || !sRecord[ r ].usRoad || sRecordOfNumber[ sRecord[ r ].usRoad ] < 0 )
		return( -1 );
	return( sTypeOfRecord[ sRecordOfNumber[ sRecord[ r ].usRoad ] ] );
}

INT32 VRTilePoolCount( void )
{
	return( RECORDS );
}

INT32 VRTilePoolTypeAt( INT32 iIndex )
{
	return( iIndex >= 0 && iIndex < RECORDS ? sTypeOfRecord[ iIndex ] : -1 );
}

BOOLEAN VRTilePoolDescribe( UINT32 uiType, INT32* piNumber, INT32* piTileset, const char** pszFile )
{
	const INT32 r = RecordOf( uiType );
	if ( r < 0 )
		return( FALSE );
	if ( piNumber )
		*piNumber = sRecord[ r ].usNumber;
	if ( piTileset )
		*piTileset = sRecord[ r ].ubSet;
	if ( pszFile )
		*pszFile = sRecord[ r ].szFile;
	return( TRUE );
}

INT32 VRTilePoolTypeByFile( INT32 iTilesetID, const char* szFile )
{
	INT32 iBest = -1, iBestRank = 3;
	for ( INT32 r = 0; r < RECORDS && iBestRank > 0; ++r )
	{
		if ( sRecord[ r ].fShadow || _stricmp( sRecord[ r ].szFile, szFile ) != 0 )
			continue;
		const INT32 iRank = sRecord[ r ].ubSet == iTilesetID ? 0 : sRecord[ r ].ubSet == 0 ? 1 : 2;
		if ( iRank < iBestRank )
		{
			iBest = sTypeOfRecord[ r ];
			iBestRank = iRank;
		}
	}
	return( iBest );
}

BOOLEAN VRTilePoolOwnSlotHasName( UINT32 uiType )
{
	static INT32 siSet = -1;
	static UINT8 sfOwn[ VR_POOL_TYPE_COUNT + 1 ];
	const INT32 r = RecordOf( uiType );
	if ( r < 0 || giCurrentTilesetID < 0 || giCurrentTilesetID >= MAX_TILESETS )
		return( FALSE );
	if ( siSet != giCurrentTilesetID )
	{
		siSet = giCurrentTilesetID;
		for ( INT32 q = 0; q < RECORDS; ++q )
		{
			sfOwn[ q ] = FALSE;
			for ( INT32 n = 0; n < VR_113_TILE_TYPE_COUNT && !sfOwn[ q ]; ++n )
			{
				const char* szOwn = gTilesets[ siSet ].TileSurfaceFilenames[ s113Type[ n ] ];
				if ( !szOwn[ 0 ] )
					szOwn = gTilesets[ 0 ].TileSurfaceFilenames[ s113Type[ n ] ];
				sfOwn[ q ] = ( _stricmp( szOwn, sRecord[ q ].szFile ) == 0 );
			}
		}
	}
	return( sfOwn[ r ] );
}

// ---- for tests (VRTest.h: the step commontiles)

static const char* SlotWords( INT32 iType )
{
	return( iType >= 0 && iType < giNumberOfTileTypes && gTileSurfaceName[ iType ] ? gTileSurfaceName[ iType ] : "none" );
}

// What stands on the tile, as the game holds it.
static void WriteTile( INT32 sGridNo, const char* szLabel, VRTilePoolLog Log )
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
		Log( "COMMONTILES   %s: tile %d holds %s/%u (type %u of the list, file %s from tileset %d), structure data %s, flags %08X, shadow partner in %s",
			 szLabel, sGridNo, SlotWords( (INT32)uiType ), (UINT32)usSub, uiType, TileSurfaceFilenames[ uiType ], VRTilePoolFolder( uiType, giCurrentTilesetID ),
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

void VRTilePoolTest( UINT16 usProfile, BOOLEAN fKeep, VRTilePoolLog Log )
{
	static const char* const files[] = { "sandbag.sti", "spot_1.sti" };

	Log( "COMMONTILES tileset %d (%S); the list has %d tiles in %d types, %d of them pool types; the table of tiles %s",
		 (INT32)giCurrentTilesetID, gTilesets[ giCurrentTilesetID ].zName, (INT32)gTileDatabaseSize, (INT32)giNumberOfTileTypes, RECORDS,
		 VRTilePoolCheckDatabase() ? "agrees with 1.13's fixed tile numbers" : "DOES NOT AGREE with 1.13's fixed tile numbers (vr_tilepool.log)" );

	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)usProfile, FALSE );
	if ( !pSoldier )
		Log( "COMMONTILES profile %d is not in the sector: nothing is built", (INT32)usProfile );

	INT32 iPlace = 0;
	for ( size_t f = 0; f < sizeof( files ) / sizeof( files[ 0 ] ); ++f )
	{
		const char* szFile = files[ f ];

		// where the map's own tileset has the file, the base tileset's row counted for the slots it leaves empty
		INT32 iOwn = -1;
		for ( INT32 n = 0; n < VR_113_TILE_TYPE_COUNT && iOwn < 0; ++n )
		{
			const INT32 iType = s113Type[ n ];
			const char* szRow = gTilesets[ giCurrentTilesetID ].TileSurfaceFilenames[ iType ][ 0 ] ? gTilesets[ giCurrentTilesetID ].TileSurfaceFilenames[ iType ] : gTilesets[ 0 ].TileSurfaceFilenames[ iType ];
			if ( _stricmp( szRow, szFile ) == 0 )
				iOwn = iType;
		}
		const INT32 iFound = GetTileSetTindexToTileSetName( giCurrentTilesetID, szFile );
		INT32 iNumber = 0, iFrom = giCurrentTilesetID;
		const BOOLEAN fPool = iFound >= 0 && VRTilePoolDescribe( (UINT32)iFound, &iNumber, &iFrom, NULL );
		Log( "COMMONTILES %s: the tileset's own slots have it in %s; the game's search by file name finds it in %s (type %d, %s), loaded with %u pictures",
			 szFile, SlotWords( iOwn ), SlotWords( iFound ), iFound, fPool ? "a pool type" : "one of the map's own slots",
			 iFound >= 0 && gTileSurfaceArray[ iFound ] && gTileSurfaceArray[ iFound ]->vo ? (UINT32)gTileSurfaceArray[ iFound ]->vo->usNumberOfObjects : 0 );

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

		// a free tile near him: nothing standing on it, nobody on it, and dry (the game builds nothing in water)
		INT32 sTile = NOWHERE;
		for ( ; iPlace < 400 && sTile == NOWHERE; ++iPlace )
		{
			// his own row first, so that a picture of the screen shows what was built
			const INT32 sTry = pSoldier->sGridNo + 3 + ( iPlace % 20 ) * 2 + ( ( iPlace / 20 + 10 ) % 20 - 10 ) * 2 * WORLD_COLS;
			if ( TileIsOutOfBounds( sTry ) || !GridNoOnVisibleWorldTile( sTry ) || gpWorldLevelData[ sTry ].pStructureHead || gpWorldLevelData[ sTry ].pStructHead
				 || WhoIsThere2( sTry, 0 ) != NOBODY || gubWorldMovementCosts[ sTry ][ EAST ][ 0 ] >= TRAVELCOST_BLOCKED || TERRAIN_IS_WATER( GetTerrainType( sTry ) ) )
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

BOOLEAN VRGridNoIndoorsForShadows( INT32 iMapIndex )
{
	if ( gfBasement || gfCaves )
		return( TRUE );

	if ( iMapIndex < 0 || iMapIndex >= WORLD_MAX )
		return( FALSE );

	for ( LEVELNODE* pRoof = gpWorldLevelData[ iMapIndex ].pRoofHead; pRoof; pRoof = pRoof->pNext )
	{
		if ( pRoof->usIndex != NO_TILE )
			return( TRUE );
	}
	return( FALSE );
}
