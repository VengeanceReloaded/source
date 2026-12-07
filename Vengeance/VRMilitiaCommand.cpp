#include "VRMilitiaCommand.h"
#include "VRMilitiaCommander.h"
#include "VRSaveGame.h"
#include "VRText.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Soldier macros.h"
#include "Overhead.h"
#include "Assignments.h"
#include "Strategic Movement.h"
#include "Strategic Pathing.h"
#include "strategicmap.h"
#include "Campaign Types.h"
#include "Town Militia.h"
#include "MilitiaSquads.h"
#include "Queen Command.h"
#include "Map Screen Interface Map.h"
#include "mapscreen.h"
#include "Game Event Hook.h"
#include "Game Clock.h"
#include "GameSettings.h"
#include "SkillCheck.h"
#include "message.h"
#include "Font Control.h"
#include "Font.h"
#include "vsurface.h"
#include "himage.h"
#include "sgp.h"
#include "random.h"
#include "SaveLoadGame.h"
#include "BufferMan.h"
#include "MemMan.h"
#include "Items.h"
#include "Item Types.h"
#include "Squads.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <vector>

// In GROUP::uiFlags (1.13 uses the low ten bits): the group is under an order that gOrders holds. Groups are
// numbered again and again, and a new group never has the bit, so an order left behind by a group that has
// been dissolved is known to be stale.
#define VR_GROUPFLAG_UNDER_ORDERS	0x40000000

// kept with the reach of an order (MilitiaOrder::ubReach): the militia commander gave it on his own
#define VR_MILITIA_ORDER_COMMANDERS	0x80

// After a refusal the militia of the sector take no order against enemies from the same leader for this long.
#define VR_MILITIA_REFUSAL_MINUTES	( 6 * 60 )

// The order a militia group is under.
struct MilitiaOrder
{
	UINT8		ubGroupID;
	UINT8		ubReach;		// how the order reached the group, a VRMilitiaReach, with VR_MILITIA_ORDER_COMMANDERS
	ProfileID	usLeader;		// who gave it
	UINT32		uiSetsOffAt;	// the minute the group's wait in its sector ends
};

// A refusal that still holds.
struct MilitiaRefusal
{
	UINT8		ubSector;		// SECTOR( x, y ) of the militia
	UINT8		ubFiller;
	ProfileID	usLeader;
	UINT32		uiUntil;
};

static_assert( sizeof( MilitiaOrder ) == 8, "the saved militia order changed size" );
static_assert( sizeof( MilitiaRefusal ) == 8, "the saved militia refusal changed size" );

static std::vector<MilitiaOrder>	gOrders;
static std::vector<MilitiaRefusal>	gRefusals;
static INT32						giTestRoll = -1;
static BOOLEAN						gfPathAvoidsKnownEnemies = FALSE;	// while a commander's order is plotted

// ---------------------------------------------------------------------------------------------------------
// Who is in control

static BOOLEAN IsOnTheSpot( SOLDIERTYPE* pSoldier, BOOLEAN fSleepersToo )
{
	if ( !pSoldier || !pSoldier->bActive || pSoldier->stats.bLife < OKLIFE )
		return( FALSE );

	if ( pSoldier->flags.fMercAsleep && !fSleepersToo )
		return( FALSE );

	// held by the enemy, not arrived yet, or away on a job of 1.13's that takes him off the map
	switch ( pSoldier->bAssignment )
	{
		case ASSIGNMENT_POW:
		case IN_TRANSIT:
		case ASSIGNMENT_DEAD:
		case ASSIGNMENT_MINIEVENT:
		case ASSIGNMENT_REBELCOMMAND:
			return( FALSE );
	}

	return( TRUE );
}

static BOOLEAN CanLead( SOLDIERTYPE* pSoldier, BOOLEAN fSleepersToo )
{
	if ( !IsOnTheSpot( pSoldier, fSleepersToo ) )
		return( FALSE );

	if ( ( pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) || AM_A_ROBOT( pSoldier ) || AM_AN_EPC( pSoldier ) )
		return( FALSE );

	return( TRUE );
}

static BOOLEAN CanRelay( SOLDIERTYPE* pSoldier, BOOLEAN fSleepersToo )
{
	return( IsOnTheSpot( pSoldier, fSleepersToo ) && pSoldier->CanUseRadio( FALSE ) );
}

// Do the two travel together: the same squad or the same vehicle, in the same place?
static BOOLEAN SameSquad( SOLDIERTYPE* pOne, SOLDIERTYPE* pOther )
{
	if ( pOne == pOther )
		return( TRUE );

	if ( pOne->sSectorX != pOther->sSectorX || pOne->sSectorY != pOther->sSectorY || pOne->bSectorZ != pOther->bSectorZ )
		return( FALSE );

	if ( pOne->bAssignment != pOther->bAssignment )
		return( FALSE );

	if ( pOne->bAssignment < ON_DUTY )
		return( TRUE );

	return( pOne->bAssignment == VEHICLE && pOne->iVehicleId == pOther->iVehicleId );
}

// 1.13's radio reach (cases 3 to 5 of CanGiveStrategicMilitiaMoveOrder): the next sector, the town next to
// the operator, or the operator in the town next to the militia.
static BOOLEAN RadioReaches( INT16 sMapX, INT16 sMapY, INT16 sOperatorX, INT16 sOperatorY )
{
	if ( abs( sMapX - sOperatorX ) + abs( sMapY - sOperatorY ) <= 1 )
		return( TRUE );

	const UINT8 ubTown = GetTownIdForSector( sMapX, sMapY );
	const UINT8 ubOperatorTown = GetTownIdForSector( sOperatorX, sOperatorY );

	if ( ubOperatorTown == BLANK_SECTOR && ubTown != BLANK_SECTOR )
	{
		if ( GetTownIdForSector( min( sOperatorX + 1, MAP_WORLD_X - 2 ), sOperatorY ) == ubTown )	return( TRUE );
		if ( GetTownIdForSector( max( sOperatorX - 1, 1 ), sOperatorY ) == ubTown )					return( TRUE );
		if ( GetTownIdForSector( sOperatorX, min( sOperatorY + 1, MAP_WORLD_Y - 2 ) ) == ubTown )	return( TRUE );
		if ( GetTownIdForSector( sOperatorX, max( sOperatorY - 1, 1 ) ) == ubTown )					return( TRUE );
	}

	if ( ubTown == BLANK_SECTOR && ubOperatorTown != BLANK_SECTOR )
	{
		if ( GetTownIdForSector( min( sMapX + 1, MAP_WORLD_X - 2 ), sMapY ) == ubOperatorTown )	return( TRUE );
		if ( GetTownIdForSector( max( sMapX - 1, 1 ), sMapY ) == ubOperatorTown )					return( TRUE );
		if ( GetTownIdForSector( sMapX, min( sMapY + 1, MAP_WORLD_Y - 2 ) ) == ubOperatorTown )	return( TRUE );
		if ( GetTownIdForSector( sMapX, max( sMapY - 1, 1 ) ) == ubOperatorTown )					return( TRUE );
	}

	return( FALSE );
}

// 1.13's effective leadership as a number from 0 to 100. It is handed back in one signed byte, which a
// tipsy merc with a leader's background can overflow; such a value can only mean "more than 100".
static INT32 Leadership( SOLDIERTYPE* pSoldier )
{
	const INT32 iLeadership = EffectiveLeadership( pSoldier );

	if ( iLeadership < 0 || iLeadership > 100 )
		return( 100 );

	return( iLeadership );
}

// The closest way a merc reaches the militia of a sector, and the sector his order comes from.
static UINT8 HowHeReaches( SOLDIERTYPE* pSoldier, INT16 sMapX, INT16 sMapY, BOOLEAN fSleepersToo, INT16* psFromX, INT16* psFromY )
{
	*psFromX = pSoldier->sSectorX;
	*psFromY = pSoldier->sSectorY;

	// in person: in their sector, or anywhere in their town
	if ( pSoldier->sSectorX == sMapX && pSoldier->sSectorY == sMapY )
		return( VR_MILITIA_REACH_IN_PERSON );

	const UINT8 ubTown = GetTownIdForSector( sMapX, sMapY );
	if ( ubTown != BLANK_SECTOR && ubTown == GetTownIdForSector( pSoldier->sSectorX, pSoldier->sSectorY ) )
		return( VR_MILITIA_REACH_IN_PERSON );

	// by radio: an operator of his squad relays
	SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID;
	const SoldierID lastid = gTacticalStatus.Team[ OUR_TEAM ].bLastID;
	for ( ; id <= lastid; ++id )
	{
		SOLDIERTYPE* pOperator = id;
		if ( CanRelay( pOperator, fSleepersToo ) && SameSquad( pSoldier, pOperator ) && RadioReaches( sMapX, sMapY, pOperator->sSectorX, pOperator->sSectorY ) )
		{
			*psFromX = pOperator->sSectorX;
			*psFromY = pOperator->sSectorY;
			return( VR_MILITIA_REACH_RADIO );
		}
	}

	// from the headquarters
	if ( pSoldier->bAssignment == FACILITY_STRATEGIC_MILITIA_MOVEMENT )
		return( VR_MILITIA_REACH_HQ );

	return( VR_MILITIA_REACH_NONE );
}

