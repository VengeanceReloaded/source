#ifndef VR_MILITIA_COMMAND_H
#define VR_MILITIA_COMMAND_H

// Militia command: a merc gives the orders, as well as his leadership allows.
//
// 1.13's militia command is the base and stays as it is: militia leave a sector as
// a group with a plotted path, the player sets the group up in the order table on
// the map screen, and the game asks only whether anyone may give the order at all
// (CanGiveStrategicMilitiaMoveOrder, Strategic/mapscreen.cpp). V:R names the merc
// who gives it, and his leadership shapes it. The design, with Andrzej's decisions
// of 7 December 2026, is in docs/decisions.md.
//
// Who is in control of a sector's militia: among the mercs who can reach them, the
// one with the highest leadership (1.13's EffectiveLeadership, at most 100). On
// equal leadership the closer one. A merc reaches the militia
//   - in person: he is in their sector, or anywhere in the same town;
//   - by radio: he is in a squad (or vehicle) with a radio operator who is awake
//     and has his radio set, and the militia are within 1.13's radio reach of that
//     operator: the next sector, or the town next to him, or he in the town next
//     to them. The operator relays for the best leader of his squad;
//   - from the headquarters: he has the facility job that lets militia be moved on
//     the map (FACILITY_STRATEGIC_MILITIA_MOVEMENT), wherever the militia are.
// Only a merc who is awake leads. Prisoners, mercs who have not arrived yet or are
// away on a mini event or a rebel command mission, vehicles, the robot and escorted
// civilians never do; a robot with a radio set may relay.
//
// What his leadership does to an order:
//   - at most leadership / 5 militia go with one order, and never fewer than 2 may;
//   - the group sets off (100 - leadership) / 25 hours after the order, rounded, one
//     hour more by radio and two more from the headquarters. Until then it stays in
//     its sector and counts as its militia, the way 1.13's own militia do when an
//     order at night makes them wait for the morning: the first sector of the march
//     takes that much longer. A group that is already on the march takes a new route
//     without waiting again; one that still waits and gets a new order waits anew;
//   - an order whose path leads into a sector where the player's map shows enemies
//     can be refused: (enemies / militia - 0.5) x (100 - leadership) per cent, from
//     0 to 90, against the first such sector on the path. After a refusal the
//     militia of that sector take no order against enemies from the same leader for
//     six hours.
// With 1.13's setting MILITIA_STRATEGIC_COMMAND_REQUIRES_MERC off nobody is in
// control and none of this applies.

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
	INT16			sFromX;			// where the order comes from: his own sector, or his radio operator's
	INT16			sFromY;
	INT32			iLeadership;	// 0 to 100
};

// What became of an order.
enum VRMilitiaOrderResult
{
	VR_MILITIA_ORDER_OBEYED = 0,
	VR_MILITIA_ORDER_REFUSED,			// the militia refused it
	VR_MILITIA_ORDER_REFUSED_AGAIN,		// they had refused this leader less than six hours before
	VR_MILITIA_ORDER_TOO_MANY,			// more militia than the leader can send with one order
	VR_MILITIA_ORDER_NO_LEADER,			// nobody can reach the sector
	VR_MILITIA_ORDER_NO_MILITIA,
	VR_MILITIA_ORDER_NO_PATH,			// no free group, or no way there
	VR_MILITIA_ORDER_TOO_LATE,			// they would not be there by the time they were to be
};

// The merc in control of the militia of a sector. FALSE if nobody is: nobody awake
// can reach them, or the game is set to need no merc.
BOOLEAN VRMilitiaLeaderForSector( INT16 sMapX, INT16 sMapY, VR_MILITIA_LEADER* pLeader );

// The three rules, as numbers.
INT32 VRMilitiaGroupCap( INT32 iLeadership );
INT32 VRMilitiaOrderDelayHours( INT32 iLeadership, UINT8 ubReach );
INT32 VRMilitiaRefusalChance( INT32 iEnemies, INT32 iMilitia, INT32 iLeadership );

// CanGiveStrategicMilitiaMoveOrder (Strategic/mapscreen.cpp), when the game is set
// to need a merc: TRUE if someone is in control of this sector's militia.
BOOLEAN VRMilitiaCanBeReached( INT16 sMapX, INT16 sMapY );

// RequestGiveMilitiaNewDestination (the same file): what to tell the player when
// no order can be given there; 1.13's own line where V:R has nothing to add.
const CHAR16* VRMilitiaNoOrderText( INT16 sMapX, INT16 sMapY, const CHAR16* szUsual );

// MilitiaPlotStart (the same file): 1.13 puts all the militia of the sector into
// the new group; no more than the leader can send stay in these three numbers.
void VRMilitiaTrimNewGroup( INT16 sMapX, INT16 sMapY, UINT16& usGreens, UINT16& usRegulars, UINT16& usElites );

// MilitiaGroupBoxButtonCallback (Strategic/Map Screen Interface Map.cpp): may this
// many more militia join the group? Says why not in the message log.
BOOLEAN VRMilitiaGroupMayGrow( GROUP* pGroup, UINT16 usHowMany );

