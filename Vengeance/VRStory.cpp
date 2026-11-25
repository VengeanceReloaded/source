#include "VRStory.h"
#include "VRConman.h"
#include "VRSpecialEnemies.h"

void VRUpdateComputedFact( UINT16 usFact, ProfileID ubProfileID )
{
	(void)ubProfileID;	// no V:R fact depends on who is asking yet

	VRConmanUpdateComputedFact( usFact );
}

BOOLEAN VRHandleNPCDoAction( ProfileID ubTargetNPC, UINT16 usActionCode, UINT8 ubQuoteNum )
{
	(void)ubQuoteNum;

	return( VRConmanDoAction( ubTargetNPC, usActionCode ) );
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

void VRHourlyUpdate( void )
{
	VRConmanHourlyUpdate();
}
