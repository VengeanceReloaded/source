#include "VRStory.h"
#include "VRCommandOffice.h"
#include "GameSettings.h"
#include "strategicmap.h"
#include "VRArtillery.h"
#include "VRBubba.h"
#include "VRConman.h"
#include "VRExec.h"
#include "VRFacts.h"
#include "VRFiles.h"
#include "VRGordon.h"
#include "VRIggy.h"
#include "VRKingpinFort.h"
#include "VRMendax.h"
#include "VRMilitiaCommand.h"
#include "VRMilitiaCommander.h"
#include "VRMorris.h"
#include "VRNewRules.h"
#include "VRPilot.h"
#include "VRRoles.h"
#include "VRSpecialEnemies.h"
#include "VRStoryNumbers.h"
#include "history.h"
#include "Quests.h"
#include <wchar.h>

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
			VRRolesDoAction( ubTargetNPC, usActionCode ) || VRArtilleryDoAction( ubTargetNPC, usActionCode ) ||
			VRIggyDoAction( ubTargetNPC, usActionCode ) || VRBubbaDoAction( ubTargetNPC, usActionCode ) );
}

void VRCheckMeetings( void )
{
	VRIggyCheckMeeting();
	VRBubbaCheckMeeting();
	VRMorrisTick();
}

BOOLEAN VRAIActsOnOrders( SOLDIERTYPE* pSoldier )
{
	return( VRMorrisAIOrders( pSoldier ) );
}

BOOLEAN VRNoiseIsMuted( SoldierID ubNoiseMaker, UINT8 ubNoiseType )
{
	return( VRMorrisMutesNoise( ubNoiseMaker, ubNoiseType ) );
}

BOOLEAN VRFightIsHeld( void )
{
	return( VRMorrisHoldsFight() );
}

BOOLEAN VRTurnEndIsHeld( UINT8 ubNextTeam )
{
	return( VRMorrisTurnEnds( ubNextTeam ) );
}

INT16 VRLifeLoss( SOLDIERTYPE* pVictim, INT16 sLifeDeduct, UINT8 ubReason, SoldierID ubAttacker )
{
	return( VRMorrisLifeLoss( pVictim, sLifeDeduct, ubReason, ubAttacker ) );
}

UINT8 VRMapMilitia( UINT8 ubMaxNum )
{
	return( VRMorrisMapMilitia( ubMaxNum ) );
}

BOOLEAN VRCharacterTaunts( SOLDIERTYPE* pSoldier, INT32 iTauntType, SoldierID ubTarget )
{
	return( VRMorrisTaunts( pSoldier, iTauntType, ubTarget ) );
}

BOOLEAN VRTalkEndsWithAWord( SOLDIERTYPE* pNPC )
{
	return( VRIggyTalkEndsWithAWord( pNPC ) || VRBubbaTalkEndsWithAWord( pNPC ) );
}

BOOLEAN VRDeclinedHireWaits( ProfileID ubProfile )
{
	return( VRIggyDeclinedHireWaits( ubProfile ) );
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
	VRFortManSeesPlayer( pViewer, pSeen );
	VRMorrisSeesPlayer( pViewer );
}

void VRTeamTurnBegins( UINT8 ubTeam )
{
	VRArtilleryTeamTurnBegins( ubTeam );
}

void VRTeamTurnStarts( UINT8 ubTeam )
{
	VRConmanTeamTurnBegins( ubTeam );
}

BOOLEAN VRCannotMoveStrategically( const SOLDIERTYPE* pSoldier )
{
	return( VRConmanCannotMoveStrategically( pSoldier ) );
}

BOOLEAN VRHandsOverItem( ProfileID ubNPC, OBJECTTYPE* pObject )
{
	return( VRConmanHandsOverItem( ubNPC, pObject ) );
}

BOOLEAN VRTakesItemsWhileHostile( ProfileID ubNPC )
{
	return( VRConmanBuyerTakesItemsWhileHostile( ubNPC ) );
}

void VRSoldierDied( const SOLDIERTYPE* pSoldier )
{
	VRConmanSoldierDied( pSoldier );
}

void VRPlayerLeavesTeam( SOLDIERTYPE* pSoldier )
{
	VRRolesPlayerLeavesTeam( pSoldier );
	VRExecLeavesTeam( pSoldier );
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
	VRMorrisVictoryInSector( sSectorX, sSectorY, sSectorZ );
}

void VRPenalizeTownLoyalty( ProfileID ubTargetNPC )
{
	VRGordonPenalizeTownLoyalty( ubTargetNPC );
}

BOOLEAN VRHistoryText( UINT8 ubCode, STR16 pString )
{
	if ( ubCode < VR_HISTORY_FIRST || ubCode > VR_HISTORY_LAST )
		return( FALSE );

	wcscpy( pString, HistoryName[ ubCode ].sHistory );
	return( TRUE );
}

void VRQuestIsStarting( UINT8 ubQuest )
{
	// a quest that is under way or over can be "started" again; only the first time counts
	if ( gubQuest[ ubQuest ] != QUESTNOTSTARTED )
		return;

	// the Agency's reports on the missing come with the first job
	if ( ubQuest == QUEST_FOOD_ROUTE )
		VRAddMIAFiles();
}

void VRHourlyUpdate( void )
{
	// one email an hour, as in the old executable: Weekly Leaks waits when Rajeev has just written
	if ( !VRConmanHourlyUpdate() )
		VRMendaxHourlyUpdate();

	// a sector can become the player's without the game saying so in the one place that is hooked
	VRTakeOverHelicopter();

	// militia orders and refusals that no longer hold
	VRMilitiaCommandHourly();

	// the militia commanders whose hour has come look at the map
	VRMilitiaCommandersHourly();

	// The Agency explains workers and volunteers once; it never holds back the story's emails, which have their hour of the day
	VRNewRulesHourly();

	// the War Office on the laptop, for who has switched it on
	VRCommandOfficeHourly();
}

BOOLEAN VRIsVictoryPalaceSector( void )
{
	return( gWorldSectorX == gModSettings.ubEndGameVictorySectorX && gWorldSectorY == gModSettings.ubEndGameVictorySectorY && gbWorldSectorZ == 0 );
}

BOOLEAN VRIsImpActivationCode( const CHAR16* pCode )
{
	// The page turns nothing to capitals, so both spellings are asked for, as 1.13 does
	// with its own code.
	return ( wcscmp( pCode, L"NO0815" ) == 0 || wcscmp( pCode, L"no0815" ) == 0 );
}
