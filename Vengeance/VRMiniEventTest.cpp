#include "VRMiniEventTest.h"
#include "MiniEvents.h"
#include "MessageBoxScreen.h"
#include "GameSettings.h"
#include "Game Events.h"
#include "Game Event Hook.h"
#include "LaptopSave.h"
#include "Overhead.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Assignments.h"
#include "strategic.h"
#include "strategicmap.h"
#include "Campaign Types.h"
#include "Strategic Town Loyalty.h"
#include "Town Militia.h"
#include "Text.h"
#include <string>
#include <sstream>
#include <stdlib.h>

extern CHAR16 gzUserDefinedButton1[ 128 ];
extern CHAR16 gzUserDefinedButton2[ 128 ];
extern BOOLEAN gfInMsgBox;

// V:R's script plays number n of its open events for 1000 + n
#define OPEN_EVENTS_FROM	1000

// how many of each the script has; another number would stop the game with a script error
#define OPEN_EVENTS			31
#define FOLLOW_UPS			16

static std::string MercTraits( const SOLDIERTYPE* pSoldier )
{
	// what the soldier has, and what his profile has if that is something else
	std::ostringstream own, filed;
	for ( INT32 i = 0; i < 30; ++i )
	{
		if ( pSoldier->stats.ubSkillTraits[ i ] )
			own << " " << (INT32)pSoldier->stats.ubSkillTraits[ i ];
		if ( gMercProfiles[ pSoldier->ubProfile ].bSkillTraits[ i ] )
			filed << " " << (INT32)gMercProfiles[ pSoldier->ubProfile ].bSkillTraits[ i ];
	}
	return( own.str() == filed.str() ? own.str() : own.str() + " (FAULT: his profile has" + filed.str() + ")" );
}