static BOOLEAN FindLeader( INT16 sMapX, INT16 sMapY, BOOLEAN fSleepersToo, VR_MILITIA_LEADER* pLeader )
{
	VR_MILITIA_LEADER best;
	memset( &best, 0, sizeof( best ) );

	if ( pLeader )
		*pLeader = best;

	if ( !gGameExternalOptions.fMilitiaStrategicCommand || !gGameExternalOptions.fMilitiaStrategicCommand_MercRequired )
		return( FALSE );

	if ( sMapX < 1 || sMapX > 16 || sMapY < 1 || sMapY > 16 )
		return( FALSE );

	SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID;
	const SoldierID lastid = gTacticalStatus.Team[ OUR_TEAM ].bLastID;
	for ( ; id <= lastid; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( !CanLead( pSoldier, fSleepersToo ) )
			continue;

		INT16 sFromX = 0, sFromY = 0;
		const UINT8 ubReach = HowHeReaches( pSoldier, sMapX, sMapY, fSleepersToo, &sFromX, &sFromY );
		if ( ubReach == VR_MILITIA_REACH_NONE )
			continue;

		// the better leader; of equals the closer one
		const INT32 iLeadership = Leadership( pSoldier );
		if ( !best.pSoldier || iLeadership > best.iLeadership || ( iLeadership == best.iLeadership && ubReach < best.ubReach ) )
		{
			best.pSoldier = pSoldier;
			best.ubReach = ubReach;
			best.sFromX = sFromX;
			best.sFromY = sFromY;
			best.iLeadership = iLeadership;
		}
	}

	if ( pLeader )
		*pLeader = best;

	return( best.pSoldier != NULL );
}

BOOLEAN VRMilitiaLeaderForSector( INT16 sMapX, INT16 sMapY, VR_MILITIA_LEADER* pLeader )
{
	return( FindLeader( sMapX, sMapY, FALSE, pLeader ) );
}

BOOLEAN VRMilitiaCanBeReached( INT16 sMapX, INT16 sMapY )
{
	return( FindLeader( sMapX, sMapY, FALSE, NULL ) );
}

BOOLEAN VRMilitiaReachOf( SOLDIERTYPE* pSoldier, INT16 sMapX, INT16 sMapY, VR_MILITIA_LEADER* pLeader )
{
	memset( pLeader, 0, sizeof( VR_MILITIA_LEADER ) );

	if ( !gGameExternalOptions.fMilitiaStrategicCommand || !gGameExternalOptions.fMilitiaStrategicCommand_MercRequired )
		return( FALSE );

	if ( sMapX < 1 || sMapX > 16 || sMapY < 1 || sMapY > 16 || !CanLead( pSoldier, FALSE ) )
		return( FALSE );

	INT16 sFromX = 0, sFromY = 0;
	const UINT8 ubReach = HowHeReaches( pSoldier, sMapX, sMapY, FALSE, &sFromX, &sFromY );
	if ( ubReach == VR_MILITIA_REACH_NONE )
		return( FALSE );

	pLeader->pSoldier = pSoldier;
	pLeader->ubReach = ubReach;
	pLeader->sFromX = sFromX;
	pLeader->sFromY = sFromY;
	pLeader->iLeadership = Leadership( pSoldier );
	return( TRUE );
}

// ---------------------------------------------------------------------------------------------------------
// The three rules

INT32 VRMilitiaGroupCap( INT32 iLeadership )
{
	return( max( 2, iLeadership / 5 ) );
}

INT32 VRMilitiaOrderDelayHours( INT32 iLeadership, UINT8 ubReach )
{
	// ( 100 - leadership ) / 25, rounded to the nearest hour
	INT32 iHours = ( ( 100 - iLeadership ) * 2 + 25 ) / 50;

	if ( ubReach == VR_MILITIA_REACH_RADIO )
		iHours += 1;
	else if ( ubReach == VR_MILITIA_REACH_HQ )
		iHours += 2;

	return( max( 0, iHours ) );
}

INT32 VRMilitiaRefusalChance( INT32 iEnemies, INT32 iMilitia, INT32 iLeadership )
{
	if ( iMilitia <= 0 || iEnemies <= 0 )
		return( 0 );

	// ( enemies / militia - 0.5 ) x ( 100 - leadership )
	const INT32 iChance = ( ( 2 * iEnemies - iMilitia ) * ( 100 - iLeadership ) ) / ( 2 * iMilitia );

	return( max( 0, min( 90, iChance ) ) );
}

// ---------------------------------------------------------------------------------------------------------
// What V:R remembers: the orders groups are under, and refusals

static INT32 Members( GROUP* pGroup )
{
	if ( !pGroup || !pGroup->pEnemyGroup )
		return( 0 );

	return( pGroup->pEnemyGroup->ubNumAdmins + pGroup->pEnemyGroup->ubNumTroops + pGroup->pEnemyGroup->ubNumElites );
}

static INT32 FindOrder( GROUP* pGroup )
{
	if ( !pGroup || pGroup->usGroupTeam != MILITIA_TEAM || !( pGroup->uiFlags & VR_GROUPFLAG_UNDER_ORDERS ) )
		return( -1 );

	for ( UINT32 uiOrder = 0; uiOrder < gOrders.size(); ++uiOrder )
	{
		if ( gOrders[ uiOrder ].ubGroupID == pGroup->ubGroupID )
			return( (INT32)uiOrder );
	}
	return( -1 );
}

static void ForgetOrder( GROUP* pGroup )
{
	for ( UINT32 uiOrder = 0; uiOrder < gOrders.size(); )
	{
		if ( gOrders[ uiOrder ].ubGroupID == pGroup->ubGroupID )
			gOrders.erase( gOrders.begin() + uiOrder );
		else
			++uiOrder;
	}
	pGroup->uiFlags &= ~VR_GROUPFLAG_UNDER_ORDERS;
}

static void RememberOrder( GROUP* pGroup, ProfileID usLeader, UINT8 ubReach, UINT32 uiSetsOffAt )
{
	ForgetOrder( pGroup );

	MilitiaOrder order = { pGroup->ubGroupID, ubReach, usLeader, uiSetsOffAt };
	gOrders.push_back( order );
	pGroup->uiFlags |= VR_GROUPFLAG_UNDER_ORDERS;
}

// Drops what no longer holds: orders of groups that are gone, refusals that are over.
static void Purge( void )
{
	const UINT32 uiNow = GetWorldTotalMin();

	for ( UINT32 uiOrder = 0; uiOrder < gOrders.size(); )
	{
		GROUP* pGroup = GetGroup( gOrders[ uiOrder ].ubGroupID );
		if ( FindOrder( pGroup ) != (INT32)uiOrder )
			gOrders.erase( gOrders.begin() + uiOrder );
		else
			++uiOrder;
	}

	// a refusal that ends later than one made this minute would end is left from another game
	for ( UINT32 uiRefusal = 0; uiRefusal < gRefusals.size(); )
	{
		if ( gRefusals[ uiRefusal ].uiUntil <= uiNow || gRefusals[ uiRefusal ].uiUntil > uiNow + VR_MILITIA_REFUSAL_MINUTES )
			gRefusals.erase( gRefusals.begin() + uiRefusal );
		else
			++uiRefusal;
	}
}

BOOLEAN VRMilitiaGroupIsCommanders( GROUP* pGroup )
{
	const INT32 iOrder = FindOrder( pGroup );

	return( iOrder >= 0 && ( gOrders[ iOrder ].ubReach & VR_MILITIA_ORDER_COMMANDERS ) != 0 );
}

INT32 VRMilitiaCommanderGroups( ProfileID usLeader )
{
	INT32 iGroups = 0;

	for ( UINT32 uiOrder = 0; uiOrder < gOrders.size(); ++uiOrder )
	{
		if ( gOrders[ uiOrder ].usLeader == usLeader && ( gOrders[ uiOrder ].ubReach & VR_MILITIA_ORDER_COMMANDERS )
			&& FindOrder( GetGroup( gOrders[ uiOrder ].ubGroupID ) ) == (INT32)uiOrder )
			++iGroups;
	}
	return( iGroups );
}

