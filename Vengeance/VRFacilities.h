#ifndef VR_FACILITIES_H
#define VR_FACILITIES_H

// Facilities: where V:R parts from 1.13.
//
// A facility can have a "drunk" risk, and the risk can name what is drunk or taken
// there (FacilityTypes.xml). 1.13 uses such an entry for two things:
//
//   - Once an hour it is rolled as a risk for a merc, and when it comes up the merc
//     gets a dose. For a risk that belongs to a job at the facility (a bar's "have
//     a drink", "gather rumours") that is rolled for the mercs doing the job. For a
//     risk that belongs to the facility's ambient effects it is rolled for every
//     merc who is awake in the sector.
//   - The hourly look for drink and drugs (Larry, mercs whose background says so,
//     V:R's Exec) takes it as a place where they can get what they are after.
//
// V:R keeps the second for all entries and the first only for jobs. An ambient
// entry says where drink or a drug can be found; it does not happen to whoever
// stands in the sector. V:R's data has six such facilities: the Diner and three
// kinds of liquor shop (alcohol), and the Drug Lab and the Sketchy Neighborhood
// (coca leaves). In the old executable the roll was made there as well, at one to
// two chances in a hundred an hour for each merc, and always meant alcohol; in
// 1.13 today it would hand out the coca leaves.

//
// Factories (FACTORIES in Ja2_Options.INI, off by default as in 1.13): a facility type's
// production lines are in every sector that has the facility, and drop what they make on
// one tile number. V:R has its munitions factory in three sectors and its oil rig in
// three, on maps of their own, so a line can name the one sector it is in:
// <VRSector>H2</VRSector> inside <PRODUCTIONLINE>. Without it a line is everywhere, as
// in 1.13. A line keeps its number within the facility type, by which the script stores
// its progress (Scripts/strategicmap.lua). What V:R's factories make and why:
// docs/design-factories.md.

#include "types.h"
#include "Campaign Types.h"

// HandleRisksForSoldierFacilityAssignment (Strategic/Facilities.cpp): TRUE if this
// risk of this kind of assignment is not to be rolled.
BOOLEAN VRFacilityRiskIsNotRolled( INT32 iRiskType, UINT8 ubAssignmentType );

// the number of a sector written as "H2"; -1 if it is none
INT16 VRProductionSector( const char* szSector );

// TRUE if this production line of a facility is in this sector, which has the facility. A line that makes food is
// nowhere while the player plays without food (FOOD in Ja2_Options.INI): nobody could use what it makes.
BOOLEAN VRProductionLineIsHere( const PRODUCTION_LINE& line, INT32 iSector );

// TRUE if a facility type has any production line in this sector, which has the facility
BOOLEAN VRProducesHere( UINT16 usFacilityType, INT32 iSector );

#endif
