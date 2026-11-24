#include "VRCivSides.h"
#include "VRCivGroups.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "Animation Data.h"

BOOLEAN VRIsOwnSide( INT8 bSide )
{
	return( bSide > LAST_TEAM );
}

BOOLEAN VRAreTeamMates( const SOLDIERTYPE* pMe, const SOLDIERTYPE* pThem )
{
	if ( pMe->bTeam != pThem->bTeam )
		return( FALSE );

	if ( pMe->bSide == pThem->bSide )
		return( TRUE );

	// same team, different sides: comrades all the same, unless one of them is in a
	// group with a side of its own
	return( !VRIsOwnSide( pMe->bSide ) && !VRIsOwnSide( pThem->bSide ) );
}

BOOLEAN VRTeamHasOwnSides( INT8 bTeam )
{
	// only civilian groups get a side of their own
	if ( bTeam != CIV_TEAM )
		return( FALSE );

	for ( SoldierID id = gTacticalStatus.Team[ bTeam ].bFirstID; id <= gTacticalStatus.Team[ bTeam ].bLastID; ++id )
	{
		const SOLDIERTYPE* pSoldier = id;
		if ( pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife && VRIsOwnSide( pSoldier->bSide ) )
			return( TRUE );
	}
	return( FALSE );
}

void VRCivGroupMemberTurnedHostile( const SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->ubCivilianGroup == VR_CIA_STANLEY_GROUP )
		CivilianGroupChangesSides( VR_CIA_OPERATIVES_GROUP );
	else if ( pSoldier->ubCivilianGroup == VR_TRACONA_DRAGON_GROUP )
		CivilianGroupChangesSides( VR_TRACONA_OPERATIVES_GROUP );
}

void VRMakeCivGroupFriendly( UINT8 ubCivilianGroup )
{
	gTacticalStatus.fCivGroupHostile[ ubCivilianGroup ] = CIV_GROUP_NEUTRAL;

	for ( SoldierID id = gTacticalStatus.Team[ CIV_TEAM ].bFirstID; id <= gTacticalStatus.Team[ CIV_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife &&
			 pSoldier->ubCivilianGroup == ubCivilianGroup && pSoldier->ubBodyType != COW && !pSoldier->aiData.bNeutral )
		{
			SetSoldierNeutral( pSoldier );
		}
	}
}
