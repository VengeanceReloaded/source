#include "VRIggy.h"
#include "VRMeeting.h"
#include "VRProfiles.h"
#include "VRFacts.h"
#include "VRStoryNumbers.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Overhead.h"
#include "Quests.h"
#include "NPC.h"
#include "interface Dialogue.h"
#include "Dialogue Control.h"
#include "ai.h"
#include "worldman.h"
#include "Isometric Utils.h"
#include "opplist.h"
#include "message.h"
#include "Text.h"
#include "Font Control.h"

// Tactical/Interface Dialogue.cpp
extern SOLDIERTYPE* gpDestSoldier;
extern BOOLEAN gfConversationPending;

// Fact 627
enum
{
	MEETING_NOT_HELD = 0,
	MEETING_TALKING,		// the talk is open, or not yet settled
	MEETING_ENDING,			// his script has been told to end it (record 0)
	MEETING_ON_HOLD,		// he can be asked again: the team was full, or a Dolvich was there
	MEETING_OVER
};

// 1.13's hire prompt triggers these two records for any character.
#define RECORD_REFUSED		0

static SOLDIERTYPE* IggyStillNeutral( void )
{
	return( VRMeetingNeutral( VR_IGGY ) );
}

// With a Dolvich talking or near the talker, a talk without a hire does not end in a fight.
static BOOLEAN DefusedByADolvich( void )
{
	return( CheckFact( VR_FACT_A_DOLVICH_SPEAKING_OR_NEARBY, VR_IGGY ) );
}

static void TurnHostile( SOLDIERTYPE* pIggy )
{
	gubFact[ VR_FACT_IGGY_MEETING ] = MEETING_OVER;
	VRMeetingTurnHostile( pIggy );
}

// A fight during the open talk. Not saved: the game cannot be saved during a talk.
static BOOLEAN gfFightDuringTalk = FALSE;

void VRIggyCheckMeeting( void )
{
	UINT8& ubMeeting = gubFact[ VR_FACT_IGGY_MEETING ];

	// before the wait below, which can outlast a short fight
	if ( ubMeeting == MEETING_TALKING && ( gTacticalStatus.uiFlags & INCOMBAT ) )
		gfFightDuringTalk = TRUE;

	if ( ubMeeting == MEETING_OVER || ubMeeting == MEETING_ON_HOLD )
		return;
	if ( ubMeeting == MEETING_NOT_HELD && !gubFact[ VR_FACT_IGGY_WANTS_TO_TALK ] )
		return;

	// also while a talk waits for a speaker to finish: that is not the talk's end
	if ( VRMeetingMustWait() )
		return;

	SOLDIERTYPE* pIggy = IggyStillNeutral();
	if ( !pIggy )
		return;

	switch ( ubMeeting )
	{
		case MEETING_NOT_HELD:
		{
			if ( gTacticalStatus.uiFlags & INCOMBAT )
				return;

			const INT32 sMercGridNo = ClosestPC( pIggy, NULL );
			if ( TileIsOutOfBounds( sMercGridNo ) )
				return;

			const SoldierID ubMerc = WhoIsThere2( sMercGridNo, 0 );
			if ( ubMerc == NOBODY )
				return;

			// FALSE while a merc is still speaking: the talk is only put off
			if ( InitiateConversation( pIggy, MercPtrs[ ubMerc ], NPC_INITIAL_QUOTE, 0 ) || gfConversationPending )
			{
				ubMeeting = MEETING_TALKING;
				gfFightDuringTalk = FALSE;
			}
			break;
		}

		case MEETING_TALKING:
			// closed without a hire
			if ( DefusedByADolvich() )
			{
				ubMeeting = MEETING_ON_HOLD;
				break;
			}
			// A fight took the panel down: the talk does not count, and he walks up again afterwards.
			if ( gfFightDuringTalk )
			{
				ubMeeting = MEETING_NOT_HELD;
				gubFact[ VR_FACT_IGGY_WANTS_TO_TALK ] = FALSE;
				break;
			}
			ubMeeting = MEETING_ENDING;
			TriggerNPCRecord( VR_IGGY, RECORD_REFUSED );
			break;

		case MEETING_ENDING:
			// the record is missing or used already
			TurnHostile( pIggy );
			break;
	}
}

BOOLEAN VRIggyTalkEndsWithAWord( SOLDIERTYPE* pNPC )
{
	if ( !pNPC || pNPC->ubProfile != VR_IGGY || pNPC != IggyStillNeutral() )
		return( FALSE );

	// not the panel for his answer to an item, nor a talk while he waits
	UINT8& ubMeeting = gubFact[ VR_FACT_IGGY_MEETING ];
	if ( ubMeeting != MEETING_TALKING )
		return( FALSE );

	if ( DefusedByADolvich() )
	{
		ubMeeting = MEETING_ON_HOLD;
		return( FALSE );
	}

	ubMeeting = MEETING_ENDING;
	TriggerNPCRecord( VR_IGGY, RECORD_REFUSED );

	// nothing waiting: the panel may close as usual
	return( !DialogueQueueIsEmpty() );
}

