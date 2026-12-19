#include "VRFacilities.h"
#include "Facilities.h"
#include "GameSettings.h"
#include "Items.h"
#include <stdlib.h>

BOOLEAN VRFacilityRiskIsNotRolled( INT32 iRiskType, UINT8 ubAssignmentType )
{
	return( iRiskType == RISK_DRUNK && ubAssignmentType == FAC_AMBIENT );
}

INT16 VRProductionSector( const char* szSector )
{
	while ( *szSector == ' ' || *szSector == '\t' || *szSector == '\r' || *szSector == '\n' )
		++szSector;
	const INT32 iRow = ( *szSector & ~0x20 ) - 'A' + 1;
	const INT32 iColumn = ( iRow >= 1 && iRow <= 16 ) ? atoi( szSector + 1 ) : 0;
	return( ( iColumn >= 1 && iColumn <= 16 ) ? (INT16)SECTOR( iColumn, iRow ) : (INT16)-1 );
}

BOOLEAN VRProductionLineIsHere( const PRODUCTION_LINE& line, INT32 iSector )
{
	if ( line.usItemToCreate != NOTHING && Item[ line.usItemToCreate ].foodtype && !UsingFoodSystem() )
		return( FALSE );
	return( line.sVRSector < 0 || line.sVRSector == iSector );
}

BOOLEAN VRProducesHere( UINT16 usFacilityType, INT32 iSector )
{
	const std::vector<PRODUCTION_LINE>& lines = gFacilityTypes[ usFacilityType ].ProductionData;
	for ( size_t i = 0; i < lines.size(); ++i )
		if ( VRProductionLineIsHere( lines[ i ], iSector ) )
			return( TRUE );
	return( FALSE );
}
