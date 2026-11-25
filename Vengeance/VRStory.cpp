#include "VRStory.h"
#include "VRConman.h"
#include "VRFacts.h"
#include "VRMendax.h"
#include "VRRoles.h"
#include "VRSpecialEnemies.h"

void VRUpdateComputedFact( UINT16 usFact, ProfileID ubProfileID )
{
	VRConmanUpdateComputedFact( usFact );
	VRRolesUpdateComputedFact( usFact );
	VRFactsUpdateComputedFact( usFact, ubProfileID );
}

BOOLEAN VRHandleNPCDoAction( ProfileID ubTargetNPC, UINT16 usActionCode, UINT8 ubQuoteNum )
{
	(void)ubQuoteNum;

	return( VRConmanDoAction( ubTargetNPC, usActionCode ) || VRMendaxDoAction( ubTargetNPC, usActionCode ) ||
			VRRolesDoAction( ubTargetNPC, usActionCode ) );
}

void VRBeforeEscortStarts( ProfileID ubProfile )
{
	VRConmanBeforeEscortStarts( ubProfile );
}

void VRNPCNowEscorted( ProfileID ubProfile )
{
	VRConmanNowEscorted( ubProfile );
}

void VRSoldierFirstSeesPlayerSide( SOLDIERTYPE* pViewer, SOLDIERTYPE* pSeen )
{
	VRConmanSeenBy( pViewer, pSeen );
	VRSpecialEnemySeesPlayer( pViewer );
	VRRolesSeesPlayer( pViewer );
}

void VRTeamTurnBegins( UINT8 ubTeam )
{
	VRConmanTeamTurnBegins( ubTeam );
}

BOOLEAN VRCannotMoveStrategically( const SOLDIERTYPE* pSoldier )
{
	return( VRConmanCannotMoveStrategically( pSoldier ) );
}

BOOLEAN VRTakesItemsWhileHostile( ProfileID ubNPC )
{
	return( VRConmanBuyerTakesItemsWhileHostile( ubNPC ) );
}

void VRSoldierDied( const SOLDIERTYPE* pSoldier )
{
	VRConmanSoldierDied( pSoldier );
}

void VRProgressRises( UINT8 ubCurrentProgress, UINT8 ubHighestBefore )
{
	VRRolesProgressRises( ubCurrentProgress, ubHighestBefore );
}

void VRPlayerLeavesTeam( SOLDIERTYPE* pSoldier )
{
	VRRolesPlayerLeavesTeam( pSoldier );
}

void VRCivilianDied( SOLDIERTYPE* pSoldier )
{
	VRRolesCivilianDied( pSoldier );
}

BOOLEAN VRNPCSystemEvent( UINT32 uiEvent )
{
	return( VRRolesNPCSystemEvent( uiEvent ) );
}

BOOLEAN VRAttackedNPCReacts( SOLDIERTYPE* pTarget )
{
	return( VRMendaxAttacked( pTarget ) );
}

void VREarlyMorning( void )
{
	VRRolesEarlyMorning();
}

void VRVictoryInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ )
{
	VRRolesVictoryInSector( sSectorX, sSectorY, sSectorZ );
}

void VRHourlyUpdate( void )
{
	// one email an hour, as in the old executable: Weekly Leaks waits when Rajeev has just written
	if ( !VRConmanHourlyUpdate() )
		VRMendaxHourlyUpdate();
}