INT32 VRMilitiaHeadingFor( INT16 sMapX, INT16 sMapY )
{
	INT32 iMilitia = 0;

	for ( GROUP* pGroup = gpGroupList; pGroup; pGroup = pGroup->next )
	{
		if ( pGroup->usGroupTeam != MILITIA_TEAM || !pGroup->pEnemyGroup )
			continue;

		// a militia group keeps the waypoints it has passed: the last one is where its way ends
		INT32 iFinalX = pGroup->ubSectorX, iFinalY = pGroup->ubSectorY;
		for ( WAYPOINT* pWaypoint = pGroup->pWaypoints; pWaypoint; pWaypoint = pWaypoint->next )
		{
			iFinalX = pWaypoint->x;
			iFinalY = pWaypoint->y;
		}

		if ( iFinalX == sMapX && iFinalY == sMapY )
			iMilitia += Members( pGroup );
	}
	return( iMilitia );
}

BOOLEAN VRMilitiaGroupOrder( GROUP* pGroup, UINT32* puiSetsOffAt, ProfileID* pusLeader )
{
	const INT32 iOrder = FindOrder( pGroup );
	if ( iOrder < 0 )
		return( FALSE );

	if ( puiSetsOffAt )
		*puiSetsOffAt = gOrders[ iOrder ].uiSetsOffAt;
	if ( pusLeader )
		*pusLeader = gOrders[ iOrder ].usLeader;
	return( TRUE );
}

INT32 VRMilitiaRefusalHoursLeft( INT16 sMapX, INT16 sMapY, ProfileID usLeader )
{
	const UINT32 uiNow = GetWorldTotalMin();
	const UINT8 ubSector = (UINT8)SECTOR( sMapX, sMapY );

	for ( UINT32 uiRefusal = 0; uiRefusal < gRefusals.size(); ++uiRefusal )
	{
		const MilitiaRefusal& refusal = gRefusals[ uiRefusal ];
		if ( refusal.ubSector == ubSector && refusal.usLeader == usLeader && refusal.uiUntil > uiNow && refusal.uiUntil <= uiNow + VR_MILITIA_REFUSAL_MINUTES )
			return( (INT32)( ( refusal.uiUntil - uiNow + 59 ) / 60 ) );
	}
	return( 0 );
}

static void RememberRefusal( INT16 sMapX, INT16 sMapY, ProfileID usLeader )
{
	MilitiaRefusal refusal = { (UINT8)SECTOR( sMapX, sMapY ), 0, usLeader, GetWorldTotalMin() + VR_MILITIA_REFUSAL_MINUTES };
	gRefusals.push_back( refusal );
}

void VRMilitiaTestRoll( INT32 iRoll )
{
	giTestRoll = iRoll;
}

void VRMilitiaCommandHourly( void )
{
	Purge();
}

// ---------------------------------------------------------------------------------------------------------
// An order

static void Say( const CHAR16* szText )
{
	ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, L"%s", szText );
}

// The part of a path that lies ahead of the group. 1.13 does not shorten the path of a militia group as it
// marches, so the sectors it has left are still at the front of it.
static PathStPtr PathAhead( GROUP* pGroup, PathStPtr pPath )
{
	const UINT32 uiHere = (UINT32)CALCULATE_STRATEGIC_INDEX( pGroup->ubSectorX, pGroup->ubSectorY );
	PathStPtr pHead = MoveToBeginningOfPathList( pPath );
	PathStPtr pAhead = pHead;

	for ( PathStPtr pNode = pHead; pNode; pNode = pNode->pNext )
	{
		if ( pNode->uiSectorId == uiHere )
			pAhead = pNode->pNext;
	}
	return( pAhead );
}

// Does the path lead out of the sector the group is in?
static BOOLEAN PathLeadsAway( GROUP* pGroup, PathStPtr pPath )
{
	return( PathAhead( pGroup, pPath ) != NULL );
}

static void LastSectorOfPath( GROUP* pGroup, PathStPtr pPath, INT16* psX, INT16* psY )
{
	*psX = pGroup->ubSectorX;
	*psY = pGroup->ubSectorY;

	for ( PathStPtr pNode = PathAhead( pGroup, pPath ); pNode; pNode = pNode->pNext )
	{
		*psX = (INT16)GET_X_FROM_STRATEGIC_INDEX( pNode->uiSectorId );
		*psY = (INT16)GET_Y_FROM_STRATEGIC_INDEX( pNode->uiSectorId );
	}
}

// The first sector on the path where the player's map shows enemies, and how many are really there.
static INT32 FirstKnownEnemies( GROUP* pGroup, PathStPtr pPath )
{
	for ( PathStPtr pNode = PathAhead( pGroup, pPath ); pNode; pNode = pNode->pNext )
	{
		const INT16 sX = (INT16)GET_X_FROM_STRATEGIC_INDEX( pNode->uiSectorId );
		const INT16 sY = (INT16)GET_Y_FROM_STRATEGIC_INDEX( pNode->uiSectorId );
		if ( sX < 1 || sX > 16 || sY < 1 || sY > 16 )
			continue;

		const INT32 iEnemies = NumNonPlayerTeamMembersInSector( sX, sY, ENEMY_TEAM );
		if ( iEnemies > 0 && WhatPlayerKnowsAboutEnemiesInSector( sX, sY ) != KNOWS_NOTHING )
			return( iEnemies );
	}
	return( 0 );
}

static PathStPtr NewPathNode( INT32 iX, INT32 iY, PathStPtr pTail )
{
	PathStPtr pNode = (PathStPtr)MemAlloc( sizeof( PathSt ) );
	memset( pNode, 0, sizeof( PathSt ) );
	pNode->fSpeed = NORMAL_MVT;
	pNode->uiSectorId = (UINT32)CALCULATE_STRATEGIC_INDEX( iX, iY );
	pNode->uiEta = GetWorldTotalMin();
	pNode->pPrev = pTail;
	if ( pTail )
		pTail->pNext = pNode;
	return( pNode );
}

// The way the group is going by its waypoints, as a path for the map: from the sector it is in, sector by
// sector to each waypoint it has not reached. A militia group keeps the waypoints it has passed and counts
// them off (GROUP::ubNextWaypointID).
static PathStPtr PathFromWaypoints( GROUP* pGroup )
{
	INT32 iX = pGroup->ubSectorX, iY = pGroup->ubSectorY;
	PathStPtr pHead = NewPathNode( iX, iY, NULL );
	PathStPtr pTail = pHead;
	INT32 iPassed = pGroup->ubNextWaypointID;

	for ( WAYPOINT* pWaypoint = pGroup->pWaypoints; pWaypoint; pWaypoint = pWaypoint->next )
	{
		if ( iPassed-- > 0 )
			continue;
		if ( pWaypoint->x < 1 || pWaypoint->x > 16 || pWaypoint->y < 1 || pWaypoint->y > 16 )
			break;

		while ( iX != pWaypoint->x || iY != pWaypoint->y )
		{
			if ( iX != pWaypoint->x )
				iX += ( pWaypoint->x > iX ) ? 1 : -1;
			else
				iY += ( pWaypoint->y > iY ) ? 1 : -1;
			pTail = NewPathNode( iX, iY, pTail );
		}
	}
	return( pHead );
}

// Is the path the way the group is going already?
static BOOLEAN SameWayAsNow( GROUP* pGroup, PathStPtr pPath )
{
	if ( !pGroup->pWaypoints )
		return( FALSE );

	PathStPtr pNow = PathFromWaypoints( pGroup );
	PathStPtr pOld = pNow->pNext;
	PathStPtr pNew = PathAhead( pGroup, pPath );

	while ( pOld && pNew && pOld->uiSectorId == pNew->uiSectorId )
	{
		pOld = pOld->pNext;
		pNew = pNew->pNext;
	}
	const BOOLEAN fSame = ( !pOld && !pNew );

	ClearStrategicPathList( pNow, -1 );
	return( fSame );
}

