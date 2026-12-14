#include "VRMapBatch.h"
#include "sgp.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <set>
#include <string>
#include <windows.h>
#include "worlddef.h"
#include "Map Edgepoints.h"
#include "Map Information.h"
#include "Soldier Control.h"
#include "Overhead Types.h"
#include "PATHAI.H"
#include "Animation Control.h"
#include "Isometric Utils.h"
#include "Soldier Init List.h"
#include "VRTankPlaces.h"
#include <map>
#include <vector>
#include "tiledef.h"
#include "worldman.h"
#include "Structure Internals.h"
#include "Shade Table Util.h"
#include "VRTilePool.h"
#include "Render Fun.h"
#include "WorldDat.h"

#define BATCH_LOG			"vr_map_batch.log"
#define EDGEPOINTS_LOG		"vr_edgepoints.log"
#define TANKPLACES_LOG		"vr_tankplaces.log"
#define TILEDUMP_LOG		"vr_tiledump.log"
#define TILEDUMP_PLACE		"vr_tiledump_place.txt"	// one map into which pool tiles are put; it is saved under another name and read back
#define TILEDUMP_DETAIL		"vr_tiledump_detail.txt"	// maps whose every tile is also written out in words, a file name a line
#define EDGEPOINTS_MAPS		"vr_edgepoints_maps.txt"	// the maps the edge point switches load, a file name a line; the saving one loads no other
#define TANKPLACES_MAPS	"vr_tankplaces_maps.txt"	// the maps the saving run writes places into, and how many each is to have
#define TANKPLACES_TOTAL	2	// a map's tank places, the mappers' own counted, where the list does not say
#define TANKPLACES_SPARE	2	// places the finding run shows besides the chosen ones
#define LEAST_FREE_MEGABYTES	700		// a run with less free address space than this ends and is started again

BOOLEAN VRMapBatchSavesEveryMap( void )
{
	return( strcmp( gzCommandLine, "-VRRESAVEALL" ) == 0 );
}

BOOLEAN VRMapBatchChecksEdgepoints( void )
{
	return( strcmp( gzCommandLine, "-VREDGEPOINTS" ) == 0 );
}

BOOLEAN VRMapBatchSavesEdgepoints( void )
{
	return( strcmp( gzCommandLine, "-VREDGEPOINTSSAVE" ) == 0 );
}

BOOLEAN VRMapBatchFindsTankPlaces( void )
{
	return( strcmp( gzCommandLine, "-VRTANKPLACES" ) == 0 );
}

BOOLEAN VRMapBatchWritesTankPlaces( void )
{
	return( strcmp( gzCommandLine, "-VRTANKPLACESSAVE" ) == 0 );
}

BOOLEAN VRMapBatchDumpsTiles( void )
{
	return( strcmp( gzCommandLine, "-VRTILEDUMP" ) == 0 );
}

BOOLEAN VRMapBatchRuns( void )
{
	return( VRMapBatchSavesEveryMap() || VRMapBatchChecksEdgepoints() || VRMapBatchSavesEdgepoints() || VRMapBatchFindsTankPlaces() || VRMapBatchWritesTankPlaces() || VRMapBatchDumpsTiles() );
}

BOOLEAN VRMapBatchSaves( void )
{
	return( strcmp( gzCommandLine, "-DOMAPSCNV" ) == 0 || VRMapBatchSavesEveryMap() || VRMapBatchWritesTankPlaces() || VRMapBatchSavesEdgepoints() );
}

BOOLEAN VRMapBatchLoadsAsEditor( void )
{
	// the finding run reads the maps as the saving run does, so that both see the same placements
	return( VRMapBatchSaves() || VRMapBatchFindsTankPlaces() || VRMapBatchDumpsTiles() );
}

// Megabytes of address space this process can still take.
static UINT32 FreeMegabytes( void )
{
	MEMORYSTATUSEX status;
	status.dwLength = sizeof( status );
	if ( !GlobalMemoryStatusEx( &status ) )
		return( 0xFFFFFFFF );
	return( (UINT32)( status.ullAvailVirtual / ( 1024 * 1024 ) ) );
}

