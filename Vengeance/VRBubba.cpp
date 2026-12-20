#include "VRBubba.h"
#include "VRMeeting.h"
#include "VRMissing.h"
#include "VRProfiles.h"
#include "VRSpecialEnemies.h"
#include "VRStoryNumbers.h"
#include "VRText.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Soldier Create.h"
#include "Overhead.h"
#include "Quests.h"
#include "NPC.h"
#include "interface Dialogue.h"
#include "Dialogue Control.h"
#include "MessageBoxScreen.h"
#include "ScreenIds.h"
#include "Strategic Town Loyalty.h"
#include "mapscreen.h"
#include "Merc Hiring.h"
#include "mercs.h"
#include "Speck Quotes.h"
#include "LaptopSave.h"
#include "Game Clock.h"
#include "random.h"
#include "message.h"
#include "Text.h"
#include "Font Control.h"
#include "ai.h"
#include "opplist.h"
#include <string>
#include <vector>
#include <stdlib.h>

// Ja2/MessageBoxScreen.cpp
extern BOOLEAN gfInMsgBox;

// Fact 634.
enum
{
	MEETING_NOT_HELD = 0,
	MEETING_TALKING,		// the one talk is open, or was and has not been settled
	MEETING_ENDING,			// his script has been told to end it (the record for a failed talk)
	MEETING_WAITS,			// he has stood down and waits for an answer: not now, or the team had no room
	MEETING_OVER
};

// Fact 635.
enum
{
	BUBBA_JAILER = 0,		// the invaders' man in Tixa; M.E.R.C. lists him as missing
	BUBBA_HIRED,			// hired in Tixa, a M.E.R.C. merc on the team
	BUBBA_LET_GO			// let go in Tixa, back with M.E.R.C.
};

// Speck's two lines come after 1.13's in his file; 1.13 growing into them stops the build.
static_assert( SPECK_QUOTE_SPECK_UNAVAILABLE < VR_SPECK_QUOTE_BUBBA_DISOWNED, "1.13's Speck lines have reached V:R's" );

// Salinas is town 6 in V:R's Cities.xml, the slot 1.13 calls Cambria.
#define VR_TOWN_SALINAS			CAMBRIA

// "Sparing or recruiting him should cause a huge loyalty hit in the region" (Andrzej, 15 December
// 2026), on the towns that have loyalty (Tixa has none): his answer "1b", a large hit in Salinas and a
// smaller one everywhere else. The starting values of the design: a fifth of the bar and a twentieth.
// 1.13 scales them by each town's attitude, as it does its own penalties, and a town the player has
// not yet set foot in is left alone.
#define BUBBA_LOYALTY_PENALTY_SALINAS		( 20 * GAIN_PTS_PER_LOYALTY_PT )
#define BUBBA_LOYALTY_PENALTY_ELSEWHERE		(  5 * GAIN_PTS_PER_LOYALTY_PT )

// "Once hired or spared, he should return to his original stats, maybe with some minor bonuses to
// trainable skills simulating progress of time." His original stats are 1.13's (MercProfiles.xml,
// profile 50, read 15 December 2026); the bonus, three points on each skill that training raises, is
// the design's proposal. Wisdom and level are 1.13's as they are.
#define BUBBA_TRAINING_BONUS	3

struct BUBBA_MERC_STATS
{
	INT8	bExpLevel, bLifeMax, bAgility, bDexterity, bStrength, bWisdom;
	INT8	bMarksmanship, bLeadership, bMedical, bMechanical, bExplosive;
};

static const BUBBA_MERC_STATS gBubbaAsMerc113 = { 4, 86, 54, 68, 98, 29, 77, 5, 0, 59, 61 };

static INT8 Trained( INT8 bValue )
{
	return( (INT8)__min( 100, bValue + BUBBA_TRAINING_BONUS ) );
}

// --------------------------------------------------------------------------------------------------
// The talk

static SOLDIERTYPE* BubbaStillNeutral( void )
{
	// once he is M.E.R.C.'s again he is not the jailer any more, wherever a soldier of his might stand
	if ( gubFact[ VR_FACT_BUBBA_BACK_WITH_MERC ] != BUBBA_JAILER )
		return( NULL );

	return( VRMeetingNeutral( VR_BUBBA ) );
}

