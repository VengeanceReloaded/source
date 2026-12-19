#include "VRFacilities.h"
#include "Facilities.h"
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
	return( line.sVRSector < 0 || line.sVRSector == iSector );
}
