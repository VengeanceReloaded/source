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

// Fact 634: where the talk stands.
enum
{
	MEETING_NOT_HELD = 0,
	MEETING_TALKING,
	MEETING_ENDING,			// his script has been told to say its last word
	MEETING_WAITS,			// stood down, waits for an answer
	MEETING_OVER
};

// Fact 635.
enum
{
	BUBBA_JAILER = 0,		// the invaders' man in Tixa; missing for M.E.R.C.
	BUBBA_HIRED,
	BUBBA_LET_GO
};

// Speck's two lines come after 1.13's in his file.
static_assert( SPECK_QUOTE_SPECK_UNAVAILABLE < VR_SPECK_QUOTE_BUBBA_DISOWNED, "1.13's Speck lines have reached V:R's" );

// Salinas is town 6, 1.13's Cambria.
#define VR_TOWN_SALINAS			CAMBRIA

// A fifth of the loyalty bar in Salinas, a twentieth elsewhere. 1.13 scales it by each town's attitude;
// a town not yet visited is left alone.
#define BUBBA_LOYALTY_PENALTY_SALINAS		( 20 * GAIN_PTS_PER_LOYALTY_PT )
#define BUBBA_LOYALTY_PENALTY_ELSEWHERE		(  5 * GAIN_PTS_PER_LOYALTY_PT )

// He returns to 1.13's stats (profile 50), plus this on each skill that training raises.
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

// --- the talk ---

static SOLDIERTYPE* BubbaStillNeutral( void )
{
	if ( gubFact[ VR_FACT_BUBBA_BACK_WITH_MERC ] != BUBBA_JAILER )
		return( NULL );

	return( VRMeetingNeutral( VR_BUBBA ) );
}

static void TurnHostile( SOLDIERTYPE* pBubba )
{
	gubFact[ VR_FACT_BUBBA_MEETING ] = MEETING_OVER;
	VRMeetingTurnHostile( pBubba );
}

