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

#define BATCH_LOG			"vr_map_batch.log"
#define EDGEPOINTS_LOG		"vr_edgepoints.log"
#define LEAST_FREE_MEGABYTES	700		// a run with less free address space than this ends and is started again

BOOLEAN VRMapBatchSavesEveryMap( void )
{
	return( strcmp( gzCommandLine, "-VRRESAVEALL" ) == 0 );
}

BOOLEAN VRMapBatchChecksEdgepoints( void )
{
	return( strcmp( gzCommandLine, "-VREDGEPOINTS" ) == 0 );
}

BOOLEAN VRMapBatchRuns( void )
{
	return( VRMapBatchSavesEveryMap() || VRMapBatchChecksEdgepoints() );
}

BOOLEAN VRMapBatchSaves( void )
{
	return( strcmp( gzCommandLine, "-DOMAPSCNV" ) == 0 || VRMapBatchSavesEveryMap() );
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

BOOLEAN VRMapBatchSavesThisMap( const char* szFileName, FLOAT dMajorMapVersion, UINT8 ubMinorMapVersion, BOOLEAN fCurrentFormat )
{
	if ( VRMapBatchChecksEdgepoints() )
		CheckEdgepoints( szFileName );

	const BOOLEAN fSave = VRMapBatchSaves() && ( !fCurrentFormat || VRMapBatchSavesEveryMap() );

	Log( szFileName, dMajorMapVersion, ubMinorMapVersion, fSave ? "saved" : "loaded" );

	return( fSave );
}
