#ifndef VR_FOREMEN_H
#define VR_FOREMEN_H

// Mine foremen and oil rig managers.
//
// In V:R a mine or an oil rig earns less while nobody competent runs it. Every
// mine's income is lowered by a penalty ([Financial Settings]
// MINE_NO_FOREMAN_PENALTY in Ja2_Options.ini, 50 per cent unless set), and whoever
// runs the place adds what his background is worth: <mine_income> or
// <oil_rig_income> in Backgrounds.xml, in per cent of the income, which may be
// less than nothing. The percentage is one more part of the sum 1.13 makes of
// facility bonuses, so it works beside 1.13's mine workers, who decide how much
// the mine produces in the first place.
//
// Who runs it:
//   - The head miner 1.13 knows for the mine, as long as he is alive, in the
//     mine's sector on the surface and not on the player's team. An oil rig's
//     head miner counts with his value for rigs.
//   - Otherwise a merc who has the manager's job at the mine's or rig's
//     facility. The job cannot be taken while the head miner is at work. A merc
//     whose background is worth something in the job needs none of the stats,
//     and none of the town's loyalty, the job asks of others; anyone else can
//     take the job but adds nothing.
//
// The job: FacilityTypes.xml gives a facility the job MANAGE_MINE or
// MANAGE_OIL_RIG. To the game it is the facility's STAFF job, the one 1.13 has for
// "operating a facility": the same assignment, the same place in the facility's
// table of jobs, the same limits and conditions. V:R only remembers which
// facilities have a manager for staff. So a facility has either a STAFF job or a
// manager's job, never both, and nothing is added to 1.13's lists of assignments
// or to a saved game. The old executable had assignments of its own for the two.
//
// A sector is an oil rig if a facility in it has a rig manager's job; that is also
// how the workers' quotes are chosen (VRCivVoices.h).
//
// As in the old executable, the job's own <usMineIncomeModifier> is not counted:
// a manager is worth his background, nothing else. One thing differs: other jobs
// done in a mine's own sector count as 1.13 counts them. In the old executable
// they were dropped from the sum, by the look of it by accident.

#include "types.h"
#include "VRProfileID.h"

class SOLDIERTYPE;

// --- reading the data --------------------------------------------------------------------

// XML_FacilityTypes.cpp: TRUE if the name is one of V:R's manager's jobs; the
// facility type is then marked. The caller files the job as the STAFF job.
BOOLEAN VRReadManagerJob( const CHAR8* szJobName, UINT32 uiFacilityType );

// XML_Background.cpp: TRUE if the tag is one of V:R's own; reading a value; the
// end of a background's entry, with its number.
BOOLEAN VRIsBackgroundTag( const CHAR8* szName );
BOOLEAN VRReadBackgroundTag( const CHAR8* szName, const CHAR8* szValue );
void VRBackgroundRead( UINT32 uiBackground, BOOLEAN fTextOnly );

// --- the rules ---------------------------------------------------------------------------

// TRUE if this job of this facility type is a manager's job.
BOOLEAN VRIsManagerJob( UINT8 ubFacilityType, UINT8 ubAssignmentType );

// TRUE if a facility in the sector has a rig manager's job.
BOOLEAN VRSectorHasOilRig( UINT8 ubSector );

// MineIncomeModifierFromFacility (Strategic/Facilities.cpp): what the lack of a
// manager costs this mine and what its manager adds, in per cent.
INT32 VRMineManagerModifier( UINT8 ubMine );

// CanCharacterFacility and CanCharacterFacilityWithErrorReport
// (Strategic/Assignments.cpp): TRUE if the job is a manager's and the mine's head
// miner is at work. With fTellPlayer a message says so.
BOOLEAN VRManagerJobIsTaken( SOLDIERTYPE* pSoldier, UINT8 ubFacilityType, UINT8 ubAssignmentType, BOOLEAN fTellPlayer );

// The same two functions: TRUE if the job is a manager's and the soldier's
// background is worth something in it, so that the job's conditions do not apply.
BOOLEAN VRBornManager( SOLDIERTYPE* pSoldier, UINT8 ubFacilityType, UINT8 ubAssignmentType );

// --- names -------------------------------------------------------------------------------

// The menu of a facility's jobs (Strategic/Assignments.cpp): the name of a job.
STR16 VRFacilityJobName( UINT8 ubFacilityType, INT32 iAssignmentType, STR16 szDefault );

// Where a soldier's assignment is shown by name: "Foreman" for a manager, or the
// longer "Mining Foreman" and "Drilling Foreman".
STR16 VRAssignmentName( SOLDIERTYPE* pSoldier, STR16 szDefault, BOOLEAN fLong );

// The help text of a background (Laptop/IMP Background.cpp): adds the lines for
// V:R's two values.
void VRAppendBackgroundHelp( UINT16 usBackground, CHAR16* szHelp );

// For the test driver: a background's two values.
void VRBackgroundManagerValues( UINT16 usBackground, INT16* psMine, INT16* psOilRig );

#endif