static std::string Upper( const char* sz )
{
	std::string s( sz ? sz : "" );
	for ( size_t i = 0; i < s.size(); ++i )
		s[i] = (char)toupper( (unsigned char)s[i] );
	return( s );
}

static void Log( const char* szFileName, FLOAT dMajorMapVersion, UINT8 ubMinorMapVersion, const char* szWhat )
{
	FILE* pLog = fopen( BATCH_LOG, "a" );
	if ( pLog )
	{
		fprintf( pLog, "%s\t%.2f\t%d\t%s\t%u\n", szFileName ? szFileName : "", dMajorMapVersion, (int)ubMinorMapVersion,
				 szWhat, FreeMegabytes() );
		fclose( pLog );
	}
}

// the list of maps for the edge point switches: a map file name a line, # begins a comment; read once
static BOOLEAN EdgepointsList( std::set<std::string>& list )
{
	static std::set<std::string> read;
	static BOOLEAN fRead = FALSE, fFound = FALSE;
	if ( !fRead )
	{
		fRead = TRUE;
		FILE* pList = fopen( EDGEPOINTS_MAPS, "r" );
		if ( pList )
		{
			fFound = TRUE;
			char line[ 256 ];
			while ( fgets( line, sizeof( line ), pList ) )
			{
				char* hash = strchr( line, '#' );
				if ( hash )
					*hash = 0;
				char name[ 128 ];
				if ( sscanf( line, "%127s", name ) == 1 )
					read.insert( Upper( name ) );
			}
			fclose( pList );
		}
	}
	list = read;
	return( fFound );
}

BOOLEAN VRMapBatchSkipsThisMap( const char* szFileName )
{
	static std::set<std::string> done;
	static BOOLEAN fLogRead = FALSE;
	static BOOLEAN fEnding = FALSE;

	if ( !VRMapBatchRuns() )
		return( FALSE );

	if ( !fLogRead )
	{
		fLogRead = TRUE;
		FILE* pLog = fopen( BATCH_LOG, "r" );
		if ( pLog )
		{
			char line[512];
			while ( fgets( line, sizeof( line ), pLog ) )
			{
				char* tab = strchr( line, 9 );
				if ( tab && ( strstr( tab, "\tsaved\t" ) || strstr( tab, "\tloaded\t" ) ) )
				{
					*tab = 0;
					done.insert( Upper( line ) );
				}
			}
			fclose( pLog );
		}
	}

	if ( fEnding || done.count( Upper( szFileName ) ) )
		return( TRUE );

	if ( VRMapBatchChecksEdgepoints() || VRMapBatchSavesEdgepoints() )
	{
		// with a list only its maps are loaded; the saving switch loads nothing without one
		std::set<std::string> list;
		const BOOLEAN fList = EdgepointsList( list );
		if ( fList ? !list.count( Upper( szFileName ) ) : VRMapBatchSavesEdgepoints() )
			return( TRUE );
	}

	if ( FreeMegabytes() < LEAST_FREE_MEGABYTES )
	{
		// the next start goes on with this map
		fEnding = TRUE;
		Log( szFileName, 0.0f, 0, "RESTART" );
		gfProgramIsRunning = FALSE;
		return( TRUE );
	}

	return( FALSE );
}