// Will the militia do it? Says why not in the message log.
// iJudgeAs: 0, or the militia who go together when the group is one of several; -1 if the refusal was decided
// with the first of them.
static INT32 JudgeOrder( GROUP* pGroup, PathStPtr pPath, const VR_MILITIA_LEADER& leader, INT32 iJudgeAs, INT32* piChance )
{
	CHAR16 szText[ 320 ];
	CHAR16 szSector[ 16 ];
	const INT32 iMembers = Members( pGroup );
	const INT32 iCap = VRMilitiaGroupCap( leader.iLeadership );
	const ProfileID usLeader = leader.pSoldier->ubProfile;

	if ( piChance )
		*piChance = 0;

	if ( iMembers > iCap )
	{
		swprintf( szText, 320, VRText( VR_TEXT_MILITIA_TOO_MANY ), leader.pSoldier->GetName(), iCap );
		Say( szText );
		return( VR_MILITIA_ORDER_TOO_MANY );
	}

	const INT32 iEnemies = FirstKnownEnemies( pGroup, pPath );
	if ( iEnemies == 0 || iJudgeAs < 0 )
		return( VR_MILITIA_ORDER_OBEYED );

	GetShortSectorString( pGroup->ubSectorX, pGroup->ubSectorY, szSector );

	const INT32 iHoursLeft = VRMilitiaRefusalHoursLeft( pGroup->ubSectorX, pGroup->ubSectorY, usLeader );
	if ( iHoursLeft > 0 )
	{
		swprintf( szText, 320, VRText( VR_TEXT_MILITIA_REFUSE_AGAIN ), szSector, leader.pSoldier->GetName(), iHoursLeft );
		Say( szText );
		return( VR_MILITIA_ORDER_REFUSED_AGAIN );
	}

	const INT32 iChance = VRMilitiaRefusalChance( iEnemies, max( iMembers, iJudgeAs ), leader.iLeadership );
	if ( piChance )
		*piChance = iChance;

	const INT32 iRoll = ( giTestRoll >= 0 ) ? giTestRoll : (INT32)Random( 100 );
	if ( iRoll < iChance )
	{
		RememberRefusal( pGroup->ubSectorX, pGroup->ubSectorY, usLeader );
		swprintf( szText, 320, VRText( VR_TEXT_MILITIA_REFUSE ), szSector, leader.pSoldier->GetName() );
		Say( szText );
		return( VR_MILITIA_ORDER_REFUSED );
	}

	return( VR_MILITIA_ORDER_OBEYED );
}

// Gives the group its path as 1.13 does, which sends it on its way at once, and then makes the first sector
// of the march longer by the wait: until that is over the group has not left its sector, as with the wait
// for the morning that 1.13 gives militia ordered out at night (InitiateGroupMovementToNextSector).
// fAtHome: the group has not set off yet, whatever 1.13 has noted of an earlier order.
static void StartOnPath( GROUP* pGroup, PathStPtr* ppPath, BOOLEAN fAtHome, UINT32 uiWaitMinutes )
{
	// the sectors the group has left are no part of its way: 1.13 would make waypoints of them. (It drops
	// them itself for a group that stands, mapscreen.cpp, but leaves them for one on the march.)
	*ppPath = ClearStrategicPathListBeforeThisSector( *ppPath, pGroup->ubSectorX, pGroup->ubSectorY, pGroup->ubGroupID );

	if ( fAtHome )
	{
		// forget the march an earlier order began on paper, or 1.13 would keep that one's arrival time
		DeleteStrategicEvent( EVENT_GROUP_ARRIVAL, pGroup->ubGroupID );
		pGroup->fBetweenSectors = FALSE;
	}

	RebuildWayPointsForGroupPath( *ppPath, pGroup->ubGroupID );

	if ( !fAtHome )
		return;

	if ( !pGroup->pWaypoints || !pGroup->fBetweenSectors )
	{
		// no way to go: the group stays. 1.13 gives its militia back to the sector when plotting ends.
		pGroup->fBetweenSectors = FALSE;
		pGroup->ubNextX = pGroup->ubSectorX;
		pGroup->ubNextY = pGroup->ubSectorY;
		pGroup->ubPrevX = 0;
		pGroup->ubPrevY = 0;
		return;
	}

	if ( uiWaitMinutes > 0 )
	{
		DeleteStrategicEvent( EVENT_GROUP_ARRIVAL, pGroup->ubGroupID );
		pGroup->uiTraverseTime += uiWaitMinutes;
		SetGroupArrivalTime( pGroup, pGroup->uiArrivalTime + uiWaitMinutes );
		AddStrategicEvent( EVENT_GROUP_ARRIVAL, pGroup->uiArrivalTime, pGroup->ubGroupID );
	}
}

// The order is obeyed: the group goes, after its leader's delay if it has not set off yet.
// fCommanders: the militia commander's own order, which he speaks of himself (VRMilitiaCommander.cpp).
static void CarryOutOrder( GROUP* pGroup, PathStPtr* ppPath, const VR_MILITIA_LEADER& leader, BOOLEAN fAtHome, UINT32 uiOldSetsOffAt, BOOLEAN fCommanders )
{
	CHAR16 szText[ 320 ];
	CHAR16 szFrom[ 16 ];
	CHAR16 szTo[ 16 ];
	INT16 sToX = 0, sToY = 0;
	const UINT32 uiNow = GetWorldTotalMin();
	const INT32 iDelayHours = fAtHome ? VRMilitiaOrderDelayHours( leader.iLeadership, leader.ubReach ) : 0;

	StartOnPath( pGroup, ppPath, fAtHome, (UINT32)iDelayHours * 60 );

	if ( !pGroup->fBetweenSectors )
	{
		ForgetOrder( pGroup );
		return;
	}

	RememberOrder( pGroup, leader.pSoldier->ubProfile, (UINT8)( leader.ubReach | ( fCommanders ? VR_MILITIA_ORDER_COMMANDERS : 0 ) ),
		fAtHome ? uiNow + (UINT32)iDelayHours * 60 : uiOldSetsOffAt );

	if ( fCommanders )
		return;

	GetShortSectorString( pGroup->ubSectorX, pGroup->ubSectorY, szFrom );
	LastSectorOfPath( pGroup, *ppPath, &sToX, &sToY );
	GetShortSectorString( sToX, sToY, szTo );

	if ( iDelayHours > 0 )
		swprintf( szText, 320, VRText( VR_TEXT_MILITIA_ORDER_DELAYED ), leader.pSoldier->GetName(), Members( pGroup ), szFrom, szTo, iDelayHours );
	else
		swprintf( szText, 320, VRText( VR_TEXT_MILITIA_ORDER ), leader.pSoldier->GetName(), Members( pGroup ), szFrom, szTo );
	Say( szText );
}

void VRMilitiaOrderConfirmed( UINT8 ubGroupID, PathStPtr* ppPath )
{
	GROUP* pGroup = GetGroup( ubGroupID );
	if ( !pGroup || pGroup->usGroupTeam != MILITIA_TEAM )
	{
		RebuildWayPointsForGroupPath( *ppPath, ubGroupID );
		return;
	}

	// has the group set off? 1.13 has it between two sectors from the moment of an order; V:R knows of the wait
	const UINT32 uiNow = GetWorldTotalMin();
	const INT32 iOrder = FindOrder( pGroup );
	const UINT32 uiOldSetsOffAt = ( iOrder >= 0 ) ? gOrders[ iOrder ].uiSetsOffAt : uiNow;
	const BOOLEAN fWaiting = ( iOrder >= 0 && uiOldSetsOffAt > uiNow );
	const BOOLEAN fAtHome = ( !pGroup->fBetweenSectors || fWaiting );

	// the player looked at the group's way and left it as it was: no new order
	if ( SameWayAsNow( pGroup, *ppPath ) )
		return;

	// nothing for the militia to judge: the order is taken back, the group is empty, or the game is set to
	// need no merc for orders
	if ( !PathLeadsAway( pGroup, *ppPath ) || Members( pGroup ) == 0 || !gGameExternalOptions.fMilitiaStrategicCommand_MercRequired )
	{
		StartOnPath( pGroup, ppPath, fAtHome, 0 );
		ForgetOrder( pGroup );
		return;
	}

	// the leader was there when plotting began; he may have gone to sleep or left since
	VR_MILITIA_LEADER leader;
	const BOOLEAN fLeader = VRMilitiaLeaderForSector( pGroup->ubSectorX, pGroup->ubSectorY, &leader );
	if ( !fLeader )
		Say( VRMilitiaNoOrderText( pGroup->ubSectorX, pGroup->ubSectorY, L"" ) );

	if ( !fLeader || JudgeOrder( pGroup, *ppPath, leader, 0, NULL ) != VR_MILITIA_ORDER_OBEYED )
	{
		// nothing changes for the group: it keeps its waypoints, its wait and the order it was under, and the
		// map shows that way again. A new group has none of these: it stays, and 1.13 gives its militia back
		// to the sector when plotting ends (MilitiaplotFinish).
		*ppPath = ClearStrategicPathList( *ppPath, -1 );
		*ppPath = PathFromWaypoints( pGroup );
		return;
	}

	// the player's order, also for a group the commander had sent: it is the player's from here on
	CarryOutOrder( pGroup, ppPath, leader, fAtHome, uiOldSetsOffAt, FALSE );
}

// ---------------------------------------------------------------------------------------------------------
// The order table on the map screen