static void TurnHostile( SOLDIERTYPE* pBubba )
{
	gubFact[ VR_FACT_BUBBA_MEETING ] = MEETING_OVER;
	VRMeetingTurnHostile( pBubba );
}

// The talk is closed and he has been neither hired nor let go. Stood down, he waits for the player's
// answer; if not, his script has his last word, and with it he turns on the squad. TRUE if that word
// is being said.
static BOOLEAN TalkClosed( SOLDIERTYPE* pBubba )
{
	UINT8& ubMeeting = gubFact[ VR_FACT_BUBBA_MEETING ];

	// While he bleeds his script answers every approach with his bleeding line and closes the panel (V:R's
	// record, the data session's record 5): that was no talk, and the one talk is still to come.
	if ( pBubba->bBleeding > 0 )
	{
		ubMeeting = MEETING_NOT_HELD;
		return( FALSE );
	}

	if ( gubFact[ VR_FACT_BUBBA_STOOD_DOWN ] )
	{
		ubMeeting = MEETING_WAITS;
		return( FALSE );
	}

	ubMeeting = MEETING_ENDING;
	TriggerNPCRecord( VR_BUBBA, VR_BUBBA_RECORD_TALK_FAILED );
	return( !DialogueQueueIsEmpty() );
}

// There has been a fight while the talk was open. Not saved: the game cannot be saved during a talk.
static BOOLEAN gfFightDuringTalk = FALSE;

void VRBubbaCheckMeeting( void )
{
	UINT8& ubMeeting = gubFact[ VR_FACT_BUBBA_MEETING ];

	if ( ubMeeting != MEETING_TALKING && ubMeeting != MEETING_ENDING )
		return;

	// noted before the waiting below, which can outlast a short fight
	if ( ubMeeting == MEETING_TALKING && ( gTacticalStatus.uiFlags & INCOMBAT ) )
		gfFightDuringTalk = TRUE;

	// a talk is open, something is being said, a talk waits to open, or a question box is up
	if ( VRMeetingMustWait() )
		return;

	SOLDIERTYPE* pBubba = BubbaStillNeutral();
	if ( !pBubba )
		return;

	if ( ubMeeting == MEETING_TALKING )
	{
		// The talk was closed by some other way than the player's closing it (VRBubbaTalkEndsWithAWord). A fight
		// does that: 1.13 takes every open panel down when one begins (CommonEnterCombatModeCode). The player
		// cannot start one from the talk, so it is someone else's, and such a talk does not count: "Doesn't
		// count" (Andrzej, 20 December 2026). He stays neutral and the one talk is still to come; one who had
		// stood down waits for his answer, as after any talk.
		if ( gfFightDuringTalk && !gubFact[ VR_FACT_BUBBA_STOOD_DOWN ] )
		{
			ubMeeting = MEETING_NOT_HELD;
			return;
		}
		TalkClosed( pBubba );
		return;
	}

	// MEETING_ENDING: the script's record could not be said (missing, or used already)
	TurnHostile( pBubba );
}

void VRBubbaTalksWhenAddressed( SOLDIERTYPE* pSoldier )
{
	if ( !pSoldier || pSoldier->ubProfile != VR_BUBBA || pSoldier != BubbaStillNeutral() )
		return;

	UINT8& ubMeeting = gubFact[ VR_FACT_BUBBA_MEETING ];

	// the first talk, or a talk with a Bubba who has stood down and waits for an answer: closing this
	// one does what closing the first does
	if ( ubMeeting == MEETING_NOT_HELD || ubMeeting == MEETING_WAITS )
	{
		ubMeeting = MEETING_TALKING;
		gfFightDuringTalk = FALSE;
	}
}

BOOLEAN VRBubbaTalkEndsWithAWord( SOLDIERTYPE* pNPC )
{
	if ( !pNPC || pNPC->ubProfile != VR_BUBBA || pNPC != BubbaStillNeutral() )
		return( FALSE );

	// only his one talk ends this way: not the panel for his answer to an item, nor one after the fight
	if ( gubFact[ VR_FACT_BUBBA_MEETING ] != MEETING_TALKING )
		return( FALSE );

	// if the record cannot be said nothing is waiting, and the panel may close as usual
	return( TalkClosed( pNPC ) );
}

// --------------------------------------------------------------------------------------------------
// Back with M.E.R.C.