// One side's edge points that a walker starting at that side's entry point (the map's centre if the side has none)
// cannot reach. The editor makes the edge points by spreading out from the entry points, so a point it cannot reach
// was left by an older state of the map, or the entry point has moved: a soldier or vehicle put there by an arriving
// group has no way into the map.
static void CheckOneSide( FILE* pLog, const char* szFileName, const char* szSide, INT32 sEntry, const INT32* psPoints, UINT16 usCount )
{
	if ( usCount == 0 )
	{
		fprintf( pLog, "%s\t%s\tentry %d\t0 points\n", szFileName, szSide, sEntry );
		return;
	}

	const BOOLEAN fCentre = TileIsOutOfBounds( sEntry );
	const INT32 sFrom = fCentre ? gMapInformation.sCenterGridNo : sEntry;
	if ( TileIsOutOfBounds( sFrom ) )
	{
		fprintf( pLog, "%s\t%s\tno entry point and no centre\t%u points not checked\n", szFileName, szSide, (UINT32)usCount );
		return;
	}

	for ( INT32 i = 0; i < WORLD_MAX; ++i )
		gpWorldLevelData[ i ].uiFlags &= ~MAPELEMENT_REACHABLE;

	const INT16 sSaveAPBudget = gubNPCAPBudget;
	const UINT8 ubSaveDistLimit = gubNPCDistLimit;
	gubNPCAPBudget = 0;
	gubNPCDistLimit = 0;
	SOLDIERTYPE walker;
	walker.bTeam = ENEMY_TEAM;
	walker.pathing.bLevel = 0;
	walker.sGridNo = sFrom;
	FindBestPath( &walker, GRIDSIZE, 0, WALKING, COPYREACHABLE, PATH_THROUGH_PEOPLE );
	gubNPCAPBudget = sSaveAPBudget;
	gubNPCDistLimit = ubSaveDistLimit;

	std::string cut;
	UINT32 uiCut = 0;
	for ( UINT16 i = 0; i < usCount; ++i )
	{
		const INT32 sPoint = psPoints[ i ];
		if ( !TileIsOutOfBounds( sPoint ) && ( gpWorldLevelData[ sPoint ].uiFlags & MAPELEMENT_REACHABLE ) )
			continue;
		++uiCut;
		char sz[ 32 ];
		sprintf( sz, " %d", sPoint );
		cut += sz;
	}
	const std::string list = cut.empty() ? std::string() : std::string( ":" ) + cut;
	fprintf( pLog, "%s\t%s\tentry %d%s\t%u points\t%u cut off%s\n", szFileName, szSide, sFrom, fCentre ? " (centre)" : "", (UINT32)usCount, uiCut,
		list.c_str() );
}

static void CheckEdgepoints( const char* szFileName )
{
	FILE* pLog = fopen( EDGEPOINTS_LOG, "a" );
	if ( !pLog )
		return;
	CheckOneSide( pLog, szFileName, "north", gMapInformation.sNorthGridNo, gps1stNorthEdgepointArray, gus1stNorthEdgepointArraySize );
	CheckOneSide( pLog, szFileName, "east", gMapInformation.sEastGridNo, gps1stEastEdgepointArray, gus1stEastEdgepointArraySize );
	CheckOneSide( pLog, szFileName, "south", gMapInformation.sSouthGridNo, gps1stSouthEdgepointArray, gus1stSouthEdgepointArraySize );
	CheckOneSide( pLog, szFileName, "west", gMapInformation.sWestGridNo, gps1stWestEdgepointArray, gus1stWestEdgepointArraySize );
	fclose( pLog );
}

// the list of maps for the tank places: "<map file> <tank places it is to have>" a line, # begins a comment; read once
static BOOLEAN TankPlacesList( std::map<std::string, int>& list )
{
	static std::map<std::string, int> read;
	static BOOLEAN fRead = FALSE, fFound = FALSE;
	if ( !fRead )
	{
		fRead = TRUE;
		FILE* pList = fopen( TANKPLACES_MAPS, "r" );
		if ( pList )
		{
			fFound = TRUE;
			char line[ 256 ];
			while ( fgets( line, sizeof( line ), pList ) )
			{
				char* hash = strchr( line, '#' );
				if ( hash )
					*hash = 0;
				char name[ 128 ];
				int iTotal = 0;
				if ( sscanf( line, "%127s %d", name, &iTotal ) == 2 && iTotal >= 0 )
					read[ Upper( name ) ] = iTotal;
			}
			fclose( pList );
		}
	}
	list = read;
	return( fFound );
}

static std::string GridList( const INT32* ps, const UINT8* pub, UINT8 ubCount )
{
	std::string out;
	for ( UINT8 i = 0; i < ubCount; ++i )
	{
		char sz[ 32 ];
		if ( pub )
			sprintf( sz, "%s%d/%d", i ? " " : "", ps[ i ], (int)pub[ i ] );
		else
			sprintf( sz, "%s%d", i ? " " : "", ps[ i ] );
		out += sz;
	}
	return( out );
}