// One at a time from whichever rank has most left, so that the group keeps the mix it was given.
static void TrimToCap( INT32 iCap, UINT16& usGreens, UINT16& usRegulars, UINT16& usElites )
{
	while ( usGreens + usRegulars + usElites > iCap )
	{
		if ( usGreens >= usRegulars && usGreens >= usElites )
			--usGreens;
		else if ( usRegulars >= usElites )
			--usRegulars;
		else
			--usElites;
	}
}

void VRMilitiaTrimNewGroup( INT16 sMapX, INT16 sMapY, UINT16& usGreens, UINT16& usRegulars, UINT16& usElites )
{
	VR_MILITIA_LEADER leader;
	if ( !VRMilitiaLeaderForSector( sMapX, sMapY, &leader ) )
		return;

	TrimToCap( VRMilitiaGroupCap( leader.iLeadership ), usGreens, usRegulars, usElites );
}

BOOLEAN VRMilitiaGroupMayGrow( GROUP* pGroup, UINT16 usHowMany )
{
	VR_MILITIA_LEADER leader;
	if ( !pGroup || !VRMilitiaLeaderForSector( pGroup->ubSectorX, pGroup->ubSectorY, &leader ) )
		return( TRUE );

	const INT32 iCap = VRMilitiaGroupCap( leader.iLeadership );
	if ( Members( pGroup ) + usHowMany <= iCap )
		return( TRUE );

	CHAR16 szText[ 320 ];
	swprintf( szText, 320, VRText( VR_TEXT_MILITIA_TOO_MANY ), leader.pSoldier->GetName(), iCap );
	Say( szText );
	return( FALSE );
}

const CHAR16* VRMilitiaNoOrderText( INT16 sMapX, INT16 sMapY, const CHAR16* szUsual )
{
	static CHAR16 szText[ 320 ];
	CHAR16 szSector[ 16 ];

	if ( !gGameExternalOptions.fMilitiaStrategicCommand || !gGameExternalOptions.fMilitiaStrategicCommand_MercRequired )
		return( szUsual );

	if ( sMapX < 1 || sMapX > 16 || sMapY < 1 || sMapY > 16 )
		return( szUsual );

	// someone could, if he or his radio operator were awake?
	GetShortSectorString( sMapX, sMapY, szSector );
	swprintf( szText, 320, VRText( FindLeader( sMapX, sMapY, TRUE, NULL ) ? VR_TEXT_MILITIA_NO_REACH_ASLEEP : VR_TEXT_MILITIA_NO_REACH ), szSector );
	return( szText );
}

// the leader, what his orders allow, and two groups that wait: more would run off the map when the table is long
#define VR_MILITIA_LINES_MAX		4
#define VR_MILITIA_LINE_HEIGHT	12

void VRDrawMilitiaOrderLines( INT32 iX, INT32 iY, INT32 iWidth, INT16 sMapX, INT16 sMapY )
{
	VR_MILITIA_LEADER leader;
	if ( !VRMilitiaLeaderForSector( sMapX, sMapY, &leader ) )
		return;

	CHAR16 szLines[ VR_MILITIA_LINES_MAX ][ 128 ];
	CHAR16 szSector[ 16 ];
	INT32 iLines = 0;
	const UINT32 uiNow = GetWorldTotalMin();

	// who is in control, and how his order travels
	if ( leader.ubReach == VR_MILITIA_REACH_RADIO )
	{
		GetShortSectorString( leader.sFromX, leader.sFromY, szSector );
		swprintf( szLines[ iLines++ ], 128, VRText( VR_TEXT_MILITIA_LINE_RADIO ), leader.pSoldier->GetName(), leader.iLeadership, szSector );
	}
	else
	{
		swprintf( szLines[ iLines++ ], 128, VRText( leader.ubReach == VR_MILITIA_REACH_HQ ? VR_TEXT_MILITIA_LINE_HQ : VR_TEXT_MILITIA_LINE_IN_PERSON ),
			leader.pSoldier->GetName(), leader.iLeadership );
	}

	// what an order of his allows
	const INT32 iDelayHours = VRMilitiaOrderDelayHours( leader.iLeadership, leader.ubReach );
	if ( iDelayHours > 0 )
		swprintf( szLines[ iLines++ ], 128, VRText( VR_TEXT_MILITIA_LINE_LIMITS ), VRMilitiaGroupCap( leader.iLeadership ), iDelayHours );
	else
		swprintf( szLines[ iLines++ ], 128, VRText( VR_TEXT_MILITIA_LINE_LIMITS_AT_ONCE ), VRMilitiaGroupCap( leader.iLeadership ) );

	// the groups of this sector that have their order and have not set off
	for ( GROUP* pGroup = gpGroupList; pGroup && iLines < VR_MILITIA_LINES_MAX; pGroup = pGroup->next )
	{
		if ( pGroup->usGroupTeam != MILITIA_TEAM || pGroup->ubSectorX != sMapX || pGroup->ubSectorY != sMapY )
			continue;

		UINT32 uiSetsOffAt = 0;
		if ( VRMilitiaGroupOrder( pGroup, &uiSetsOffAt, NULL ) && uiSetsOffAt > uiNow )
			swprintf( szLines[ iLines++ ], 128, VRText( VR_TEXT_MILITIA_LINE_WAITING ), (INT32)pGroup->ubGroupID, (INT32)( ( uiSetsOffAt - uiNow + 59 ) / 60 ) );
	}

	SaveFontSettings();
	SetFont( FONT10ARIAL );
	SetFontForeground( FONT_FCOLOR_WHITE );
	SetFontBackground( FONT_MCOLOR_BLACK );

	// the table's own colour, from just under its last line
	ColorFillVideoSurfaceArea( FRAME_BUFFER, iX, iY - 2, iX + iWidth, iY + iLines * VR_MILITIA_LINE_HEIGHT + 2, Get16BPPColor( FROMRGB( 50, 50, 50 ) ) );
	ColorFillVideoSurfaceArea( FRAME_BUFFER, iX, iY - 2, iX + iWidth, iY - 1, Get16BPPColor( FROMRGB( 255, 255, 255 ) ) );

	for ( INT32 iLine = 0; iLine < iLines; ++iLine )
		mprintf( iX + 2, iY + 1 + iLine * VR_MILITIA_LINE_HEIGHT, L"%s", szLines[ iLine ] );

	RestoreFontSettings();
}

// ---------------------------------------------------------------------------------------------------------
// An order given without the map screen

// A free place in 1.13's list of militia paths (the cleaning-up MilitiaPlotStart does first is left to it).
static INT32 FreePathSlot( void )
{
	for ( INT32 iSlot = 0; iSlot < MILITIA_PATROLS_MAX; ++iSlot )
	{
		if ( gMilitiaPath[ iSlot ].sGroupid > -1 && !GetGroup( (UINT8)gMilitiaPath[ iSlot ].sGroupid ) )
			gMilitiaPath[ iSlot ].sGroupid = -1;

		if ( gMilitiaPath[ iSlot ].sGroupid < 0 )
			return( iSlot );
	}
	return( -1 );
}

BOOLEAN VRMilitiaPathAvoids( INT32 iStrategicIndex, INT32 iDestination )
{
	if ( !gfPathAvoidsKnownEnemies || iStrategicIndex == iDestination )
		return( FALSE );

	const INT16 sX = (INT16)GET_X_FROM_STRATEGIC_INDEX( iStrategicIndex );
	const INT16 sY = (INT16)GET_Y_FROM_STRATEGIC_INDEX( iStrategicIndex );
	if ( sX < 1 || sX > 16 || sY < 1 || sY > 16 )
		return( FALSE );

	return( NumNonPlayerTeamMembersInSector( sX, sY, ENEMY_TEAM ) > 0 && WhatPlayerKnowsAboutEnemiesInSector( sX, sY ) != KNOWS_NOTHING );
}

// The minute the group gets to the end of its path: the first sector as the game has it down, with every
// wait, and the game's march time for each sector after it.
static UINT32 MarchEndsAt( GROUP* pGroup, PathStPtr pPath )
{
	UINT32 uiTime = pGroup->uiArrivalTime;

	for ( PathStPtr pNode = PathAhead( pGroup, pPath ); pNode && pNode->pNext; pNode = pNode->pNext )
	{
		const INT32 iX = GET_X_FROM_STRATEGIC_INDEX( pNode->uiSectorId ), iY = GET_Y_FROM_STRATEGIC_INDEX( pNode->uiSectorId );
		const INT32 iNextX = GET_X_FROM_STRATEGIC_INDEX( pNode->pNext->uiSectorId ), iNextY = GET_Y_FROM_STRATEGIC_INDEX( pNode->pNext->uiSectorId );
		const UINT8 ubDirection = (UINT8)( ( iNextY < iY ) ? NORTH_STRATEGIC_MOVE : ( iNextX > iX ) ? EAST_STRATEGIC_MOVE :
			( iNextY > iY ) ? SOUTH_STRATEGIC_MOVE : WEST_STRATEGIC_MOVE );
		const INT32 iMinutes = GetSectorMvtTimeForGroup( (UINT8)SECTOR( iX, iY ), ubDirection, pGroup );

		if ( iMinutes > 0 && iMinutes < 100000 )
			uiTime += (UINT32)iMinutes;
	}
	return( uiTime );
}

