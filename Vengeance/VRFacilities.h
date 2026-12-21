#ifndef VR_FACILITIES_H
#define VR_FACILITIES_H

// Facilities: where V:R parts from 1.13.
//
// A "drunk" risk is rolled only for mercs doing a job there. 1.13 also rolls ambient ones, for every
// merc awake in the sector; in V:R those only mark where drink or drugs can be found.

// A production line can be tied to one sector: <VRSector>H2</VRSector> inside <PRODUCTIONLINE>.
// Without it the line is in every sector with the facility, as in 1.13. Lines keep their number within
// the facility type: Scripts/strategicmap.lua stores progress by it.

#include "types.h"
#include "Campaign Types.h"

// HandleRisksForSoldierFacilityAssignment
BOOLEAN VRFacilityRiskIsNotRolled( INT32 iRiskType, UINT8 ubAssignmentType );

// from "H2"; -1 if invalid
INT16 VRProductionSector( const char* szSector );

// Assumes the sector has the facility. Food lines are nowhere while FOOD is off.
BOOLEAN VRProductionLineIsHere( const PRODUCTION_LINE& line, INT32 iSector );

// any line of this facility type here
BOOLEAN VRProducesHere( UINT16 usFacilityType, INT32 iSector );

#endif