// The tank places of one map (VRTankPlaces.h). The finding run writes what it would add and spare places; the saving
// run adds them, but only to the maps in the list. Returns whether the map is to be saved.
static BOOLEAN TankPlaces( const char* szFileName )
{
	FILE* pLog = fopen( TANKPLACES_LOG, "a" );
	if ( !pLog )
		return( FALSE );

	const std::string name = Upper( szFileName );
	const size_t b = name.find( "_B" );
	if ( b != std::string::npos && b + 2 < name.size() && isdigit( (unsigned char)name[ b + 2 ] ) )
	{
		fprintf( pLog, "%s\tunderground\n", szFileName );
		fclose( pLog );
		return( FALSE );
	}

	std::map<std::string, int> list;
	const BOOLEAN fList = TankPlacesList( list );
	int iTotal = TANKPLACES_TOTAL;
	if ( fList || VRMapBatchWritesTankPlaces() )
	{
		std::map<std::string, int>::const_iterator it = list.find( name );
		iTotal = it == list.end() ? -1 : it->second;
	}

	// what the map has: the garrison's placements, the mappers' tank places
	std::vector<INT32> enemies, tanks;
	for ( SOLDIERINITNODE* curr = gSoldierInitHead; curr; curr = curr->next )
	{
		if ( !curr->pBasicPlacement || curr->pBasicPlacement->bTeam != ENEMY_TEAM )
			continue;
		( VRIsTankPlace( curr ) ? tanks : enemies ).push_back( curr->pBasicPlacement->usStartingGridNo );
	}
	const std::string enemyList = GridList( enemies.empty() ? NULL : &enemies[ 0 ], NULL, (UINT8)min( enemies.size(), (size_t)255 ) );
	const std::string tankList = GridList( tanks.empty() ? NULL : &tanks[ 0 ], NULL, (UINT8)min( tanks.size(), (size_t)255 ) );
	char entries[ 128 ];
	sprintf( entries, "%d %d %d %d %d %d", gMapInformation.sNorthGridNo, gMapInformation.sEastGridNo, gMapInformation.sSouthGridNo,
		gMapInformation.sWestGridNo, gMapInformation.sCenterGridNo, gMapInformation.sIsolatedGridNo );

	INT32 sPlaces[ VR_TANK_PLACES_MAX ];
	UINT8 ubDirections[ VR_TANK_PLACES_MAX ];
	UINT8 ubChosen = 0, ubFound = 0;
	const char* szWhat = "";
	BOOLEAN fSave = FALSE;
	if ( enemies.empty() )
		szWhat = "no enemy placements";
	else if ( iTotal < 0 )
		szWhat = "not in the list";
	else if ( VRMapBatchWritesTankPlaces() )
	{
		ubFound = ubChosen = VRAddTankPlacesToMap( (UINT8)min( iTotal, VR_TANK_PLACES_MAX ), sPlaces, ubDirections );
		szWhat = "added";
		fSave = ubChosen > 0;
	}
	else
	{
		const int iNeed = max( 0, iTotal - (int)tanks.size() );
		ubFound = VRFindTankPlaces( (UINT8)min( iNeed + TANKPLACES_SPARE, VR_TANK_PLACES_MAX ), sPlaces, ubDirections );
		ubChosen = (UINT8)min( (int)ubFound, iNeed );
		szWhat = "would add";
	}

	fprintf( pLog, "%s\t%s %u\ttotal %d\tenemies %u\tmapper tanks %u\tchosen:%s%s\tspare:%s%s\tmapper:%s%s\tenemy:%s%s\tentries:%s\n",
		szFileName, szWhat, (UINT32)ubChosen, iTotal, (UINT32)enemies.size(), (UINT32)tanks.size(),
		ubChosen ? " " : "", GridList( sPlaces, ubDirections, ubChosen ).c_str(),
		ubFound > ubChosen ? " " : "", GridList( sPlaces + ubChosen, ubDirections + ubChosen, ubFound - ubChosen ).c_str(),
		tankList.empty() ? "" : " ", tankList.c_str(), enemyList.empty() ? "" : " ", enemyList.c_str(), entries );
	fclose( pLog );
	return( fSave );
}

// ---- -VRTILEDUMP: what a loaded map draws and holds, in a form that does not depend on the numbers of the tile list
//
// A tile is written as the name of its slot in the list, its place in that slot, the file the slot was loaded from
// and the picture's own properties, never as its number: a build that adds slots to the list gives the tiles behind
// them other numbers, and the same map must still come out the same.