UINT8 VRMilitiaIssueOrder( INT16 sFromX, INT16 sFromY, INT16 sToX, INT16 sToY, UINT16 usGreens, UINT16 usRegulars, UINT16 usElites, INT32* piResult, INT32* piChance )
{
	VR_MILITIA_LEADER leader;
	VR_MILITIA_ORDER order;

	memset( &order, 0, sizeof( order ) );
	order.sFromX = sFromX;
	order.sFromY = sFromY;
	order.sToX = sToX;
	order.sToY = sToY;
	order.usGreens = usGreens;
	order.usRegulars = usRegulars;
	order.usElites = usElites;

	if ( piResult )
		*piResult = VR_MILITIA_ORDER_NO_LEADER;
	if ( piChance )
		*piChance = 0;

	if ( !VRMilitiaLeaderForSector( sFromX, sFromY, &leader ) )
		return( 0 );

	const UINT8 ubGroupID = VRMilitiaIssueOrderBy( leader, &order );

	if ( piResult )
		*piResult = order.iResult;
	if ( piChance )
		*piChance = order.iChance;
	return( ubGroupID );
}

UINT8 VRMilitiaIssueOrderBy( const VR_MILITIA_LEADER& leader, VR_MILITIA_ORDER* pOrder )
{
	INT32 iResult = VR_MILITIA_ORDER_OBEYED;
	INT32 iChance = 0;
	UINT8 ubGroupID = 0;
	const INT16 sFromX = pOrder->sFromX, sFromY = pOrder->sFromY, sToX = pOrder->sToX, sToY = pOrder->sToY;
	UINT16 usGreens = pOrder->usGreens, usRegulars = pOrder->usRegulars, usElites = pOrder->usElites;
	INT32* piResult = &pOrder->iResult;
	INT32* piChance = &pOrder->iChance;

	pOrder->iResult = VR_MILITIA_ORDER_NO_PATH;
	pOrder->iChance = 0;
	pOrder->iSent = 0;
	pOrder->iDelayHours = 0;
	pOrder->uiArrives = 0;

	if ( sFromX < 1 || sFromX > 16 || sFromY < 1 || sFromY > 16 || sToX < 1 || sToX > 16 || sToY < 1 || sToY > 16 || ( sFromX == sToX && sFromY == sToY ) )
		return( 0 );

	if ( !leader.pSoldier )
	{
		*piResult = VR_MILITIA_ORDER_NO_LEADER;
		return( 0 );
	}

	// no more than stand there, and no more than the leader can send
	usGreens = min( usGreens, MilitiaInSectorOfRankStationary( sFromX, sFromY, GREEN_MILITIA ) );
	usRegulars = min( usRegulars, MilitiaInSectorOfRankStationary( sFromX, sFromY, REGULAR_MILITIA ) );
	usElites = min( usElites, MilitiaInSectorOfRankStationary( sFromX, sFromY, ELITE_MILITIA ) );
	TrimToCap( VRMilitiaGroupCap( leader.iLeadership ), usGreens, usRegulars, usElites );
	if ( usGreens + usRegulars + usElites == 0 )
	{
		*piResult = VR_MILITIA_ORDER_NO_MILITIA;
		return( 0 );
	}

	const INT32 iSlot = FreePathSlot();
	if ( iSlot < 0 )
		return( 0 );

	// the group and the start of its path, as MilitiaPlotStart sets them up (Strategic/mapscreen.cpp)
	GROUP* pGroup = CreateNewMilitiaGroupDepartingFromSector( SECTOR( sFromX, sFromY ), usGreens, usRegulars, usElites );
	if ( !pGroup )
		return( 0 );

	StrategicRemoveMilitiaFromSector( sFromX, sFromY, GREEN_MILITIA, usGreens );
	StrategicRemoveMilitiaFromSector( sFromX, sFromY, REGULAR_MILITIA, usRegulars );
	StrategicRemoveMilitiaFromSector( sFromX, sFromY, ELITE_MILITIA, usElites );

	ubGroupID = pGroup->ubGroupID;

	PathStPtr pPath = NewPathNode( sFromX, sFromY, NULL );

	gMilitiaPath[ iSlot ].sGroupid = ubGroupID;

	// the way there, as a click on the map plots it (PlotPathForMilitia, Strategic/Map Screen Interface Map.cpp);
	// the game's shortest way may lead through enemies, which a click of the player's can see and a commander must
	gfPathAvoidsKnownEnemies = pOrder->fCommanders;
	pPath = AppendStrategicPath( MoveToBeginningOfPathList( BuildAStrategicPath( NULL, (INT16)CALCULATE_STRATEGIC_INDEX( sFromX, sFromY ),
		(INT16)CALCULATE_STRATEGIC_INDEX( sToX, sToY ), ubGroupID, TRUE ) ), pPath );
	gfPathAvoidsKnownEnemies = FALSE;
	pPath = MoveToBeginningOfPathList( pPath );
	gMilitiaPath[ iSlot ].path = pPath;

	if ( !PathLeadsAway( pGroup, pPath ) )
		iResult = VR_MILITIA_ORDER_NO_PATH;
	else
		iResult = JudgeOrder( pGroup, pPath, leader, pOrder->iJudgeAs, &iChance );

	*piResult = iResult;
	*piChance = iChance;

	if ( iResult != VR_MILITIA_ORDER_OBEYED )
	{
		// they stay: the militia go back to the sector and the group is gone
		gMilitiaPath[ iSlot ].path = ClearStrategicPathList( gMilitiaPath[ iSlot ].path, ubGroupID );
		DissolveMilitiaGroup( ubGroupID );
		gMilitiaPath[ iSlot ].sGroupid = -1;
		return( 0 );
	}

	// an order that has to be there by a certain minute is the commander's, who speaks of it himself: the
	// line of a plain order would be out before it is known whether they go
	CarryOutOrder( pGroup, &gMilitiaPath[ iSlot ].path, leader, TRUE, GetWorldTotalMin(), pOrder->fCommanders || pOrder->uiArriveBy != 0 );
	if ( pGroup->fBetweenSectors )
	{
		pOrder->uiArrives = MarchEndsAt( pGroup, gMilitiaPath[ iSlot ].path );
		if ( pOrder->uiArriveBy != 0 && pOrder->uiArrives > pOrder->uiArriveBy )
			*piResult = VR_MILITIA_ORDER_TOO_LATE;
	}
	else
	{
		// the game found no way for them to start on
		*piResult = VR_MILITIA_ORDER_NO_PATH;
	}

	if ( *piResult != VR_MILITIA_ORDER_OBEYED )
	{
		ForgetOrder( pGroup );
		gMilitiaPath[ iSlot ].path = ClearStrategicPathList( gMilitiaPath[ iSlot ].path, ubGroupID );
		DissolveMilitiaGroup( ubGroupID );
		gMilitiaPath[ iSlot ].sGroupid = -1;
		return( 0 );
	}

	pOrder->iSent = Members( pGroup );
	pOrder->iDelayHours = VRMilitiaOrderDelayHours( leader.iLeadership, leader.ubReach );
	return( ubGroupID );
}

// ---------------------------------------------------------------------------------------------------------
// The save game: a count and the orders, a count and the refusals

static BOOLEAN WriteBlock( HWFILE hFile, void* pData, UINT32 uiSize )
{
	UINT32 uiWritten = 0;
	FileWrite( hFile, pData, uiSize, &uiWritten );
	return( uiWritten == uiSize );
}

BOOLEAN VRSaveMilitiaCommand( HWFILE hFile )
{
	Purge();

	UINT32 uiCount = (UINT32)gOrders.size();
	if ( !WriteBlock( hFile, &uiCount, sizeof( uiCount ) ) )
		return( FALSE );
	for ( UINT32 uiOrder = 0; uiOrder < uiCount; ++uiOrder )
	{
		if ( !WriteBlock( hFile, &gOrders[ uiOrder ], sizeof( MilitiaOrder ) ) )
			return( FALSE );
	}

	uiCount = (UINT32)gRefusals.size();
	if ( !WriteBlock( hFile, &uiCount, sizeof( uiCount ) ) )
		return( FALSE );
	for ( UINT32 uiRefusal = 0; uiRefusal < uiCount; ++uiRefusal )
	{
		if ( !WriteBlock( hFile, &gRefusals[ uiRefusal ], sizeof( MilitiaRefusal ) ) )
			return( FALSE );
	}
	return( TRUE );
}