// The talk is closed, he is neither hired nor let go. Stood down, he waits; else his script says its last
// word and he turns on the squad. TRUE while that word is said.
static BOOLEAN TalkClosed( SOLDIERTYPE* pBubba )
{
	UINT8& ubMeeting = gubFact[ VR_FACT_BUBBA_MEETING ];

	// Bleeding, his script answers everything with his bleeding line: that was not the one talk.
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

// Not saved: no saving during a talk.
static BOOLEAN gfFightDuringTalk = FALSE;

void VRBubbaCheckMeeting( void )
{
	UINT8& ubMeeting = gubFact[ VR_FACT_BUBBA_MEETING ];

	if ( ubMeeting != MEETING_TALKING && ubMeeting != MEETING_ENDING )
		return;

	// before the waiting below, which can outlast a short fight
	if ( ubMeeting == MEETING_TALKING && ( gTacticalStatus.uiFlags & INCOMBAT ) )
		gfFightDuringTalk = TRUE;

	if ( VRMeetingMustWait() )
		return;

	SOLDIERTYPE* pBubba = BubbaStillNeutral();
	if ( !pBubba )
		return;

	if ( ubMeeting == MEETING_TALKING )
	{
		// A fight closes every talk panel (CommonEnterCombatModeCode). Such a talk does not count: he stays neutral
		// and can be talked to again; stood down, he waits for his answer.
		if ( gfFightDuringTalk && !gubFact[ VR_FACT_BUBBA_STOOD_DOWN ] )
		{
			ubMeeting = MEETING_NOT_HELD;
			return;
		}
		TalkClosed( pBubba );
		return;
	}

	// MEETING_ENDING: the script's record is missing or used up
	TurnHostile( pBubba );
}

void VRBubbaTalksWhenAddressed( SOLDIERTYPE* pSoldier )
{
	if ( !pSoldier || pSoldier->ubProfile != VR_BUBBA || pSoldier != BubbaStillNeutral() )
		return;

	UINT8& ubMeeting = gubFact[ VR_FACT_BUBBA_MEETING ];

	// closing a later talk with a waiting Bubba counts like closing the first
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

	// not the panel for his answer to an item, nor one after the fight
	if ( gubFact[ VR_FACT_BUBBA_MEETING ] != MEETING_TALKING )
		return( FALSE );

	// record cannot be said: the panel may close
	return( TalkClosed( pNPC ) );
}

// --- back with M.E.R.C. ---

static void LoyaltyHit( void )
{
	for ( INT8 bTown = FIRST_TOWN; bTown < NUM_TOWNS; ++bTown )
	{
		if ( !gfTownUsesLoyalty[ bTown ] )
			continue;

		DecrementTownLoyalty( bTown, ( bTown == VR_TOWN_SALINAS ) ? BUBBA_LOYALTY_PENALTY_SALINAS : BUBBA_LOYALTY_PENALTY_ELSEWHERE );
	}
}

// Makes his profile a M.E.R.C. merc's. pSoldier: his soldier on the team if hired, NULL if let go.
static void BackWithMerc( UINT8 ubHow, SOLDIERTYPE* pSoldier )
{
	MERCPROFILESTRUCT* pProfile = &gMercProfiles[ VR_BUBBA ];
	const BUBBA_MERC_STATS& s = gBubbaAsMerc113;

	gubFact[ VR_FACT_BUBBA_BACK_WITH_MERC ] = ubHow;
	gubFact[ VR_FACT_BUBBA_MEETING ] = MEETING_OVER;

	// Until now an NPC's, for his line file and small face. Also ends the boss bonuses (VRSpecialEnemies.h).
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

	// No home town: 1.13 would turn it into hourly loyalty for Omerta. No sector: J9's placement of him must
	// not be filled again.
	pProfile->bTown				= 0;
	pProfile->bTownAttachment	= 0;
	pProfile->sSectorX			= 0;
	pProfile->sSectorY			= 0;
	pProfile->bSectorZ			= 0;

	if ( pSoldier )
	{
		// as HireMerc: one day on the bill, and marked as hired so that the site does not offer him
		pSoldier->ubWhatKindOfMercAmI = MERC_TYPE__MERC;
		pSoldier->iStartContractTime = GetWorldDay();
		pProfile->iMercMercContractLength = 1;
		pProfile->bMercStatus = 1;
		pProfile->uiDayBecomesAvailable = 0;

		// the player may never have opened an account
		if ( LaptopSaveInfo.gubPlayersMercAccountStatus == MERC_NO_ACCOUNT )
			LaptopSaveInfo.gubPlayersMercAccountStatus = MERC_ACCOUNT_VALID;

		// out of the army's civilian group, or 1.13 would turn it on the player if a merc attacked him
		pSoldier->ubCivilianGroup = NON_CIV_GROUP;

		// the joining man's stats; a wound stays a wound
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
		// then on M.E.R.C.'s list again, like a merc whose contract has ended
		pProfile->bMercStatus = MERC_RETURNING_HOME;
		pProfile->uiDayBecomesAvailable = 1 + Random( 2 );
	}

	LoyaltyHit();
}

// Those near who have him on their hated list say so.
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

// --- the offer and the three actions ---

static void OfferAnswered( UINT8 ubExitValue )
{
	switch ( ubExitValue )
	{
		case 1:		TriggerNPCRecord( VR_BUBBA, VR_BUBBA_RECORD_HIRED );	break;
		case 2:		TriggerNPCRecord( VR_BUBBA, VR_BUBBA_RECORD_LET_GO );	break;
		case 3:		TriggerNPCRecord( VR_BUBBA, VR_BUBBA_RECORD_FIGHTS );	break;

		// not now (or ESC): the talk goes on, and once closed he waits
		default:
			break;
	}
}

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
	if ( PlayerTeamFull() )
	{
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, TacticalStr[ CANNOT_RECRUIT_TEAM_FULL ] );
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

	if ( ubTargetNPC != VR_BUBBA || !BubbaStillNeutral() )
	{
		DeleteTalkingMenu();
		return( TRUE );
	}

	switch ( usActionCode )
	{
		case VR_NPC_ACTION_BUBBA_OFFER:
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

// --- the M.E.R.C. site ---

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

	// Killed as the jailer: Speck disowns him. 1.13's flag for its dead merc line keeps its line 40 from following.
	if ( IsMercDead( VR_BUBBA ) && gubFact[ VR_FACT_BUBBA_BACK_WITH_MERC ] == BUBBA_JAILER )
	{
		if ( pProfile->ubMiscFlags3 & PROFILE_MISC_FLAG3_MERC_MERC_IS_DEAD_AND_QUOTE_SAID )
			return( FALSE );
		if ( fMark )
			pProfile->ubMiscFlags3 |= PROFILE_MISC_FLAG3_MERC_MERC_IS_DEAD_AND_QUOTE_SAID;
		*pusQuote = VR_SPECK_QUOTE_BUBBA_DISOWNED;
		return( TRUE );
	}

	// Hired or let go: Speck says once that he is back; not after his death.
	if ( gubFact[ VR_FACT_BUBBA_BACK_WITH_MERC ] != BUBBA_JAILER && !gubFact[ VR_FACT_SPECK_TOLD_OF_BUBBA_AMENDS ] && !IsMercDead( VR_BUBBA ) )
	{
		if ( fMark )
			gubFact[ VR_FACT_SPECK_TOLD_OF_BUBBA_AMENDS ] = TRUE;
		*pusQuote = VR_SPECK_QUOTE_BUBBA_IS_BACK;
		return( TRUE );
	}

	return( FALSE );
}

// --- the test step ---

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
		// as a click on the button (NumberedMsgBoxCallback); 99 is ESC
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