// The player has confirmed a path for a militia group (Strategic/mapscreen.cpp);
// 1.13 called RebuildWayPointsForGroupPath here. The militia may refuse, in which
// case nothing changes for the group and its path shows the way it was going (a new
// group has none and goes back to the garrison when plotting ends); otherwise it
// sets off after its leader's delay. A path that is the way the group is going
// already is no new order.
void VRMilitiaOrderConfirmed( UINT8 ubGroupID, struct path** ppPath );

// DisplayMilitiaGroupBox (Strategic/Map Screen Interface Map.cpp): the lines under
// the order table: who is in control, how the order travels, how many may go and
// how soon, and which groups of the sector have not set off yet.
void VRDrawMilitiaOrderLines( INT32 iX, INT32 iY, INT32 iWidth, INT16 sMapX, INT16 sMapY );

// Sends militia of a sector to another by the shortest way, as an order plotted on
// the map does (group, path, refusal, delay, the line in the message log). For the
// test driver. The order is the leader's who is in control of the sector. Counts
// above what stands in the sector or what the leader can send are cut down.
// Returns the group, 0 if none set off; *piResult says why, *piChance gives the
// chance of refusal that applied.
UINT8 VRMilitiaIssueOrder( INT16 sFromX, INT16 sFromY, INT16 sToX, INT16 sToY, UINT16 usGreens, UINT16 usRegulars, UINT16 usElites, INT32* piResult, INT32* piChance );

// How this one merc reaches the militia of a sector right now, whoever else could:
// FALSE if he does not, or cannot lead (asleep, away, no merc needed for orders).
BOOLEAN VRMilitiaReachOf( SOLDIERTYPE* pSoldier, INT16 sMapX, INT16 sMapY, VR_MILITIA_LEADER* pLeader );

// An order by a merc who is named, not looked for: the militia commander's
// (VRMilitiaCommander.h). The first block is filled in by the caller, the second
// by VRMilitiaIssueOrderBy.
struct VR_MILITIA_ORDER
{
	INT16	sFromX, sFromY;		// the sector the militia stand in
	INT16	sToX, sToY;			// where they are to go
	UINT16	usGreens, usRegulars, usElites;
	BOOLEAN	fCommanders;		// the commander's own order: the group is marked as his, its way goes round
								// sectors where the map shows enemies, and the order leaves no line in the
								// message log (the commander says why he sends them)
	INT32	iJudgeAs;			// the militia the refusal is judged for: 0 the group's own number, more when
								// other groups go with it, -1 not judged (it was, with the first group)
	UINT32	uiArriveBy;			// 0, or the minute they have to be there by: if they cannot, nobody goes

	INT32	iResult;			// a VRMilitiaOrderResult
	INT32	iChance;			// the chance of refusal that applied
	INT32	iSent;				// militia in the group that went
	INT32	iDelayHours;		// they set off after this many hours
	UINT32	uiArrives;			// the minute they get there, as far as the game can tell now
};
UINT8 VRMilitiaIssueOrderBy( const VR_MILITIA_LEADER& leader, VR_MILITIA_ORDER* pOrder );

// FindStratPath (Strategic/Strategic Pathing.cpp): while a commander's order is
// being plotted, TRUE for a sector on the way where the player's map shows
// enemies; the path goes round it, or there is none. The sector the order is for
// may hold enemies: that is an attack.
BOOLEAN VRMilitiaPathAvoids( INT32 iStrategicIndex, INT32 iDestination );

// The groups that are waiting or marching under an order the commander gave on
// his own. An order of the player's for such a group makes it the player's.
INT32 VRMilitiaCommanderGroups( ProfileID usLeader );
BOOLEAN VRMilitiaGroupIsCommanders( GROUP* pGroup );

// Militia in groups whose way ends in this sector, the groups that stand in it
// with nowhere to go included.
INT32 VRMilitiaHeadingFor( INT16 sMapX, INT16 sMapY );

// What V:R knows about a militia group: FALSE if it is under no order of V:R's.
// *puiSetsOffAt is the minute its wait ends (in the past once it marches),
// *pusLeader the profile of the merc who gave the order.
BOOLEAN VRMilitiaGroupOrder( GROUP* pGroup, UINT32* puiSetsOffAt, ProfileID* pusLeader );

// How many hours the militia of a sector still refuse orders against enemies from
// this leader; 0 if they do not.
INT32 VRMilitiaRefusalHoursLeft( INT16 sMapX, INT16 sMapY, ProfileID usLeader );

// For a test: the next refusal is decided by this number (0 to 99) instead of the
// dice; -1 gives the dice back.
void VRMilitiaTestRoll( INT32 iRoll );

// Once an hour (VRHourlyUpdate, VRStory.cpp): forget groups that are gone and
// refusals that are over.
void VRMilitiaCommandHourly( void );

// V:R's block in the save game (VRSaveGame.h): the orders the groups are under and
// the refusals that still hold.
BOOLEAN VRSaveMilitiaCommand( HWFILE hFile );
BOOLEAN VRLoadMilitiaCommand( CHAR8** ppBuffer );

// What became of an order, as a word for a test's log.
const char* VRMilitiaOrderResultName( INT32 iResult );

// The test step "militia ..." (VRTest.h): szLine is what follows the word.
typedef void ( *VRMilitiaLog )( const char* format, ... );
void VRMilitiaTest( const char* szLine, VRMilitiaLog Log );

#endif