// "Sparing or recruiting him should cause a huge loyalty hit in the region."
static void LoyaltyHit( void )
{
	for ( INT8 bTown = FIRST_TOWN; bTown < NUM_TOWNS; ++bTown )
	{
		if ( !gfTownUsesLoyalty[ bTown ] )
			continue;

		DecrementTownLoyalty( bTown, ( bTown == VR_TOWN_SALINAS ) ? BUBBA_LOYALTY_PENALTY_SALINAS : BUBBA_LOYALTY_PENALTY_ELSEWHERE );
	}
}

// The jailer's profile becomes a M.E.R.C. merc's: 1.13's Bubba with the years' training. pSoldier is his
// soldier on the team when he has been hired, NULL when he has been let go.
static void BackWithMerc( UINT8 ubHow, SOLDIERTYPE* pSoldier )
{
	MERCPROFILESTRUCT* pProfile = &gMercProfiles[ VR_BUBBA ];
	const BUBBA_MERC_STATS& s = gBubbaAsMerc113;

	gubFact[ VR_FACT_BUBBA_BACK_WITH_MERC ] = ubHow;
	gubFact[ VR_FACT_BUBBA_MEETING ] = MEETING_OVER;

	// From now on M.E.R.C.'s, as 1.13 has him. Until now his profile was an NPC's, so that his talk in Tixa
	// came from the NPC line file and his small face from RPCFacesSmall.xml; as a M.E.R.C. merc his lines are
	// his merc lines, M.E.R.C.'s daily update looks after him while he is not on the team, and his bosses'
	// bonuses are over (VRSpecialEnemies.h).
	pProfile->Type = PROFILETYPE_MERC;

	pProfile->bExpLevel		= s.bExpLevel;
	pProfile->bLifeMax		= Trained( s.bLifeMax );
	pProfile->bLife			= pProfile->bLifeMax;
	pProfile->bAgility		= Trained( s.bAgility );
	pProfile->bDexterity	= Trained( s.bDexterity );
	pProfile->bStrength		= Trained( s.bStrength );
	pProfile->bWisdom		= s.bWisdom;
	pProfile->bMarksmanship	= Trained( s.bMarksmanship );
	pProfile->bLeadership	= Trained( s.bLeadership );
	pProfile->bMedical		= Trained( s.bMedical );
	pProfile->bMechanical	= Trained( s.bMechanical );
	pProfile->bExplosive	= Trained( s.bExplosive );

	// a merc for hire has no home in Arulco (V:R's prison boss had Omerta's, with a strong tie to it, which
	// 1.13 turns into loyalty for Omerta every hour such a man spends there), and no place on V:R's maps
	// any more: J9's placement of profile 50 is not filled again
	pProfile->bTown				= 0;
	pProfile->bTownAttachment	= 0;
	pProfile->sSectorX			= 0;
	pProfile->sSectorY			= 0;
	pProfile->bSectorZ			= 0;

	if ( pSoldier )
	{
		// what HireMerc does for a merc hired from M.E.R.C.: one day on his bill so far, and the profile
		// marked as hired, so that the site does not offer him while he is on the team
		pSoldier->ubWhatKindOfMercAmI = MERC_TYPE__MERC;
		pSoldier->iStartContractTime = GetWorldDay();
		pProfile->iMercMercContractLength = 1;
		pProfile->bMercStatus = 1;
		pProfile->uiDayBecomesAvailable = 0;

		// M.E.R.C. bills its mercs to an account; a player who never opened one has one now
		if ( LaptopSaveInfo.gubPlayersMercAccountStatus == MERC_NO_ACCOUNT )
			LaptopSaveInfo.gubPlayersMercAccountStatus = MERC_ACCOUNT_VALID;

		// he has left the army: its civilian group is no longer his (1.13 would turn the group on the
		// player if a merc attacked him)
		pSoldier->ubCivilianGroup = NON_CIV_GROUP;

		// the soldier carries the stats of the man who joins; a wound stays a wound
		pSoldier->stats.bExpLevel		= pProfile->bExpLevel;
		pSoldier->stats.bLifeMax		= pProfile->bLifeMax;
		pSoldier->stats.bLife			= __min( pSoldier->stats.bLife, pProfile->bLifeMax );
		pSoldier->stats.bAgility		= pProfile->bAgility;
		pSoldier->stats.bDexterity		= pProfile->bDexterity;
		pSoldier->stats.bStrength		= pProfile->bStrength;
		pSoldier->stats.bWisdom			= pProfile->bWisdom;
		pSoldier->stats.bMarksmanship	= pProfile->bMarksmanship;
		pSoldier->stats.bLeadership		= pProfile->bLeadership;
		pSoldier->stats.bMedical		= pProfile->bMedical;
		pSoldier->stats.bMechanical		= pProfile->bMechanical;
		pSoldier->stats.bExplosive		= pProfile->bExplosive;
		pProfile->bLife					= pSoldier->stats.bLife;
	}
	else
	{
		// on his way home, then on M.E.R.C.'s list again, as a merc whose contract has ended
		pProfile->bMercStatus = MERC_RETURNING_HOME;
		pProfile->uiDayBecomesAvailable = 1 + Random( 2 );
	}

	LoyaltyHit();
}

