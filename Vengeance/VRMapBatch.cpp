#include "VRMapBatch.h"
#include "sgp.h"
#include <stdio.h>
#include <string.h>

BOOLEAN VRMapBatchSavesEveryMap( void )
{
	return( strcmp( gzCommandLine, "-VRRESAVEALL" ) == 0 );
}

BOOLEAN VRMapBatchSaves( void )
{
	return( strcmp( gzCommandLine, "-DOMAPSCNV" ) == 0 || VRMapBatchSavesEveryMap() );
}

BOOLEAN VRMapBatchSavesThisMap( const char* szFileName, FLOAT dMajorMapVersion, UINT8 ubMinorMapVersion, BOOLEAN fCurrentFormat )
{
	const BOOLEAN fSave = VRMapBatchSaves() && ( !fCurrentFormat || VRMapBatchSavesEveryMap() );

	FILE* pLog = fopen( "vr_map_batch.log", "a" );
	if ( pLog )
	{
		fprintf( pLog, "%s\t%.2f\t%d\t%s\n", szFileName ? szFileName : "", dMajorMapVersion, (int)ubMinorMapVersion,
				 fSave ? "saved" : "loaded" );
		fclose( pLog );
	}

	return( fSave );
}