struct TileHash
{
	UINT64 h;
	TileHash() : h( 14695981039346656037ULL ) {}
	void Bytes( const void* p, size_t n )
	{
		const unsigned char* b = (const unsigned char*)p;
		for ( size_t i = 0; i < n; ++i )
		{
			h ^= b[i];
			h *= 1099511628211ULL;
		}
	}
	void Number( INT64 v ) { Bytes( &v, sizeof( v ) ); }
	void Text( const char* sz ) { Bytes( sz, strlen( sz ) + 1 ); }
};

// One tile of the list in words: "SLOT/place file picture flags type terrain wall full [structure data]".
static std::string TileWords( UINT16 usIndex, BOOLEAN fWithBuddy )
{
	char line[512];
	if ( usIndex >= giNumberOfTiles )
	{
		sprintf( line, "(no tile %u)", (UINT32)( usIndex == NO_TILE ? 0 : 1 ) );
		return( line );
	}

	UINT32 uiType = 0;
	UINT16 usSub = 0;
	if ( !GetTileType( usIndex, &uiType ) || uiType >= (UINT32)giNumberOfTileTypes )
		return( "(tile of no slot)" );
	GetTypeSubIndexFromTileIndex( uiType, usIndex, &usSub );

	const TILE_ELEMENT* pTile = &gTileDatabase[ usIndex ];
	std::string file = Upper( TileSurfaceFilenames[ uiType ] );
	sprintf( line, "%s/%u %s pic%u flags%08X type%u terrain%u wall%u full%u tiles%u", gTileSurfaceName[ uiType ], (UINT32)usSub,
			 file.c_str(), (UINT32)pTile->usRegionIndex, (UINT32)pTile->uiFlags, (UINT32)VRTileTypeToSave( pTile->fType ), (UINT32)pTile->ubTerrainID,
			 (UINT32)pTile->usWallOrientation, (UINT32)pTile->ubFullTile, (UINT32)pTile->ubNumberOfTiles );
	std::string words( line );

	if ( pTile->pDBStructureRef && pTile->pDBStructureRef->pDBStructure )
	{
		const DB_STRUCTURE* pDB = pTile->pDBStructureRef->pDBStructure;
		TileHash shape;
		shape.Bytes( pDB, sizeof( DB_STRUCTURE ) );
		for ( UINT8 i = 0; i < pDB->ubNumberOfTiles; ++i )
			if ( pTile->pDBStructureRef->ppTile && pTile->pDBStructureRef->ppTile[ i ] )
				shape.Bytes( pTile->pDBStructureRef->ppTile[ i ], sizeof( DB_STRUCTURE_TILE ) );
		sprintf( line, " [structure flags%08X hp%u armour%u tiles%u data%016llX]", (UINT32)pDB->fFlags, (UINT32)pDB->ubHitPoints,
				 (UINT32)pDB->ubArmour, (UINT32)pDB->ubNumberOfTiles, shape.h );
		words += line;
	}

	if ( fWithBuddy && pTile->sBuddyNum != -1 )
		words += " buddy{" + TileWords( (UINT16)pTile->sBuddyNum, FALSE ) + "}";

	return( words );
}

static BOOLEAN DetailWanted( const char* szFileName )
{
	FILE* pList = fopen( TILEDUMP_DETAIL, "r" );
	if ( !pList )
		return( FALSE );
	BOOLEAN fWanted = FALSE;
	char line[256];
	while ( !fWanted && fgets( line, sizeof( line ), pList ) )
	{
		size_t n = strlen( line );
		while ( n && ( line[n - 1] == '\n' || line[n - 1] == '\r' || line[n - 1] == ' ' ) )
			line[--n] = 0;
		fWanted = ( n && Upper( line ) == Upper( szFileName ) );
	}
	fclose( pList );
	return( fWanted );
}

