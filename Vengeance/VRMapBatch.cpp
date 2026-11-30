#include "VRMapBatch.h"
#include "sgp.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <set>
#include <string>
#include <windows.h>

#define BATCH_LOG			"vr_map_batch.log"
#define LEAST_FREE_MEGABYTES	700		// a run with less free address space than this ends and is started again

BOOLEAN VRMapBatchSavesEveryMap( void )
{
	return( strcmp( gzCommandLine, "-VRRESAVEALL" ) == 0 );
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

	if ( !VRMapBatchSavesEveryMap() )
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

BOOLEAN VRMapBatchSavesThisMap( const char* szFileName, FLOAT dMajorMapVersion, UINT8 ubMinorMapVersion, BOOLEAN fCurrentFormat )
{
	const BOOLEAN fSave = VRMapBatchSaves() && ( !fCurrentFormat || VRMapBatchSavesEveryMap() );

	Log( szFileName, dMajorMapVersion, ubMinorMapVersion, fSave ? "saved" : "loaded" );

	return( fSave );
}
