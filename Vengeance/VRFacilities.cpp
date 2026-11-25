#include "VRFacilities.h"
#include "Facilities.h"

BOOLEAN VRFacilityRiskIsNotRolled( INT32 iRiskType, UINT8 ubAssignmentType )
{
	return( iRiskType == RISK_DRUNK && ubAssignmentType == FAC_AMBIENT );
}