BOOLEAN VRLoadMilitiaCommand( CHAR8** ppBuffer )
{
	gOrders.clear();
	gRefusals.clear();

	// saves from before militia command hold nothing for it
	if ( gubVRLoadingSaveGameVersion < VR_SAVE_MILITIA_COMMAND )
		return( TRUE );

	UINT32 uiCount = 0;
	if ( !LoadDataFromBuffer( &uiCount, *ppBuffer, sizeof( uiCount ), "V:R militia order count" ) )
		return( FALSE );
	if ( uiCount > 256 )
		return( FALSE );
	for ( UINT32 uiOrder = 0; uiOrder < uiCount; ++uiOrder )
	{
		MilitiaOrder order;
		if ( !LoadDataFromBuffer( &order, *ppBuffer, sizeof( order ), "V:R militia order" ) )
			return( FALSE );
		gOrders.push_back( order );
	}

	if ( !LoadDataFromBuffer( &uiCount, *ppBuffer, sizeof( uiCount ), "V:R militia refusal count" ) )
		return( FALSE );
	if ( uiCount > 65536 )
		return( FALSE );
	for ( UINT32 uiRefusal = 0; uiRefusal < uiCount; ++uiRefusal )
	{
		MilitiaRefusal refusal;
		if ( !LoadDataFromBuffer( &refusal, *ppBuffer, sizeof( refusal ), "V:R militia refusal" ) )
			return( FALSE );
		gRefusals.push_back( refusal );
	}
	return( TRUE );
}

// ---------------------------------------------------------------------------------------------------------
// The test step (VRTest.h)

// 1.13's own, with no header that declares it (Strategic/Strategic AI.cpp; Auto Resolve.cpp declares it the same way)
extern void ClearPreviousAIGroupAssignment( GROUP *pGroup );

static const char* ReachName( UINT8 ubReach )
{
	switch ( ubReach )
	{
		case VR_MILITIA_REACH_IN_PERSON:	return( "in person" );
		case VR_MILITIA_REACH_RADIO:		return( "by radio" );
		case VR_MILITIA_REACH_HQ:			return( "from the headquarters" );
	}
	return( "not at all" );
}

static const char* ResultName( INT32 iResult )
{
	switch ( iResult )
	{
		case VR_MILITIA_ORDER_OBEYED:			return( "OBEYED" );
		case VR_MILITIA_ORDER_REFUSED:			return( "REFUSED" );
		case VR_MILITIA_ORDER_REFUSED_AGAIN:	return( "REFUSED AGAIN" );
		case VR_MILITIA_ORDER_TOO_MANY:			return( "TOO MANY" );
		case VR_MILITIA_ORDER_NO_LEADER:		return( "NO LEADER" );
		case VR_MILITIA_ORDER_NO_MILITIA:		return( "NO MILITIA" );
		case VR_MILITIA_ORDER_TOO_LATE:			return( "TOO LATE" );
	}
	return( "NO PATH" );
}

const char* VRMilitiaOrderResultName( INT32 iResult )
{
	return( ResultName( iResult ) );
}

static BOOLEAN GoodSector( INT32 iX, INT32 iY )
{
	return( iX >= 1 && iX <= 16 && iY >= 1 && iY <= 16 );
}

static void TestWriteGroup( GROUP* pGroup, VRMilitiaLog Log )
{
	const UINT32 uiNow = GetWorldTotalMin();
	UINT32 uiSetsOffAt = 0;
	ProfileID usLeader = 0;
	const BOOLEAN fUnderOrders = VRMilitiaGroupOrder( pGroup, &uiSetsOffAt, &usLeader );
	INT32 iFinalX = pGroup->ubSectorX, iFinalY = pGroup->ubSectorY;

	for ( WAYPOINT* pWaypoint = pGroup->pWaypoints; pWaypoint; pWaypoint = pWaypoint->next )
	{
		iFinalX = pWaypoint->x;
		iFinalY = pWaypoint->y;
	}

	Log( "  group %d: %d green, %d regular, %d elite; in (%d, %d), next (%d, %d), final (%d, %d); on the march %d, next sector in %d min of %u; under orders %d, leader %d, the commander's own %d, waits %d min more",
		(INT32)pGroup->ubGroupID, (INT32)pGroup->pEnemyGroup->ubNumAdmins, (INT32)pGroup->pEnemyGroup->ubNumTroops, (INT32)pGroup->pEnemyGroup->ubNumElites,
		(INT32)pGroup->ubSectorX, (INT32)pGroup->ubSectorY, (INT32)pGroup->ubNextX, (INT32)pGroup->ubNextY, iFinalX, iFinalY,
		(INT32)pGroup->fBetweenSectors, pGroup->fBetweenSectors ? (INT32)pGroup->uiArrivalTime - (INT32)uiNow : -1, pGroup->uiTraverseTime,
		(INT32)fUnderOrders, fUnderOrders ? (INT32)usLeader : -1, (INT32)VRMilitiaGroupIsCommanders( pGroup ),
		( fUnderOrders && uiSetsOffAt > uiNow ) ? (INT32)( uiSetsOffAt - uiNow ) : 0 );
}

static void TestReport( INT16 sX, INT16 sY, const char* szLabel, VRMilitiaLog Log )
{
	VR_MILITIA_LEADER leader;

	Log( "MILITIA %s: sector (%d, %d) at minute %u: standing %d green, %d regular, %d elite; enemies %d, the player knows %d",
		szLabel, (INT32)sX, (INT32)sY, GetWorldTotalMin(),
		(INT32)MilitiaInSectorOfRankStationary( sX, sY, GREEN_MILITIA ), (INT32)MilitiaInSectorOfRankStationary( sX, sY, REGULAR_MILITIA ),
		(INT32)MilitiaInSectorOfRankStationary( sX, sY, ELITE_MILITIA ),
		(INT32)NumNonPlayerTeamMembersInSector( sX, sY, ENEMY_TEAM ), (INT32)WhatPlayerKnowsAboutEnemiesInSector( sX, sY ) );

	if ( VRMilitiaLeaderForSector( sX, sY, &leader ) )
	{
		Log( "  leader: profile %d, %s, his order comes from (%d, %d); leadership %d, up to %d per order, sets off in %d h; refused him for %d h more",
			(INT32)leader.pSoldier->ubProfile, ReachName( leader.ubReach ), (INT32)leader.sFromX, (INT32)leader.sFromY, leader.iLeadership,
			VRMilitiaGroupCap( leader.iLeadership ), VRMilitiaOrderDelayHours( leader.iLeadership, leader.ubReach ),
			VRMilitiaRefusalHoursLeft( sX, sY, leader.pSoldier->ubProfile ) );
	}
	else
	{
		Log( "  leader: NONE; someone asleep could lead %d", (INT32)FindLeader( sX, sY, TRUE, NULL ) );
	}
	Log( "  the game lets the player order them %d", (INT32)CanGiveStrategicMilitiaMoveOrder( sX, sY ) );

	for ( GROUP* pGroup = gpGroupList; pGroup; pGroup = pGroup->next )
	{
		if ( pGroup->usGroupTeam == MILITIA_TEAM && pGroup->pEnemyGroup && pGroup->ubSectorX == sX && pGroup->ubSectorY == sY )
			TestWriteGroup( pGroup, Log );
	}
}

