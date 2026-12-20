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

// Fact 627.
enum
{
	MEETING_NOT_HELD = 0,
	MEETING_TALKING,		// the one conversation is open, or was and has not been settled
	MEETING_ENDING,			// his script has been told to end it (record 0)
	MEETING_ON_HOLD,		// he waits and can be asked again: the team had no room, or a Dolvich was there when the talk ended without a hire
	MEETING_OVER
};

// 1.13's hire prompt triggers these two records of a character's script, whoever he is.
#define RECORD_REFUSED		0

// Iggy while the meeting can still happen (VRMeeting.h)
static SOLDIERTYPE* IggyStillNeutral( void )
{
	return( VRMeetingNeutral( VR_IGGY ) );
}

// "Dolviches defuse him" (Andrzej, 28 November 2026): with Ivan, Igor or Ilya the talker
// or near the talker, a talk that ends without a hire does not end in the fight. He waits.
static BOOLEAN DefusedByADolvich( void )
{
	return( CheckFact( VR_FACT_A_DOLVICH_SPEAKING_OR_NEARBY, VR_IGGY ) );
}

// The meeting is over, and he turns hostile (VRMeeting.h).
static void TurnHostile( SOLDIERTYPE* pIggy )
{
	gubFact[ VR_FACT_IGGY_MEETING ] = MEETING_OVER;
	VRMeetingTurnHostile( pIggy );
}

// There has been a fight while the talk was open. Not saved: the game cannot be saved during a talk.
static BOOLEAN gfFightDuringTalk = FALSE;

void VRIggyCheckMeeting( void )
{
	UINT8& ubMeeting = gubFact[ VR_FACT_IGGY_MEETING ];

	// noted before the waiting below, which can outlast a short fight
	if ( ubMeeting == MEETING_TALKING && ( gTacticalStatus.uiFlags & INCOMBAT ) )
		gfFightDuringTalk = TRUE;

	if ( ubMeeting == MEETING_OVER || ubMeeting == MEETING_ON_HOLD )
		return;
	if ( ubMeeting == MEETING_NOT_HELD && !gubFact[ VR_FACT_IGGY_WANTS_TO_TALK ] )
		return;

	// a talk is open (his, or a panel for something else, such as his answer to an item handed
	// to him), something is being said or about to be (1.13's own list waits for the same), a
	// talk waits for someone to finish speaking before it opens (seen on 28 November 2026: the
	// player addressed him while a merc was speaking, and the wait was taken for the talk's
	// end), or the hire prompt is up
	if ( VRMeetingMustWait() )
		return;

	SOLDIERTYPE* pIggy = IggyStillNeutral();
	if ( !pIggy )
		return;

	switch ( ubMeeting )
	{
		case MEETING_NOT_HELD:
		{
			// he has walked up: he opens the talk with the merc nearest him, once no fight is on
			if ( gTacticalStatus.uiFlags & INCOMBAT )
				return;

			const INT32 sMercGridNo = ClosestPC( pIggy, NULL );
			if ( TileIsOutOfBounds( sMercGridNo ) )
				return;

			const SoldierID ubMerc = WhoIsThere2( sMercGridNo, 0 );
			if ( ubMerc == NOBODY )
				return;

			// while a merc is still speaking 1.13 puts the conversation off and answers FALSE; it is
			// his talk all the same, and opens when the merc has finished (seen on 28 November 2026:
			// left at "not held", the talk ran untracked and closing it did nothing)
			if ( InitiateConversation( pIggy, MercPtrs[ ubMerc ], NPC_INITIAL_QUOTE, 0 ) || gfConversationPending )
			{
				ubMeeting = MEETING_TALKING;
				gfFightDuringTalk = FALSE;
			}
			break;
		}

		case MEETING_TALKING:
			// the talk is closed and he was not hired: he waits if a Dolvich is there; if not, his
			// script's last word, which turns him hostile
			if ( DefusedByADolvich() )
			{
				ubMeeting = MEETING_ON_HOLD;
				break;
			}
			// The player's closing it goes another way (VRIggyTalkEndsWithAWord). A fight takes the panel down
			// too (CommonEnterCombatModeCode), and the player cannot start one from the talk: such a talk does
			// not count, the same as Bubba's (Andrzej, 20 December 2026). He is as he was before it: he can be
			// addressed, and walks up again once the fight is over.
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
			// the script's record could not be said (missing, or used already)
			TurnHostile( pIggy );
			break;
	}
}

