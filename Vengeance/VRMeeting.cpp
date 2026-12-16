#include "VRMeeting.h"
#include "VRFacts.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Overhead.h"
#include "NPC.h"
#include "interface Dialogue.h"
#include "Dialogue Control.h"
#include "ai.h"
#include "opplist.h"

// Tactical/Interface Dialogue.cpp
extern BOOLEAN gfWaitingForTriggerTimer;
extern BOOLEAN gfConversationPending;
// Ja2/MessageBoxScreen.cpp
extern BOOLEAN gfInMsgBox;

SOLDIERTYPE* VRMeetingNeutral( ProfileID profile )
{
	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( profile, FALSE );

	if ( !pSoldier || !pSoldier->bActive || !pSoldier->bInSector || pSoldier->stats.bLife < OKLIFE )
		return( NULL );
	if ( pSoldier->bTeam != CIV_TEAM || !pSoldier->aiData.bNeutral )
		return( NULL );

	if ( gMercProfiles[ profile ].ubMiscFlags2 & PROFILE_MISC_FLAG2_NEEDS_TO_SAY_HOSTILE_QUOTE )
		return( NULL );

	return( pSoldier );
}

BOOLEAN VRMeetingMustWait( void )
{
	return( gfInTalkPanel || !DialogueQueueIsEmpty() || gfWaitingForTriggerTimer || gfConversationPending || gfInMsgBox );
}

void VRMeetingTurnHostile( SOLDIERTYPE* pSoldier )
{
	if ( !pSoldier->aiData.bNeutral )
		return;

	MakeCivHostile( pSoldier );
	if ( pSoldier->bTeam == CIV_TEAM && pSoldier->ubCivilianGroup != NON_CIV_GROUP &&
		 gTacticalStatus.fCivGroupHostile[ pSoldier->ubCivilianGroup ] == CIV_GROUP_WILL_BECOME_HOSTILE )
	{
		gTacticalStatus.fCivGroupHostile[ pSoldier->ubCivilianGroup ] = CIV_GROUP_HOSTILE;
	}

	// he may already see people who were no enemies until now
	ManLooksForOtherTeams( pSoldier );
	pSoldier->aiData.bAlertStatus = STATUS_RED;

	if ( !( gTacticalStatus.uiFlags & INCOMBAT ) )
		EnterCombatMode( CIV_TEAM );
}

void VRMateSpeaksOfHated( ProfileID ubMate, ProfileID ubHated )
{
	SOLDIERTYPE* pMate = FindSoldierByProfileID( ubMate, TRUE );

	if ( !pMate || !pMate->bActive || !pMate->bInSector || pMate->stats.bLife < OKLIFE )
		return;
	if ( !VRTalkerIsOrHasNear( ubMate ) )
		return;

	const BOOLEAN fAIM = ( pMate->ubWhatKindOfMercAmI == MERC_TYPE__AIM_MERC );

	// the line that goes with the hated one's place on his list, as when 1.13 has him complain
	switch ( WhichHated( ubMate, ubHated ) )
	{
		case 0:		TacticalCharacterDialogue( pMate, QUOTE_HATED_1 );	break;
		case 1:		TacticalCharacterDialogue( pMate, QUOTE_HATED_2 );	break;
		case 2:		TacticalCharacterDialogue( pMate, (UINT16)( fAIM ? QUOTE_AIM_HATED_3 : QUOTE_NON_AIM_HATED_3 ) );	break;
		case 3:		TacticalCharacterDialogue( pMate, (UINT16)( fAIM ? QUOTE_AIM_HATED_4 : QUOTE_NON_AIM_HATED_4 ) );	break;
		case 4:		TacticalCharacterDialogue( pMate, (UINT16)( fAIM ? QUOTE_AIM_HATED_5 : QUOTE_NON_AIM_HATED_5 ) );	break;
		default:
			if ( gMercProfiles[ ubMate ].bLearnToHate == ubHated )
				TacticalCharacterDialogue( pMate, QUOTE_LEARNED_TO_HATE_MERC );
			break;
	}
}
