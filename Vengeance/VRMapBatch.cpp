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

#define BATCH_LOG			"vr_map_batch.log"
#define EDGEPOINTS_LOG		"vr_edgepoints.log"
#define TANKPLACES_LOG		"vr_tankplaces.log"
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

BOOLEAN VRMapBatchFindsTankPlaces( void )
{
	return( strcmp( gzCommandLine, "-VRTANKPLACES" ) == 0 );
}

BOOLEAN VRMapBatchWritesTankPlaces( void )
{
	return( strcmp( gzCommandLine, "-VRTANKPLACESSAVE" ) == 0 );
}

BOOLEAN VRMapBatchRuns( void )
{
	return( VRMapBatchSavesEveryMap() || VRMapBatchChecksEdgepoints() || VRMapBatchFindsTankPlaces() || VRMapBatchWritesTankPlaces() );
}

BOOLEAN VRMapBatchSaves( void )
{
	return( strcmp( gzCommandLine, "-DOMAPSCNV" ) == 0 || VRMapBatchSavesEveryMap() || VRMapBatchWritesTankPlaces() );
}

BOOLEAN VRMapBatchLoadsAsEditor( void )
{
	// the finding run reads the maps as the saving run does, so that both see the same placements
	return( VRMapBatchSaves() || VRMapBatchFindsTankPlaces() );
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

BOOLEAN VRMapBatchSavesThisMap( const char* szFileName, FLOAT dMajorMapVersion, UINT8 ubMinorMapVersion, BOOLEAN fCurrentFormat )
{
	if ( VRMapBatchChecksEdgepoints() )
		CheckEdgepoints( szFileName );

	BOOLEAN fSave = VRMapBatchSaves() && ( !fCurrentFormat || VRMapBatchSavesEveryMap() );
	if ( VRMapBatchFindsTankPlaces() || VRMapBatchWritesTankPlaces() )
		fSave = TankPlaces( szFileName );

	Log( szFileName, dMajorMapVersion, ubMinorMapVersion, fSave ? "saved" : "loaded" );

	return( fSave );
}