BOOLEAN VRIggyWalksUpToTalk( SOLDIERTYPE* pSoldier )
{
	if ( !pSoldier || pSoldier->ubProfile != VR_IGGY || pSoldier != IggyStillNeutral() )
		return( FALSE );

	switch ( gubFact[ VR_FACT_IGGY_MEETING ] )
	{
		case MEETING_NOT_HELD:
			// VRIggyCheckMeeting opens the talk
			gubFact[ VR_FACT_IGGY_WANTS_TO_TALK ] = TRUE;
			return( TRUE );

		case MEETING_TALKING:
		case MEETING_ENDING:
		case MEETING_ON_HOLD:
			return( TRUE );
	}

	return( FALSE );
}

BOOLEAN VRIggyTalksWhenAddressed( SOLDIERTYPE* pSoldier )
{
	if ( !pSoldier || pSoldier->ubProfile != VR_IGGY || pSoldier != IggyStillNeutral() )
		return( FALSE );

	switch ( gubFact[ VR_FACT_IGGY_MEETING ] )
	{
		case MEETING_NOT_HELD:
			// The player addressed him first. His script goes by this fact once he has turned on the squad.
			gubFact[ VR_FACT_IGGY_WANTS_TO_TALK ] = TRUE;
			gubFact[ VR_FACT_IGGY_MEETING ] = MEETING_TALKING;
			gfFightDuringTalk = FALSE;
			return( TRUE );

		case MEETING_TALKING:
		case MEETING_ON_HOLD:
			return( TRUE );
	}

	return( FALSE );
}

BOOLEAN VRIggyDeclinedHireWaits( ProfileID ubProfile )
{
	if ( ubProfile != VR_IGGY || !IggyStillNeutral() )
		return( FALSE );

	// his script's answer to No: the apology, then the fight
	if ( !DefusedByADolvich() )
		return( FALSE );

	gubFact[ VR_FACT_IGGY_MEETING ] = MEETING_ON_HOLD;
	return( TRUE );
}

// One of the two who cannot stand him says so, if near.
static void MateSpeaksOfIggy( ProfileID ubMate )
{
	VRMateSpeaksOfHated( ubMate, VR_IGGY );
}

BOOLEAN VRIggyDoAction( ProfileID ubTargetNPC, UINT16 usActionCode )
{
	if ( usActionCode != VR_NPC_ACTION_IGGY_JOINS && usActionCode != VR_NPC_ACTION_IGGY_ATTACKS )
		return( FALSE );

	DeleteTalkingMenu();

	if ( ubTargetNPC != VR_IGGY )
		return( TRUE );

	if ( usActionCode == VR_NPC_ACTION_IGGY_ATTACKS )
	{
		SOLDIERTYPE* pIggy = FindSoldierByProfileID( VR_IGGY, FALSE );
		if ( pIggy && pIggy->bActive && pIggy->bInSector && pIggy->bTeam == CIV_TEAM && pIggy->stats.bLife >= OKLIFE )
			TurnHostile( pIggy );
		return( TRUE );
	}

	// V:R's copy of 1.13's recruit action, for free
	if ( PlayerTeamFull() )
	{
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, TacticalStr[ CANNOT_RECRUIT_TEAM_FULL ] );
		// he has agreed, and can be asked again
		gubFact[ VR_FACT_IGGY_MEETING ] = MEETING_ON_HOLD;
		return( TRUE );
	}

	gMercProfiles[ VR_IGGY ].sTrueSalary = gMercProfiles[ VR_IGGY ].sSalary;
	gMercProfiles[ VR_IGGY ].sSalary = 0;

	if ( !RecruitRPC( VR_IGGY ) )
	{
		gubFact[ VR_FACT_IGGY_MEETING ] = MEETING_ON_HOLD;
		return( TRUE );
	}

	gubFact[ VR_FACT_IGGY_MEETING ] = MEETING_OVER;
	ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, TacticalStr[ HAS_BEEN_RECRUITED_STR ], gMercProfiles[ VR_IGGY ].zNickname );

	// 1.13 would turn his civilian group on the player if a merc attacked him. His disguise stays.
	SOLDIERTYPE* pHired = FindSoldierByProfileID( VR_IGGY, TRUE );
	if ( pHired )
		pHired->ubCivilianGroup = NON_CIV_GROUP;

	MateSpeaksOfIggy( MIGUEL );
	MateSpeaksOfIggy( CARLOS );

	return( TRUE );
}
