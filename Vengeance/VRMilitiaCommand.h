#ifndef VR_MILITIA_COMMAND_H
#define VR_MILITIA_COMMAND_H

// Militia command on top of 1.13's: a named merc gives the order and his leadership shapes it.
// He reaches the militia in person (same sector or town), through a radio operator in his squad,
// or from the headquarters facility. Of all who can, the best leader commands, then the closest.
// With MILITIA_STRATEGIC_COMMAND_REQUIRES_MERC off none of this applies.

#include "types.h"
#include "VRProfileID.h"
#include "FileMan.h"

class SOLDIERTYPE;
struct GROUP;
struct path;

enum VRMilitiaReach : UINT8
{
	VR_MILITIA_REACH_NONE = 0,
	VR_MILITIA_REACH_IN_PERSON,
	VR_MILITIA_REACH_RADIO,
	VR_MILITIA_REACH_HQ,
};

struct VR_MILITIA_LEADER
{
	SOLDIERTYPE*	pSoldier;
	UINT8			ubReach;		// a VRMilitiaReach
	INT16			sFromX;			// his own sector, or his radio operator's
	INT16			sFromY;
	INT32			iLeadership;	// 0 to 100
};

enum VRMilitiaOrderResult
{
	VR_MILITIA_ORDER_OBEYED = 0,
	VR_MILITIA_ORDER_REFUSED,
	VR_MILITIA_ORDER_REFUSED_AGAIN,		// refused this leader less than six hours ago
	VR_MILITIA_ORDER_TOO_MANY,			// more than the leader can send with one order
	VR_MILITIA_ORDER_NO_LEADER,
	VR_MILITIA_ORDER_NO_MILITIA,
	VR_MILITIA_ORDER_NO_PATH,			// or no free group
	VR_MILITIA_ORDER_TOO_LATE,			// cannot arrive by uiArriveBy
};

// FALSE if nobody awake can reach them, or no merc is needed
BOOLEAN VRMilitiaLeaderForSector( INT16 sMapX, INT16 sMapY, VR_MILITIA_LEADER* pLeader );

INT32 VRMilitiaGroupCap( INT32 iLeadership );
INT32 VRMilitiaOrderDelayHours( INT32 iLeadership, UINT8 ubReach );
INT32 VRMilitiaRefusalChance( INT32 iEnemies, INT32 iMilitia, INT32 iLeadership );

BOOLEAN VRMilitiaCanBeReached( INT16 sMapX, INT16 sMapY );

// szUsual: 1.13's own line, returned where V:R has nothing to add
const CHAR16* VRMilitiaNoOrderText( INT16 sMapX, INT16 sMapY, const CHAR16* szUsual );

// cuts the new group down to what the leader can send
void VRMilitiaTrimNewGroup( INT16 sMapX, INT16 sMapY, UINT16& usGreens, UINT16& usRegulars, UINT16& usElites );

// says why not in the message log
BOOLEAN VRMilitiaGroupMayGrow( GROUP* pGroup, UINT16 usHowMany );

// Replaces 1.13's RebuildWayPointsForGroupPath. On a refusal the group keeps its old path.
void VRMilitiaOrderConfirmed( UINT8 ubGroupID, struct path** ppPath );

void VRDrawMilitiaOrderLines( INT32 iX, INT32 iY, INT32 iWidth, INT16 sMapX, INT16 sMapY );

// For the test driver. Counts are cut to what is there and what the leader can send.
// Returns the group, 0 if none set off.
UINT8 VRMilitiaIssueOrder( INT16 sFromX, INT16 sFromY, INT16 sToX, INT16 sToY, UINT16 usGreens, UINT16 usRegulars, UINT16 usElites, INT32* piResult, INT32* piChance );

BOOLEAN VRMilitiaReachOf( SOLDIERTYPE* pSoldier, INT16 sMapX, INT16 sMapY, VR_MILITIA_LEADER* pLeader );

// An order by a named merc. The caller fills the first block, VRMilitiaIssueOrderBy the second.
struct VR_MILITIA_ORDER
{
	INT16	sFromX, sFromY;
	INT16	sToX, sToY;
	UINT16	usGreens, usRegulars, usElites;
	BOOLEAN	fCommanders;		// marks the group as his; the path avoids known enemies and no log line is written
	INT32	iJudgeAs;			// militia the refusal is judged for: 0 the group itself, -1 not judged (done with the first group)
	UINT32	uiArriveBy;			// minute they must be there by, or nobody goes; 0 none

	INT32	iResult;			// a VRMilitiaOrderResult
	INT32	iChance;
	INT32	iSent;
	INT32	iDelayHours;
	UINT32	uiArrives;			// minute, as far as known now
};
UINT8 VRMilitiaIssueOrderBy( const VR_MILITIA_LEADER& leader, VR_MILITIA_ORDER* pOrder );

// For FindStratPath: TRUE for a known enemy sector on the way of a commander's order. The destination may hold enemies.
BOOLEAN VRMilitiaPathAvoids( INT32 iStrategicIndex, INT32 iDestination );

// Groups under the commander's own orders; a player's order takes a group out of these.
INT32 VRMilitiaCommanderGroups( ProfileID usLeader );
BOOLEAN VRMilitiaGroupIsCommanders( GROUP* pGroup );

// includes groups standing here with nowhere to go
INT32 VRMilitiaHeadingFor( INT16 sMapX, INT16 sMapY );

// FALSE if under no V:R order. *puiSetsOffAt: minute, in the past once it marches.
BOOLEAN VRMilitiaGroupOrder( GROUP* pGroup, UINT32* puiSetsOffAt, ProfileID* pusLeader );

// only orders against enemies
INT32 VRMilitiaRefusalHoursLeft( INT16 sMapX, INT16 sMapY, ProfileID usLeader );

// for tests: next refusal roll, 0 to 99; -1 the dice again
void VRMilitiaTestRoll( INT32 iRoll );

// drops groups that are gone and refusals that are over
void VRMilitiaCommandHourly( void );

BOOLEAN VRSaveMilitiaCommand( HWFILE hFile );
BOOLEAN VRLoadMilitiaCommand( CHAR8** ppBuffer );

const char* VRMilitiaOrderResultName( INT32 iResult );

// test step "militia ..."; szLine is what follows the word
typedef void ( *VRMilitiaLog )( const char* format, ... );
void VRMilitiaTest( const char* szLine, VRMilitiaLog Log );

#endif