// Those on the team who hate him say so as he joins, if near (VRMeeting.h). Only those who have him
// on their list of the hated: one who learns to hate him (1.13's Blood, Ivan, Ice, Magic, Dynamo)
// says so when he has learned it, by 1.13's own rule.
static void HatersSpeak( void )
{
	for ( SoldierID id = gTacticalStatus.Team[ gbPlayerNum ].bFirstID; id <= gTacticalStatus.Team[ gbPlayerNum ].bLastID; ++id )
	{
		SOLDIERTYPE* pMate = id;

		if ( !pMate->bActive || pMate->ubProfile == NO_PROFILE || pMate->ubProfile == VR_BUBBA )
			continue;
		if ( WhichHated( pMate->ubProfile, VR_BUBBA ) == -1 )
			continue;

		VRMateSpeaksOfHated( pMate->ubProfile, VR_BUBBA );
	}
}

// --------------------------------------------------------------------------------------------------
// The offer and the three actions

static void OfferAnswered( UINT8 ubExitValue )
{
	switch ( ubExitValue )
	{
		case 1:		TriggerNPCRecord( VR_BUBBA, VR_BUBBA_RECORD_HIRED );	break;
		case 2:		TriggerNPCRecord( VR_BUBBA, VR_BUBBA_RECORD_LET_GO );	break;
		case 3:		TriggerNPCRecord( VR_BUBBA, VR_BUBBA_RECORD_FIGHTS );	break;

		// not now (the fourth button, or ESC): the talk goes on, and when it is closed he waits
		default:
			break;
	}
}

// "Hire him", "Let him go", "Fight him", "Not now", over the talk panel as 1.13's hire prompt is.
static void AskAboutTheOffer( void )
{
	static CHAR16 zText[ 256 ];

	swprintf( zText, 256, VRText( VR_TEXT_BUBBA_OFFER ), gMercProfiles[ VR_BUBBA ].zNickname, FormatMoney( gMercProfiles[ VR_BUBBA ].sSalary ).data() );
	wcscpy( gzUserDefinedButton[ 0 ], VRText( VR_TEXT_BUBBA_HIRE ) );
	wcscpy( gzUserDefinedButton[ 1 ], VRText( VR_TEXT_BUBBA_LET_GO ) );
	wcscpy( gzUserDefinedButton[ 2 ], VRText( VR_TEXT_BUBBA_FIGHT ) );
	wcscpy( gzUserDefinedButton[ 3 ], VRText( VR_TEXT_BUBBA_NOT_NOW ) );

	DoMessageBox( MSG_BOX_BASIC_MEDIUM_BUTTONS, zText, GAME_SCREEN, MSG_BOX_FLAG_GENERIC_FOUR_BUTTONS, OfferAnswered, NULL );
}

static void Joins( void )
{
	// V:R's copy of 1.13's "recruit with salary" action, and then he is M.E.R.C.'s again
	if ( PlayerTeamFull() )
	{
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, TacticalStr[ CANNOT_RECRUIT_TEAM_FULL ] );
		// he has agreed: he waits, and can be asked again when there is room
		gubFact[ VR_FACT_BUBBA_MEETING ] = MEETING_WAITS;
		return;
	}

	if ( !RecruitRPC( VR_BUBBA ) )
	{
		gubFact[ VR_FACT_BUBBA_MEETING ] = MEETING_WAITS;
		return;
	}

	ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, TacticalStr[ HAS_BEEN_RECRUITED_STR ], gMercProfiles[ VR_BUBBA ].zNickname );

	BackWithMerc( BUBBA_HIRED, FindSoldierByProfileID( VR_BUBBA, TRUE ) );
	HatersSpeak();
}