// A line for the map in vr_tiledump.log: the tileset, and for each of the six tile layers the number of tiles and a
// fingerprint of them; then the structures standing in the map, the ground under every tile and the cost of every
// step. Items lying in the map and the people in it are no tiles and are left out.
static void TileDump( const char* szFileName, BOOLEAN fDetail )
{
	static const char* const kLayer[6] = { "land", "object", "struct", "shadow", "roof", "onroof" };
	std::map<UINT16, std::string> words;		// a tile's words, made once
	TileHash layerHash[6];
	UINT32 uiLayerCount[6] = { 0, 0, 0, 0, 0, 0 };
	TileHash structures, ground, steps;
	UINT32 uiStructures = 0;

	FILE* pDetail = NULL;
	if ( fDetail || DetailWanted( szFileName ) )
	{
		std::string name = std::string( "vr_tiledump_" ) + szFileName + ".txt";
		pDetail = fopen( name.c_str(), "w" );
	}

	for ( INT32 sGridNo = 0; sGridNo < WORLD_MAX; ++sGridNo )
	{
		const MAP_ELEMENT* pMap = &gpWorldLevelData[ sGridNo ];
		LEVELNODE* const heads[6] = { pMap->pLandHead, pMap->pObjectHead, pMap->pStructHead, pMap->pShadowHead, pMap->pRoofHead, pMap->pOnRoofHead };
		for ( INT32 layer = 0; layer < 6; ++layer )
		{
			for ( LEVELNODE* pNode = heads[ layer ]; pNode; pNode = pNode->pNext )
			{
				if ( pNode->uiFlags & ( LEVELNODE_ITEM | LEVELNODE_SOLDIER | LEVELNODE_ROTTINGCORPSE | LEVELNODE_PHYSICSOBJECT ) )
					continue;
				std::map<UINT16, std::string>::iterator it = words.find( pNode->usIndex );
				if ( it == words.end() )
					it = words.insert( std::make_pair( pNode->usIndex, TileWords( pNode->usIndex, TRUE ) ) ).first;
				layerHash[ layer ].Number( sGridNo );
				layerHash[ layer ].Number( pNode->uiFlags );
				layerHash[ layer ].Text( it->second.c_str() );
				++uiLayerCount[ layer ];
				if ( pDetail )
					fprintf( pDetail, "%d\t%s\tnode%08X\t%s\n", sGridNo, kLayer[ layer ], (UINT32)pNode->uiFlags, it->second.c_str() );
			}
		}

		for ( STRUCTURE* pStructure = pMap->pStructureHead; pStructure; pStructure = pStructure->pNext )
		{
			structures.Number( sGridNo );
			structures.Number( pStructure->fFlags );
			structures.Number( pStructure->sBaseGridNo );
			structures.Number( pStructure->usStructureID );
			structures.Number( pStructure->sCubeOffset );
			structures.Number( pStructure->ubWallOrientation );
			structures.Number( pStructure->ubVehicleHitLocation );
			if ( pStructure->pShape )
				structures.Bytes( pStructure->pShape, sizeof( PROFILE ) );
			++uiStructures;
			if ( pDetail )
				fprintf( pDetail, "%d\tstructure\tflags%08X\tbase-or-hp%d\tid%u\tcube%d\twall%u\n", sGridNo, (UINT32)pStructure->fFlags,
						 (INT32)pStructure->sBaseGridNo, (UINT32)pStructure->usStructureID, (INT32)pStructure->sCubeOffset, (UINT32)pStructure->ubWallOrientation );
		}

		ground.Number( GetTerrainType( sGridNo ) );
		steps.Bytes( gubWorldMovementCosts[ sGridNo ], sizeof( gubWorldMovementCosts[ sGridNo ] ) );
	}

	if ( pDetail )
		fclose( pDetail );

	FILE* pLog = fopen( TILEDUMP_LOG, "a" );
	if ( pLog )
	{
		fprintf( pLog, "%s\ttileset %d\t%dx%d", szFileName, (INT32)giCurrentTilesetID, (INT32)WORLD_COLS, (INT32)WORLD_ROWS );
		for ( INT32 layer = 0; layer < 6; ++layer )
			fprintf( pLog, "\t%s %u %016llX", kLayer[ layer ], uiLayerCount[ layer ], layerHash[ layer ].h );
		fprintf( pLog, "\tstructures %u %016llX\tground %016llX\tsteps %016llX", uiStructures, structures.h, ground.h, steps.h );
		// not part of the fingerprint: the time since the map before it was written (loading and this dump), the tiles
		// in the list, and the megabytes of address space the editor can still take
		static DWORD dwLast = 0;
		const DWORD dwNow = GetTickCount();
		fprintf( pLog, "\t| %u ms\t%d tiles in the list\t%u MB free\n", dwLast ? (UINT32)( dwNow - dwLast ) : 0, (INT32)gTileDatabaseSize, FreeMegabytes() );
		dwLast = dwNow;
		fclose( pLog );
	}
}