void VRMilitiaTest( const char* szLine, VRMilitiaLog Log )
{
	char szWhat[ 32 ] = "";
	char szLabel[ 64 ] = "";
	INT32 iA = 0, iB = 0, iC = 0, iD = 0, iE = 0;

	if ( sscanf( szLine, "%31s", szWhat ) != 1 )
	{
		Log( "MILITIA: nothing to do" );
		return;
	}
	const char* szRest = szLine + strlen( szWhat );

	if ( !strcmp( szWhat, "report" ) )
	{
		if ( sscanf( szRest, "%d %d %63s", &iA, &iB, szLabel ) < 2 || !GoodSector( iA, iB ) )
			Log( "MILITIA report: needs a column and a row" );
		else
			TestReport( (INT16)iA, (INT16)iB, szLabel, Log );
	}
	else if ( !strcmp( szWhat, "add" ) )
	{
		if ( sscanf( szRest, "%d %d %d %d %d", &iA, &iB, &iC, &iD, &iE ) != 5 || !GoodSector( iA, iB ) )
			Log( "MILITIA add: needs a column, a row and three counts" );
		else
		{
			StrategicAddMilitiaToSector( (INT16)iA, (INT16)iB, GREEN_MILITIA, (UINT16)iC );
			StrategicAddMilitiaToSector( (INT16)iA, (INT16)iB, REGULAR_MILITIA, (UINT16)iD );
			StrategicAddMilitiaToSector( (INT16)iA, (INT16)iB, ELITE_MILITIA, (UINT16)iE );
			Log( "MILITIA add: (%d, %d) got %d green, %d regular, %d elite", iA, iB, iC, iD, iE );
		}
	}
	else if ( !strcmp( szWhat, "enemies" ) )
	{
		// for a test only: a garrison of plain troops that the player's map shows, and no enemy group in the
		// sector (taken away the way 1.13's own cheat does it, EliminateAllEnemies in Strategic/Auto Resolve.cpp)
		if ( sscanf( szRest, "%d %d %d", &iA, &iB, &iC ) != 3 || !GoodSector( iA, iB ) || iC < 0 || iC > 255 )
			Log( "MILITIA enemies: needs a column, a row and a count" );
		else
		{
			SECTORINFO& sector = SectorInfo[ SECTOR( iA, iB ) ];
			sector.ubNumAdmins = 0;
			sector.ubNumElites = 0;
			sector.ubNumRobots = 0;
			sector.ubNumJeeps = 0;
			sector.ubNumTanks = 0;
			sector.ubNumTroops = (UINT16)iC;

			INT32 iGroupsGone = 0;
			for ( GROUP* pGroup = gpGroupList; pGroup; )
			{
				GROUP* pNext = pGroup->next;
				if ( pGroup->usGroupTeam == ENEMY_TEAM && pGroup->ubSectorX == iA && pGroup->ubSectorY == iB && pGroup->ubSectorZ == 0 )
				{
					ClearPreviousAIGroupAssignment( pGroup );
					RemovePGroup( pGroup );
					++iGroupsGone;
				}
				pGroup = pNext;
			}
			if ( iC > 0 )
				sector.uiFlags |= SF_PLAYER_KNOWS_ENEMIES_ARE_HERE;
			else
				sector.uiFlags &= ~SF_PLAYER_KNOWS_ENEMIES_ARE_HERE;
			Log( "MILITIA enemies: (%d, %d) now holds %d, %d enemy groups taken away; the player knows %d", iA, iB,
				(INT32)NumNonPlayerTeamMembersInSector( (INT16)iA, (INT16)iB, ENEMY_TEAM ), iGroupsGone, (INT32)WhatPlayerKnowsAboutEnemiesInSector( (INT16)iA, (INT16)iB ) );
		}
	}
	else if ( !strcmp( szWhat, "order" ) )
	{
		if ( sscanf( szRest, "%d %d %d %d %d", &iA, &iB, &iC, &iD, &iE ) != 5 || !GoodSector( iA, iB ) || !GoodSector( iC, iD ) || iE < 1 )
			Log( "MILITIA order: needs the sector they stand in, the sector to go to and a count" );
		else
		{
			// the count from the lowest rank up
			const UINT16 usGreens = (UINT16)min( iE, (INT32)MilitiaInSectorOfRankStationary( (INT16)iA, (INT16)iB, GREEN_MILITIA ) );
			const UINT16 usRegulars = (UINT16)min( iE - usGreens, (INT32)MilitiaInSectorOfRankStationary( (INT16)iA, (INT16)iB, REGULAR_MILITIA ) );
			const UINT16 usElites = (UINT16)min( iE - usGreens - usRegulars, (INT32)MilitiaInSectorOfRankStationary( (INT16)iA, (INT16)iB, ELITE_MILITIA ) );
			INT32 iResult = 0, iChance = 0;
			const UINT8 ubGroupID = VRMilitiaIssueOrder( (INT16)iA, (INT16)iB, (INT16)iC, (INT16)iD, usGreens, usRegulars, usElites, &iResult, &iChance );

			Log( "MILITIA order: %d from (%d, %d) to (%d, %d): %s, chance of refusal %d; group %d", iE, iA, iB, iC, iD, ResultName( iResult ), iChance, (INT32)ubGroupID );
			GROUP* pGroup = ubGroupID ? GetGroup( ubGroupID ) : NULL;
			if ( pGroup && pGroup->pEnemyGroup )
				TestWriteGroup( pGroup, Log );
		}
	}
	else if ( !strcmp( szWhat, "lead" ) || !strcmp( szWhat, "radio" ) || !strcmp( szWhat, "hq" ) )
	{
		const INT32 iRead = sscanf( szRest, "%d %d", &iA, &iB );
		SOLDIERTYPE* pMerc = ( iRead >= 1 && iA >= 0 && iA < NUM_PROFILES ) ? FindSoldierByProfileID( (ProfileID)iA, TRUE ) : NULL;

		if ( !pMerc )
			Log( "MILITIA %s: profile %d is not on the team", szWhat, iA );
		else if ( !strcmp( szWhat, "lead" ) )
		{
			// for a test only: his leadership, on the soldier and in his profile
			if ( iRead < 2 || iB < 0 || iB > 100 )
				Log( "MILITIA lead: needs a profile and a leadership" );
			else
			{
				pMerc->stats.bLeadership = (INT8)iB;
				gMercProfiles[ iA ].bLeadership = (INT8)iB;
				Log( "MILITIA lead: profile %d has leadership %d, in effect %d", iA, iB, Leadership( pMerc ) );
			}
		}
		else if ( !strcmp( szWhat, "radio" ) )
		{
			// for a test only: the first radio set in the item list, where 1.13 looks for it
			UINT16 usRadio = 0;
			for ( UINT32 uiItem = 1; uiItem < gMAXITEMS_READ && !usRadio; ++uiItem )
			{
				if ( HasItemFlag( (UINT16)uiItem, RADIO_SET ) )
					usRadio = (UINT16)uiItem;
			}

			if ( !usRadio )
				Log( "MILITIA radio: no item is a radio set" );
			else
			{
				OBJECTTYPE radio;
				CreateItem( usRadio, 100, &radio );
				if ( UsingNewInventorySystem() )
					pMerc->inv[ CPACKPOCKPOS ] = radio;
				else
					AutoPlaceObject( pMerc, &radio, FALSE );
				Log( "MILITIA radio: profile %d carries item %d; he can use a radio %d", iA, (INT32)usRadio, (INT32)pMerc->CanUseRadio( FALSE ) );
			}
		}
		else
		{
			// for a test only: the job is set without the facility's entry rule or its sector
			static INT8 bOldAssignment = 0;
			if ( iRead >= 2 && iB )
			{
				if ( pMerc->bAssignment != FACILITY_STRATEGIC_MILITIA_MOVEMENT )
					bOldAssignment = pMerc->bAssignment;
				pMerc->bAssignment = FACILITY_STRATEGIC_MILITIA_MOVEMENT;
			}
			else if ( pMerc->bAssignment == FACILITY_STRATEGIC_MILITIA_MOVEMENT )
				pMerc->bAssignment = bOldAssignment;
			Log( "MILITIA hq: profile %d has assignment %d; the headquarters is staffed %d", iA, (INT32)pMerc->bAssignment, (INT32)MercStaffsMilitaryHQ() );
		}
	}
	else if ( !strcmp( szWhat, "roll" ) )
	{
		if ( sscanf( szRest, "%d", &iA ) != 1 || iA < -1 || iA > 99 )
			Log( "MILITIA roll: needs 0 to 99, or -1" );
		else
		{
			VRMilitiaTestRoll( iA );
			Log( "MILITIA roll: the next rolls are %d", iA );
		}
	}
	else if ( !strcmp( szWhat, "numbers" ) )
	{
		// the three rules as numbers: leadership, enemies, militia
		if ( sscanf( szRest, "%d %d %d", &iA, &iB, &iC ) != 3 )
			Log( "MILITIA numbers: needs a leadership, enemies and militia" );
		else
			Log( "MILITIA numbers: leadership %d: up to %d per order; sets off in %d h in person, %d h by radio, %d h from the headquarters; %d enemies against %d militia: refusal %d",
				iA, VRMilitiaGroupCap( iA ), VRMilitiaOrderDelayHours( iA, VR_MILITIA_REACH_IN_PERSON ), VRMilitiaOrderDelayHours( iA, VR_MILITIA_REACH_RADIO ),
				VRMilitiaOrderDelayHours( iA, VR_MILITIA_REACH_HQ ), iB, iC, VRMilitiaRefusalChance( iB, iC, iA ) );
	}
	else if ( !VRMilitiaCommanderTest( szLine, Log ) )
	{
		Log( "MILITIA: no such step '%s'", szWhat );
	}
}