static void WalksAway( void )
{
	SOLDIERTYPE* pBubba = FindSoldierByProfileID( VR_BUBBA, FALSE );

	BackWithMerc( BUBBA_LET_GO, NULL );

	// he leaves Tixa, as 1.13's characters who leave for good do (Mendax's copy of it, VRMendax.cpp)
	if ( pBubba && pBubba->bTeam == CIV_TEAM )
	{
		EndAIGuysTurn( pBubba );
		RemoveManAsTarget( pBubba );
		TacticalRemoveSoldier( pBubba->ubID );
		CheckForEndOfBattle( TRUE );
	}
}

BOOLEAN VRBubbaDoAction( ProfileID ubTargetNPC, UINT16 usActionCode )
{
	if ( usActionCode < VR_NPC_ACTION_BUBBA_OFFER || usActionCode > VR_NPC_ACTION_BUBBA_ATTACKS )
		return( FALSE );

	// the four actions are his alone
	if ( ubTargetNPC != VR_BUBBA || !BubbaStillNeutral() )
	{
		DeleteTalkingMenu();
		return( TRUE );
	}

	switch ( usActionCode )
	{
		case VR_NPC_ACTION_BUBBA_OFFER:
			// the talk panel stays open under the question
			AskAboutTheOffer();
			break;

		case VR_NPC_ACTION_BUBBA_JOINS:
			DeleteTalkingMenu();
			Joins();
			break;

		case VR_NPC_ACTION_BUBBA_WALKS_AWAY:
			DeleteTalkingMenu();
			WalksAway();
			break;

		case VR_NPC_ACTION_BUBBA_ATTACKS:
			DeleteTalkingMenu();
			TurnHostile( FindSoldierByProfileID( VR_BUBBA, FALSE ) );
			break;
	}

	return( TRUE );
}

// --------------------------------------------------------------------------------------------------
// The M.E.R.C. site

BOOLEAN VRBubbaHeldMissing( ProfileID ubProfile )
{
	return( ubProfile == VR_BUBBA && gubFact[ VR_FACT_BUBBA_BACK_WITH_MERC ] == BUBBA_JAILER && !IsMercDead( VR_BUBBA ) );
}

BOOLEAN VRDeathCountsForMerc( ProfileID ubProfile )
{
	return( ubProfile != VR_BUBBA || gubFact[ VR_FACT_BUBBA_BACK_WITH_MERC ] != BUBBA_JAILER );
}

BOOLEAN VRSpeckLineAboutBubba( UINT16* pusQuote, BOOLEAN fMark )
{
	MERCPROFILESTRUCT* pProfile = &gMercProfiles[ VR_BUBBA ];

	// "If we kill him Speck should claim, that this individual is no longer affiliated with [M.E.R.C.], and
	// MERC doesn't take any responsibilities for his actions." The flag is 1.13's own for its line about a
	// dead merc, so that its line 40 is not said after this one.
	if ( IsMercDead( VR_BUBBA ) && gubFact[ VR_FACT_BUBBA_BACK_WITH_MERC ] == BUBBA_JAILER )
	{
		if ( pProfile->ubMiscFlags3 & PROFILE_MISC_FLAG3_MERC_MERC_IS_DEAD_AND_QUOTE_SAID )
			return( FALSE );
		if ( fMark )
			pProfile->ubMiscFlags3 |= PROFILE_MISC_FLAG3_MERC_MERC_IS_DEAD_AND_QUOTE_SAID;
		*pusQuote = VR_SPECK_QUOTE_BUBBA_DISOWNED;
		return( TRUE );
	}

	// "If spared or recruited, he should behave like a normal MERC merc, Speck claiming that Bubba works hard
	// to makes amends". Once, the first time the site is opened after it; not after he has died.
	if ( gubFact[ VR_FACT_BUBBA_BACK_WITH_MERC ] != BUBBA_JAILER && !gubFact[ VR_FACT_SPECK_TOLD_OF_BUBBA_AMENDS ] && !IsMercDead( VR_BUBBA ) )
	{
		if ( fMark )
			gubFact[ VR_FACT_SPECK_TOLD_OF_BUBBA_AMENDS ] = TRUE;
		*pusQuote = VR_SPECK_QUOTE_BUBBA_IS_BACK;
		return( TRUE );
	}

	return( FALSE );
}