// The map named in vr_tiledump_place.txt gets pool tiles put in (VRTilePool.h): the first pool type of every base
// type, and the sandbags and the concertina wire, each on a free tile outdoors and in the layer its kind belongs to,
// as the editor's paste does. The map is saved as VRPOOL_<map> into the write profile, read back, and dumped with
// every tile in words. A line a pool tile says whether it is still there after the save and the load.
struct PlacedPoolTile { INT32 sTile; INT32 iType; INT32 iLayer; UINT16 usTile; };

static INT32 LayerOfPoolType( INT32 iType )
{
	const INT32 iBase = VRTilePoolBaseType( (UINT32)iType );
	if ( iBase <= DEEPWATERTEXTURE || ( iBase >= FIRSTFLOOR && iBase <= LASTFLOOR ) )
		return( 0 );	// land
	if ( iBase >= FIRSTROOF && iBase <= LASTSLANTROOF )
		return( 4 );	// roof
	if ( iBase >= FIRSTONROOF && iBase <= LASTONROOF )
		return( 5 );	// on roof
	if ( ( iBase >= DEBRISROCKS && iBase <= LASTDEBRIS ) || iBase == DEBRIS2MISC || iBase == ANOTHERDEBRIS || iBase == ROADPIECES || iBase == FIRSTROAD )
		return( 1 );	// object
	return( 2 );		// structure
}

static LEVELNODE* LayerHead( INT32 sTile, INT32 iLayer )
{
	MAP_ELEMENT* pMap = &gpWorldLevelData[ sTile ];
	return( iLayer == 0 ? pMap->pLandHead : iLayer == 1 ? pMap->pObjectHead : iLayer == 2 ? pMap->pStructHead : iLayer == 4 ? pMap->pRoofHead : pMap->pOnRoofHead );
}

