#include "VRMendax.h"
#include "VRProfiles.h"
#include "VRStoryNumbers.h"
#include "VRGameOptions.h"
#include "VRText.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Soldier Create.h"
#include "Overhead.h"
#include "Quests.h"
#include "NPC.h"
#include "interface Dialogue.h"
#include "MessageBoxScreen.h"
#include "ScreenIds.h"
#include "Game Clock.h"
#include "email.h"
#include "Campaign.h"
#include "ai.h"
#include "opplist.h"

// records of his script that the code starts
#define MENDAX_RECORD_FOUND_OUT		6
#define MENDAX_RECORD_SPARED		8
#define MENDAX_RECORD_NOT_SPARED	10

#define WEEKLY_LEAKS_ISSUES			10

static void SpareMendaxAnswered( UINT8 ubExitValue )
{
	TriggerNPCRecord( VR_MENDAX, ( ubExitValue == MSG_BOX_RETURN_YES ) ? MENDAX_RECORD_SPARED : MENDAX_RECORD_NOT_SPARED );
}

BOOLEAN VRMendaxDoAction( ProfileID ubTargetNPC, UINT16 usActionCode )
{
	switch ( usActionCode )
	{
		case VR_NPC_ACTION_MENDAX_REQUESTOR:
			// as 1.13 asks its own questions of this kind (Krott, the hospital, Dave's car)
			DeleteTalkingMenu();
			DoMessageBox( MSG_BOX_BASIC_STYLE, (STR16)VRText( VR_TEXT_SPARE_MENDAX ), GAME_SCREEN, (UINT8)MSG_BOX_FLAG_YESNO, SpareMendaxAnswered, NULL );
			return( TRUE );

		case VR_NPC_ACTION_MENDAX_LEAVES_FOR_GOOD:
		{
			SetFactTrue( VR_FACT_MENDAX_SPARED );
			gMercProfiles[ ubTargetNPC ].ubMiscFlags2 |= PROFILE_MISC_FLAG2_LEFT_COUNTRY;

			SOLDIERTYPE* pSoldier = FindSoldierByProfileID( ubTargetNPC, FALSE );
			if ( pSoldier )
			{
				EndAIGuysTurn( pSoldier );
				RemoveManAsTarget( pSoldier );
				TacticalRemoveSoldier( pSoldier->ubID );
				gMercProfiles[ ubTargetNPC ].sSectorX = 0;
				gMercProfiles[ ubTargetNPC ].sSectorY = 0;
				CheckForEndOfBattle( TRUE );
			}
			return( TRUE );
		}
	}

	return( FALSE );
}

BOOLEAN VRMendaxAttacked( SOLDIERTYPE* pTarget )
{
	if ( pTarget->ubProfile != VR_MENDAX || pTarget->stats.bLife < OKLIFE || CheckFact( VR_FACT_MENDAX_RECOGNISED, 0 ) )
		return( FALSE );

	TriggerNPCRecord( VR_MENDAX, MENDAX_RECORD_FOUND_OUT );
	return( TRUE );
}

BOOLEAN VRIsDealerFromStart( ProfileID profile )
{
	return( profile == MANNY );
}

// The progress the player needs for an issue, 1 to 10. The old executable divided
// first, so the steps are whole percents: 8, 16, ... 72, and the full value for the last.
static UINT32 ProgressNeededFor( UINT32 uiIssue )
{
	UINT32 uiMaximum = gVRExternalOptions.ubWeeklyLeaksMaximumProgress;

	if ( uiIssue >= WEEKLY_LEAKS_ISSUES )
		return( uiMaximum );

	return( ( uiMaximum / WEEKLY_LEAKS_ISSUES ) * uiIssue );
}

void VRMendaxHourlyUpdate( void )
{
	// Weekly Leaks writes to the player only if its man was let go, and is alive
	if ( !gubFact[ VR_FACT_MENDAX_SPARED ] || gMercProfiles[ VR_MENDAX ].bMercStatus == MERC_IS_DEAD )
		return;

	if ( GetWorldHour() != gVRExternalOptions.ubWeeklyLeaksCheckHour )
		return;

	UINT32 uiFrequency = gVRExternalOptions.ubWeeklyLeaksFrequency;
	if ( uiFrequency != 0 && GetWorldDay() % uiFrequency != 0 )
		return;

	UINT32 uiProgress = CurrentPlayerProgressPercentage();

	for ( UINT32 uiIssue = 1; uiIssue <= WEEKLY_LEAKS_ISSUES; ++uiIssue )
	{
		UINT16 usFactSent = (UINT16)( VR_FACT_WEEKLY_LEAKS_1_SENT + ( uiIssue - 1 ) );

		if ( gubFact[ usFactSent ] || uiProgress < ProgressNeededFor( uiIssue ) )
			continue;

		AddEmail( VR_EMAIL_WEEKLY_LEAKS_1 + ( uiIssue - 1 ) * VR_EMAIL_WEEKLY_LEAKS_LENGTH, VR_EMAIL_WEEKLY_LEAKS_LENGTH, VR_SENDER_WEEKLY_LEAKS,
				  GetWorldTotalMin(), -1, -1, TYPE_EMAIL_EMAIL_EDT );
		SetFactTrue( usFactSent );

		// one issue per day of publication, unless the frequency is switched off
		if ( uiFrequency != 0 )
			break;
	}
}