static void Report( const std::string& label, VRMiniEventLog Log )
{
	INT32 iGreen = 0, iRegular = 0, iElite = 0;
	for ( INT16 sY = 1; sY <= 16; ++sY )
	{
		for ( INT16 sX = 1; sX <= 16; ++sX )
		{
			iGreen += MilitiaInSectorOfRank( sX, sY, GREEN_MILITIA );
			iRegular += MilitiaInSectorOfRank( sX, sY, REGULAR_MILITIA );
			iElite += MilitiaInSectorOfRank( sX, sY, ELITE_MILITIA );
		}
	}
	Log( "MINIEVENT report %s: mini events on %d (%d to %d hours apart); money %d, intel %.0f, militia %d green, %d regular, %d elite", label.c_str(),
		(INT32)gGameExternalOptions.fMiniEventsEnabled, (INT32)gGameExternalOptions.fMiniEventsMinHoursBetweenEvents,
		(INT32)gGameExternalOptions.fMiniEventsMaxHoursBetweenEvents, (INT32)LaptopSaveInfo.iCurrentBalance, LaptopSaveInfo.dIntelPool, iGreen, iRegular, iElite );

	for ( INT8 bTown = FIRST_TOWN; bTown < NUM_TOWNS; ++bTown )
	{
		if ( gTownLoyalty[ bTown ].fStarted )
			Log( "MINIEVENT   loyalty %ls: %d (%d of the next point)", pTownNames[ bTown ], (INT32)gTownLoyalty[ bTown ].ubRating, (INT32)gTownLoyalty[ bTown ].sChange );
	}

	for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* p = id;
		if ( !p || !p->bActive || ( p->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
			continue;
		Log( "MINIEVENT   %d \"%ls\" in %c%d level %d: life %d of %d, breath limit %d, morale %d (events %d), str %d agi %d dex %d wis %d ldr %d mrk %d mec %d exp %d med %d, traits%s, away %d hours (assignment %d)",
			(INT32)p->ubProfile, p->GetName(), (char)( 'A' + p->sSectorY - 1 ), (INT32)p->sSectorX, (INT32)p->bSectorZ, (INT32)p->stats.bLife, (INT32)p->stats.bLifeMax,
			(INT32)p->bBreathMax, (INT32)p->aiData.bMorale, (INT32)p->aiData.bStrategicMoraleMod, (INT32)p->stats.bStrength, (INT32)p->stats.bAgility, (INT32)p->stats.bDexterity,
			(INT32)p->stats.bWisdom, (INT32)p->stats.bLeadership, (INT32)p->stats.bMarksmanship, (INT32)p->stats.bMechanical, (INT32)p->stats.bExplosive, (INT32)p->stats.bMedical,
			MercTraits( p ).c_str(), (INT32)p->ubHoursRemainingOnMiniEvent, (INT32)p->bAssignment );
	}

	INT32 iQueued = 0;
	for ( const STRATEGICEVENT* pEvent = gpEventList; pEvent; pEvent = pEvent->next )
	{
		if ( pEvent->ubCallbackID != EVENT_MINIEVENT )
			continue;
		++iQueued;
		const UINT32 uiMinutes = pEvent->uiTimeStamp / 60;	// the queue counts in seconds
		Log( "MINIEVENT   queued: day %d %02d:%02d, %s %d", (INT32)( uiMinutes / 1440 ), (INT32)( uiMinutes % 1440 / 60 ), (INT32)( uiMinutes % 60 ),
			pEvent->uiParam ? "follow-up" : "any event", (INT32)pEvent->uiParam );
	}
	if ( !iQueued )
		Log( "MINIEVENT   queued: none" );
}

void VRMiniEventTest( const char* szLine, VRMiniEventLog Log )
{
	std::istringstream in( szLine ? szLine : "" );
	std::string what, word;
	in >> what >> word;
	const INT32 iNumber = atoi( word.c_str() );

	if ( what == "report" )
	{
		Report( word, Log );
	}
	else if ( what == "fire" || what == "follow" )
	{
		if ( !gGameExternalOptions.fMiniEventsEnabled )
			Log( "MINIEVENT %s: FAULT, mini events are off in this setup", what.c_str() );
		else if ( iNumber < 1 || iNumber > ( what == "fire" ? OPEN_EVENTS : FOLLOW_UPS ) )
			Log( "MINIEVENT %s: FAULT, needs a number from 1 to %d", what.c_str(), what == "fire" ? OPEN_EVENTS : FOLLOW_UPS );
		else if ( gfInMsgBox )
			Log( "MINIEVENT %s %d: FAULT, another box is on the screen", what.c_str(), iNumber );
		else if ( gTacticalStatus.uiFlags & INCOMBAT )
			Log( "MINIEVENT %s %d: FAULT, no event comes up during a fight", what.c_str(), iNumber );
		else if ( gTacticalStatus.fEnemyInSector )
			Log( "MINIEVENT %s %d: FAULT, no event comes up with enemies in the loaded sector", what.c_str(), iNumber );
		else
		{
			gzUserDefinedButton1[ 0 ] = gzUserDefinedButton2[ 0 ] = 0;
			CheckMiniEvents( what == "fire" ? OPEN_EVENTS_FROM + iNumber : iNumber );
			if ( gzUserDefinedButton1[ 0 ] )
				Log( "MINIEVENT %s %d: \"%ls\" or \"%ls\"", what.c_str(), iNumber, gzUserDefinedButton1, gzUserDefinedButton2 );
			else
				Log( "MINIEVENT %s %d: FAULT, no event came up", what.c_str(), iNumber );
		}
	}
	else if ( what == "answer" && ( word == "top" || word == "bottom" ) )
	{
		// the box has no keys for its two buttons, so that nobody answers it by accident
		if ( !gfInMsgBox || !( gMsgBox.usFlags & MSG_BOX_FLAG_WIDE_BUTTONS ) )
			Log( "MINIEVENT answer: FAULT, no mini event is asking" );
		else
		{
			Log( "MINIEVENT answer %s: \"%ls\"", word.c_str(), word == "top" ? gzUserDefinedButton1 : gzUserDefinedButton2 );
			gMsgBox.bHandled = ( word == "top" ) ? MSG_BOX_RETURN_YES : MSG_BOX_RETURN_NO;
		}
	}
	else if ( what == "clear" )
	{
		DeleteAllStrategicEventsOfType( EVENT_MINIEVENT );
		Log( "MINIEVENT clear: nothing is queued any more" );
	}
	else
	{
		Log( "MINIEVENT: FAULT, not understood: %s", szLine ? szLine : "" );
	}
}