static void PoolTilesRoundTrip( const char* szFileName )
{
	FILE* pList = fopen( TILEDUMP_PLACE, "r" );
	if ( !pList )
		return;
	char line[256] = "";
	fgets( line, sizeof( line ), pList );
	fclose( pList );
	size_t n = strlen( line );
	while ( n && ( line[n - 1] == '\n' || line[n - 1] == '\r' || line[n - 1] == ' ' ) )
		line[--n] = 0;
	if ( !n || Upper( line ) != Upper( szFileName ) )
		return;

	// which pool types: the first of every base type, and the two the game builds
	std::vector<INT32> types;
	std::set<INT32> bases;
	for ( INT32 i = 0; VRTilePoolTypeAt( i ) >= 0; ++i )
	{
		const INT32 iType = VRTilePoolTypeAt( i );
		if ( VRTilePoolIsShadow( (UINT32)iType ) || !bases.insert( VRTilePoolBaseType( (UINT32)iType ) ).second )
			continue;
		types.push_back( iType );
	}
	static const char* const files[] = { "sandbag.sti", "spot_1.sti" };
	for ( size_t f = 0; f < sizeof( files ) / sizeof( files[0] ); ++f )
	{
		const INT32 iType = VRTilePoolTypeByFile( giCurrentTilesetID, files[f] );
		if ( iType >= 0 )
			types.push_back( iType );
	}

	std::vector<PlacedPoolTile> placed;
	FILE* pLog = fopen( TILEDUMP_LOG, "a" );
	INT32 sTile = WORLD_COLS * 20 + 20;
	for ( size_t i = 0; i < types.size(); ++i )
	{
		for ( ; sTile < WORLD_MAX; sTile += 3 )
			if ( GridNoOnVisibleWorldTile( sTile ) && !gpWorldLevelData[ sTile ].pStructureHead && !gpWorldLevelData[ sTile ].pStructHead && !gpWorldLevelData[ sTile ].pRoofHead && !GridNoIndoors( sTile ) )
				break;
		if ( sTile >= WORLD_MAX )
			break;
		PlacedPoolTile t = { sTile, types[i], LayerOfPoolType( types[i] ), 0 };
		// a road piece above number 255: the object layer writes a tile's place in its type with two bytes for them
		const UINT16 usTile = (UINT16)( gTileTypeStartIndex[ t.iType ] + ( VRTilePoolBaseType( (UINT32)t.iType ) == ROADPIECES ? 300 : 0 ) );
		t.usTile = usTile;
		const BOOLEAN fAdded = t.iLayer == 0 ? AddLandToHead( sTile, usTile ) : t.iLayer == 1 ? AddObjectToHead( sTile, usTile ) : t.iLayer == 2 ? AddStructToHead( sTile, usTile )
							 : t.iLayer == 4 ? AddRoofToHead( sTile, usTile ) : AddOnRoofToHead( sTile, usTile );
		INT32 iNumber = 0, iSet = 0;
		const char* szFile = "";
		VRTilePoolDescribe( (UINT32)t.iType, &iNumber, &iSet, &szFile );
		if ( pLog )
			fprintf( pLog, "PLACED\t%s\tpool type %d (TILESETS\\%d\\%s, behaves like %s) on tile %d, layer %d: %s\n", szFileName, iNumber, iSet, szFile,
					 gTileSurfaceName[ VRTilePoolBaseType( (UINT32)t.iType ) ], sTile, t.iLayer, fAdded ? "added" : "NOT ADDED" );
		if ( fAdded )
			placed.push_back( t );
		sTile += 3;
	}
	if ( pLog )
		fclose( pLog );

	char name[300];
	sprintf( name, "VRPOOL_%s", szFileName );
	const BOOLEAN fSaved = SaveWorld( name );
	const BOOLEAN fLoaded = fSaved && LoadWorld( name );
	INT32 iKept = 0;
	pLog = fopen( TILEDUMP_LOG, "a" );
	if ( fLoaded )
		for ( size_t i = 0; i < placed.size(); ++i )
		{
			BOOLEAN fThere = FALSE;
			for ( LEVELNODE* pNode = LayerHead( placed[i].sTile, placed[i].iLayer ); pNode && !fThere; pNode = pNode->pNext )
				fThere = ( pNode->usIndex == placed[i].usTile );
			iKept += fThere;
			if ( !fThere && pLog )
				fprintf( pLog, "PLACED\t%s\tLOST after the save and the load: the pool tile on tile %d, layer %d\n", szFileName, placed[i].sTile, placed[i].iLayer );
		}
	if ( pLog )
	{
		fprintf( pLog, "PLACED\t%s\tsaved as %s: %s; read back: %s; %d of %d pool tiles are where they were put\n", szFileName, name, fSaved ? "yes" : "NO", fLoaded ? "yes" : "NO", iKept, (INT32)placed.size() );
		fclose( pLog );
	}
	if ( fLoaded )
		TileDump( name, TRUE );
}

BOOLEAN VRMapBatchSavesThisMap( const char* szFileName, FLOAT dMajorMapVersion, UINT8 ubMinorMapVersion, BOOLEAN fCurrentFormat )
{
	if ( VRMapBatchChecksEdgepoints() || VRMapBatchSavesEdgepoints() )
		CheckEdgepoints( szFileName );	// the saving run: the points as they were
	if ( VRMapBatchDumpsTiles() )
	{
		TileDump( szFileName, FALSE );
		PoolTilesRoundTrip( szFileName );
	}

	BOOLEAN fSave = VRMapBatchSaves() && ( !fCurrentFormat || VRMapBatchSavesEveryMap() );
	if ( VRMapBatchFindsTankPlaces() || VRMapBatchWritesTankPlaces() )
		fSave = TankPlaces( szFileName );
	if ( VRMapBatchSavesEdgepoints() )
		fSave = TRUE;	// only the list's maps come here; saving makes the edge points anew

	Log( szFileName, dMajorMapVersion, ubMinorMapVersion, fSave ? "saved" : "loaded" );

	return( fSave );
}
