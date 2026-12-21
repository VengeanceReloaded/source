#ifndef VR_FOREMEN_H
#define VR_FOREMEN_H

// Mine foremen and oil rig managers. A mine or rig loses MINE_NO_FOREMAN_PENALTY per cent of its
// income; whoever runs it adds his background's <mine_income> or <oil_rig_income>: the head miner while
// he is at work, else a merc with the manager's job.
//
// MANAGE_MINE and MANAGE_OIL_RIG in FacilityTypes.xml are stored as the facility's STAFF job, so a
// facility has one or the other, never both. The job's own <usMineIncomeModifier> is not counted.

#include "types.h"
#include "VRProfileID.h"

class SOLDIERTYPE;

// Reading the data

// Marks the facility type; the caller files the job as STAFF.
BOOLEAN VRReadManagerJob( const CHAR8* szJobName, UINT32 uiFacilityType );

BOOLEAN VRIsBackgroundTag( const CHAR8* szName );
BOOLEAN VRReadBackgroundTag( const CHAR8* szName, const CHAR8* szValue );
void VRBackgroundRead( UINT32 uiBackground, BOOLEAN fTextOnly );

// Rules

BOOLEAN VRIsManagerJob( UINT8 ubFacilityType, UINT8 ubAssignmentType );

BOOLEAN VRSectorHasOilRig( UINT8 ubSector );

// Penalty plus what the manager adds, per cent.
INT32 VRMineManagerModifier( UINT8 ubMine );

// TRUE if it is a manager's job and the head miner is at work.
BOOLEAN VRManagerJobIsTaken( SOLDIERTYPE* pSoldier, UINT8 ubFacilityType, UINT8 ubAssignmentType, BOOLEAN fTellPlayer );

// TRUE if his background is worth something in this manager's job: its conditions do not apply.
BOOLEAN VRBornManager( SOLDIERTYPE* pSoldier, UINT8 ubFacilityType, UINT8 ubAssignmentType );

// Names

STR16 VRFacilityJobName( UINT8 ubFacilityType, INT32 iAssignmentType, STR16 szDefault );

// "Foreman"; long: "Mining Foreman", "Drilling Foreman".
STR16 VRAssignmentName( SOLDIERTYPE* pSoldier, STR16 szDefault, BOOLEAN fLong );

// Adds the lines for V:R's two values.
void VRAppendBackgroundHelp( UINT16 usBackground, CHAR16* szHelp );

void VRBackgroundManagerValues( UINT16 usBackground, INT16* psMine, INT16* psOilRig );

#endif