BOOLEAN VRIggyTalkEndsWithAWord( SOLDIERTYPE* pNPC )
{
	if ( !pNPC || pNPC->ubProfile != VR_IGGY || pNPC != IggyStillNeutral() )
		return( FALSE );

	// only the meeting ends this way: not the panel for his answer to an item, nor a talk while
	// he waits for room on the team
	UINT8& ubMeeting = gubFact[ VR_FACT_IGGY_MEETING ];
	if ( ubMeeting != MEETING_TALKING )
		return( FALSE );

	// with a Dolvich there the panel simply closes, and he waits
	if ( DefusedByADolvich() )
	{
		ubMeeting = MEETING_ON_HOLD;
		return( FALSE );
	}

	ubMeeting = MEETING_ENDING;
	TriggerNPCRecord( VR_IGGY, RECORD_REFUSED );

	// if the record cannot be said nothing is waiting, and the panel may close as usual
	return( !DialogueQueueIsEmpty() );
}

BOOLEAN VRIggyWalksUpToTalk( SOLDIERTYPE* pSoldier )
{
	if ( !pSoldier || pSoldier->ubProfile != VR_IGGY || pSoldier != IggyStillNeutral() )
		return( FALSE );

	switch ( gubFact[ VR_FACT_IGGY_MEETING ] )
	{
		case MEETING_NOT_HELD:
			// VRIggyCheckMeeting opens the talk as soon as nothing else is being said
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
			// the player was quicker than he: the same one conversation. The fact is set as when he
			// walks up, because his script goes by it once he has turned on the squad.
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

	// without Ivan, Igor or Ilya the No has its answer in his script: the apology, and the fight
	// (also after a strong talker's Recruit; Andrzej, 28 November 2026: "Yes, he should attack then.")
	if ( !DefusedByADolvich() )
		return( FALSE );

	gubFact[ VR_FACT_IGGY_MEETING ] = MEETING_ON_HOLD;
	return( TRUE );
}

// One of the two who cannot stand him says so, if he is on the team and near. Near as
// Ivan and Igor are for the hire ("Miguel and Carlos - same distance as Ivan and Igor.",
// Andrzej, 28 November 2026): VRMeeting.h.
static void MateSpeaksOfIggy( ProfileID ubMate )
{
	VRMateSpeaksOfHated( ubMate, VR_IGGY );
}

BOOLEAN VRIggyDoAction( ProfileID ubTargetNPC, UINT16 usActionCode )
{
	if ( usActionCode != VR_NPC_ACTION_IGGY_JOINS && usActionCode != VR_NPC_ACTION_IGGY_ATTACKS )
		return( FALSE );

	DeleteTalkingMenu();

	// the two actions are his alone
	if ( ubTargetNPC != VR_IGGY )
		return( TRUE );

	if ( usActionCode == VR_NPC_ACTION_IGGY_ATTACKS )
	{
		SOLDIERTYPE* pIggy = FindSoldierByProfileID( VR_IGGY, FALSE );
		if ( pIggy && pIggy->bActive && pIggy->bInSector && pIggy->bTeam == CIV_TEAM && pIggy->stats.bLife >= OKLIFE )
			TurnHostile( pIggy );
		return( TRUE );
	}

	// VR_NPC_ACTION_IGGY_JOINS: V:R's copy of 1.13's "recruit" action, which hires for free
	if ( PlayerTeamFull() )
	{
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, TacticalStr[ CANNOT_RECRUIT_TEAM_FULL ] );
		// he has agreed: he waits, and can be asked again when there is room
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

	// he has left the army: its civilian group is no longer his (1.13 would turn the group on the
	// player if a merc attacked him). The disguise 1.13 gives a hired profile 68 is a flag of its
	// own and stays.
	SOLDIERTYPE* pHired = FindSoldierByProfileID( VR_IGGY, TRUE );
	if ( pHired )
		pHired->ubCivilianGroup = NON_CIV_GROUP;

	MateSpeaksOfIggy( MIGUEL );
	MateSpeaksOfIggy( CARLOS );

	return( TRUE );
}