// --------------------------------------------------------------------------------------------------
// The test step

static const char* MeetingName( UINT8 ubMeeting )
{
	switch ( ubMeeting )
	{
		case MEETING_NOT_HELD:	return( "not held" );
		case MEETING_TALKING:	return( "talking" );
		case MEETING_ENDING:	return( "told to end" );
		case MEETING_WAITS:		return( "waits for an answer" );
		case MEETING_OVER:		return( "over" );
	}
	return( "?" );
}

static const char* FateName( UINT8 ubFate )
{
	switch ( ubFate )
	{
		case BUBBA_JAILER:	return( "the jailer" );
		case BUBBA_HIRED:	return( "hired" );
		case BUBBA_LET_GO:	return( "let go" );
	}
	return( "?" );
}

static void WriteReport( const char* szLabel, VRBubbaLog Log )
{
	MERCPROFILESTRUCT* pProfile = &gMercProfiles[ VR_BUBBA ];

	Log( "BUBBA %s: meeting %d (%s), stood down %d, fate %d (%s), Speck told he is back %d", szLabel,
		(INT32)gubFact[ VR_FACT_BUBBA_MEETING ], MeetingName( gubFact[ VR_FACT_BUBBA_MEETING ] ), (INT32)gubFact[ VR_FACT_BUBBA_STOOD_DOWN ],
		(INT32)gubFact[ VR_FACT_BUBBA_BACK_WITH_MERC ], FateName( gubFact[ VR_FACT_BUBBA_BACK_WITH_MERC ] ), (INT32)gubFact[ VR_FACT_SPECK_TOLD_OF_BUBBA_AMENDS ] );
	Log( "  profile: type %d, status %d, days till available %u, salary %d, sector %d,%d,%d, town %d attachment %d, recruited %d, death quote said %d, M.E.R.C. days on the bill %d",
		(INT32)pProfile->Type, (INT32)pProfile->bMercStatus, pProfile->uiDayBecomesAvailable, (INT32)pProfile->sSalary,
		(INT32)pProfile->sSectorX, (INT32)pProfile->sSectorY, (INT32)pProfile->bSectorZ, (INT32)pProfile->bTown, (INT32)pProfile->bTownAttachment,
		( pProfile->ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED ) ? 1 : 0, ( pProfile->ubMiscFlags3 & PROFILE_MISC_FLAG3_MERC_MERC_IS_DEAD_AND_QUOTE_SAID ) ? 1 : 0,
		pProfile->iMercMercContractLength );
	Log( "  stats: level %d, life %d of %d, agility %d, dexterity %d, strength %d, wisdom %d, marksmanship %d, leadership %d, medical %d, mechanical %d, explosives %d",
		(INT32)pProfile->bExpLevel, (INT32)pProfile->bLife, (INT32)pProfile->bLifeMax, (INT32)pProfile->bAgility, (INT32)pProfile->bDexterity,
		(INT32)pProfile->bStrength, (INT32)pProfile->bWisdom, (INT32)pProfile->bMarksmanship, (INT32)pProfile->bLeadership, (INT32)pProfile->bMedical,
		(INT32)pProfile->bMechanical, (INT32)pProfile->bExplosive );
	Log( "  friends: buddies %d %d %d %d %d, learns to like %d after %d; combat rules as profile %d (%s)",
		(INT32)pProfile->bBuddy[ 0 ], (INT32)pProfile->bBuddy[ 1 ], (INT32)pProfile->bBuddy[ 2 ], (INT32)pProfile->bBuddy[ 3 ], (INT32)pProfile->bBuddy[ 4 ],
		(INT32)pProfile->bLearnToLike, (INT32)pProfile->bLearnToLikeTime, (INT32)VRCombatRulesProfile( VR_BUBBA ),
		VRCombatRulesProfile( VR_BUBBA ) == VR_BUBBA ? "no bosses' bonuses" : "a boss" );

	// his entry on the M.E.R.C. site
	INT32 iEntry = -1;
	for ( INT32 i = 0; i < NUMBER_OF_MERCS; ++i )
	{
		if ( gConditionsForMercAvailability[ i ].ProfilId == VR_BUBBA )
		{
			iEntry = i;
			break;
		}
	}
	Log( "  M.E.R.C.: entry %d, listed %d; missing %d, dead %d, hireable %d, offered by Speck %d, death counts as M.E.R.C.'s %d; account status %d",
		iEntry, ( iEntry >= 0 && gConditionsForMercAvailability[ iEntry ].StartMercsAvailable ) ? 1 : 0, (INT32)VRMercIsMissing( VR_BUBBA ),
		(INT32)IsMercDead( VR_BUBBA ), (INT32)IsMercHireable( VR_BUBBA ), (INT32)IsMercMercAvailable( VR_BUBBA ), (INT32)VRDeathCountsForMerc( VR_BUBBA ),
		(INT32)LaptopSaveInfo.gubPlayersMercAccountStatus );

	UINT16 usQuote = 0;
	if ( VRSpeckLineAboutBubba( &usQuote, FALSE ) )
		Log( "  Speck: at the next opening of the site he says his line %d", (INT32)usQuote );
	else
		Log( "  Speck: no line about Bubba due" );

	SOLDIERTYPE* pBubba = FindSoldierByProfileID( VR_BUBBA, FALSE );
	if ( pBubba && pBubba->bActive )
	{
		Log( "  soldier: team %d, neutral %d, civ group %d, kind %d, in sector %d, tile %d, life %d of %d, level %d, agility %d, marksmanship %d, leadership %d",
			(INT32)pBubba->bTeam, (INT32)pBubba->aiData.bNeutral, (INT32)pBubba->ubCivilianGroup, (INT32)pBubba->ubWhatKindOfMercAmI, (INT32)pBubba->bInSector,
			pBubba->sGridNo, (INT32)pBubba->stats.bLife, (INT32)pBubba->stats.bLifeMax, (INT32)pBubba->stats.bExpLevel, (INT32)pBubba->stats.bAgility,
			(INT32)pBubba->stats.bMarksmanship, (INT32)pBubba->stats.bLeadership );
	}
	else
	{
		Log( "  soldier: none" );
	}

	// the towns that have loyalty
	for ( INT8 bTown = FIRST_TOWN; bTown < NUM_TOWNS; ++bTown )
	{
		if ( !gfTownUsesLoyalty[ bTown ] )
			continue;
		Log( "  LOYALTY town %d %ls: %d (started %d)", (INT32)bTown, pTownNames[ bTown ], (INT32)gTownLoyalty[ bTown ].ubRating, (INT32)gTownLoyalty[ bTown ].fStarted );
	}
}

void VRBubbaTest( const char* szLine, VRBubbaLog Log )
{
	std::vector<std::string> words;
	{
		std::string word;
		for ( const char* p = szLine; ; ++p )
		{
			if ( *p == '\0' || *p == ' ' || *p == '\t' )
			{
				if ( !word.empty() )
					words.push_back( word );
				word.clear();
				if ( *p == '\0' )
					break;
			}
			else
				word += *p;
		}
	}
	if ( words.empty() )
		return;

	const std::string& what = words[ 0 ];
	if ( what == "report" )
	{
		WriteReport( words.size() > 1 ? words[ 1 ].c_str() : "", Log );
	}
	else if ( what == "answer" && words.size() == 2 )
	{
		// the open question box is answered as a click on its button does (Ja2/MessageBoxScreen.cpp
		// NumberedMsgBoxCallback); 99 is ESC
		if ( !gfInMsgBox )
		{
			Log( "BUBBA answer: no question box is open" );
			return;
		}
		gMsgBox.bHandled = (INT8)atoi( words[ 1 ].c_str() );
		Log( "BUBBA answer %d", (INT32)gMsgBox.bHandled );
	}
	else if ( what == "speck" )
	{
		// what the opening of the M.E.R.C. site says about him, as it would be said (each line once)
		UINT16 usQuote = 0;
		INT32 iCount = 0;
		while ( VRSpeckLineAboutBubba( &usQuote, TRUE ) )
		{
			Log( "BUBBA speck: Speck says his line %d", (INT32)usQuote );
			++iCount;
		}
		Log( "BUBBA speck: %d lines about Bubba", iCount );
	}
	else
	{
		Log( "  bubba: not understood: %s", szLine );
	}
}
