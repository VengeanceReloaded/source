#include "VRMilitiaCommander.h"
#include "VRMilitiaCommand.h"
#include "VRSaveGame.h"
#include "VRText.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Overhead.h"
#include "PopUpBox.h"
#include "message.h"
#include "Font Control.h"
#include "SaveLoadGame.h"
#include "BufferMan.h"
#include "Strategic Movement.h"
#include "strategicmap.h"
#include "strategic.h"
#include "Campaign Types.h"
#include "Town Militia.h"
#include "Queen Command.h"
#include "Map Screen Interface Map.h"
#include "PreBattle Interface.h"
#include "Game Clock.h"
#include "GameSettings.h"
#include "random.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

// A merc who has been told to command. Mercs who decide nothing are not in the list.
struct MilitiaCommander
{
	ProfileID	usProfile;
	UINT8		ubStance;		// a VRMilitiaStance, never VR_MILITIA_STANCE_NONE
	UINT8		ubFiller;
	UINT32		uiNextLook;		// the minute he next looks at the map
};

static_assert( sizeof( MilitiaCommander ) == 8, "the saved militia commander changed size" );

static std::vector<MilitiaCommander> gCommanders;

// ---------------------------------------------------------------------------------------------------------
// Who commands

static INT32 FindCommander( ProfileID usProfile )
{
	for ( UINT32 uiCommander = 0; uiCommander < gCommanders.size(); ++uiCommander )
	{
		if ( gCommanders[ uiCommander ].usProfile == usProfile )
			return( (INT32)uiCommander );
	}
	return( -1 );
}

UINT8 VRMilitiaStanceOf( ProfileID usProfile )
{
	const INT32 iCommander = FindCommander( usProfile );

	return( iCommander < 0 ? (UINT8)VR_MILITIA_STANCE_NONE : gCommanders[ iCommander ].ubStance );
}

void VRSetMilitiaStance( ProfileID usProfile, UINT8 ubStance )
{
	const INT32 iCommander = FindCommander( usProfile );

	if ( ubStance == VR_MILITIA_STANCE_NONE || ubStance >= VR_MILITIA_STANCES )
	{
		if ( iCommander >= 0 )
			gCommanders.erase( gCommanders.begin() + iCommander );
		return;
	}

	if ( iCommander >= 0 )
	{
		gCommanders[ iCommander ].ubStance = ubStance;
		return;
	}

	// he looks at the map for the first time on the next full hour
	MilitiaCommander commander = { usProfile, ubStance, 0, 0 };
	gCommanders.push_back( commander );
}

// ---------------------------------------------------------------------------------------------------------
// The lines in 1.13's "Militia" assignment menu

static VRTextId StanceLine( INT32 iStance )
{
	switch ( iStance )
	{
		case VR_MILITIA_STANCE_DEFENSIVE:	return( VR_TEXT_MILITIA_MENU_DEFENSIVE );
		case VR_MILITIA_STANCE_BALANCED:	return( VR_TEXT_MILITIA_MENU_BALANCED );
		case VR_MILITIA_STANCE_AGGRESSIVE:	return( VR_TEXT_MILITIA_MENU_AGGRESSIVE );
	}
	return( VR_TEXT_MILITIA_MENU_NONE );
}

static VRTextId StanceHelp( INT32 iStance )
{
	switch ( iStance )
	{
		case VR_MILITIA_STANCE_DEFENSIVE:	return( VR_TEXT_MILITIA_HELP_DEFENSIVE );
		case VR_MILITIA_STANCE_BALANCED:	return( VR_TEXT_MILITIA_HELP_BALANCED );
		case VR_MILITIA_STANCE_AGGRESSIVE:	return( VR_TEXT_MILITIA_HELP_AGGRESSIVE );
	}
	return( VR_TEXT_MILITIA_HELP_NONE );
}

void VRMilitiaMenuAddLines( void )
{
	UINT32 hStringHandle = 0;

	for ( INT32 iStance = 0; iStance < VR_MILITIA_STANCES; ++iStance )
		AddMonoString( &hStringHandle, (STR16)VRText( StanceLine( iStance ) ) );
}

void VRMilitiaMenuShade( INT32 hBox, SOLDIERTYPE* pSoldier )
{
	// the lines stand above the menu's last one, "Cancel"
	const INT32 iFirstLine = (INT32)GetNumberOfLinesOfTextInBox( hBox ) - 1 - VR_MILITIA_MENU_LINES;
	if ( !pSoldier || iFirstLine < 0 )
		return;

	// the one that holds in the menu's second colour
	const INT32 iHolds = VRMilitiaStanceOf( pSoldier->ubProfile );
	for ( INT32 iStance = 0; iStance < VR_MILITIA_STANCES; ++iStance )
	{
		UnShadeStringInBox( hBox, iFirstLine + iStance );
		if ( iStance == iHolds )
			SecondaryShadeStringInBox( hBox, iFirstLine + iStance );
		else
			UnSecondaryShadeStringInBox( hBox, iFirstLine + iStance );
	}
}

INT32 VRMilitiaMenuRegions( MOUSE_REGION* pRegions, INT32 iCount, INT32 iLeft, INT32 iTop, INT32 iWidth, INT32 iLineHeight,
	INT32 iFirstValue, MOUSE_CALLBACK MoveCallback, MOUSE_CALLBACK ClickCallback )
{
	for ( INT32 iStance = 0; iStance < VR_MILITIA_STANCES; ++iStance )
	{
		MSYS_DefineRegion( &pRegions[ iCount ], (UINT16)iLeft, (UINT16)( iTop + iLineHeight * iCount ), (UINT16)( iLeft + iWidth ),
			(UINT16)( iTop + iLineHeight * ( iCount + 1 ) ), MSYS_PRIORITY_HIGHEST - 4, MSYS_NO_CURSOR, MoveCallback, ClickCallback );
		MSYS_SetRegionUserData( &pRegions[ iCount ], 0, iCount );
		MSYS_SetRegionUserData( &pRegions[ iCount ], 1, iFirstValue + iStance );
		SetRegionFastHelpText( &pRegions[ iCount ], (STR16)VRText( StanceHelp( iStance ) ) );
		++iCount;
	}
	return( iCount );
}

void VRMilitiaMenuClicked( SOLDIERTYPE* pSoldier, INT32 iStance, INT32 iReason )
{
	if ( !pSoldier || !pSoldier->bActive || !( iReason & MSYS_CALLBACK_REASON_LBUTTON_UP ) )
		return;

	if ( iStance < 0 || iStance >= VR_MILITIA_STANCES )
		return;

	// the menu stays open: the mark moves to the line that was clicked
	const UINT8 ubBefore = VRMilitiaStanceOf( pSoldier->ubProfile );
	VRSetMilitiaStance( pSoldier->ubProfile, (UINT8)iStance );
	MarkAllBoxesAsAltered();

	if ( ubBefore == VR_MILITIA_STANCE_NONE && iStance != VR_MILITIA_STANCE_NONE )
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, VRText( VR_TEXT_MILITIA_NOW_COMMANDS ), pSoldier->GetName() );
	else if ( ubBefore != VR_MILITIA_STANCE_NONE && iStance == VR_MILITIA_STANCE_NONE )
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, VRText( VR_TEXT_MILITIA_NO_LONGER_COMMANDS ), pSoldier->GetName() );
}

// ---------------------------------------------------------------------------------------------------------
// What a commander goes by

enum
{
	PATROL_NONE = 0,
	PATROL_ROADS,		// the road sectors next to what we hold
	PATROL_WIDE,		// every sector next to what we hold, and the road sectors one further out
};

struct StanceRules
{
	INT32	iOddsTimesTwo;	// militia he wants for every two enemies before he attacks
	INT32	iRange;			// how many sectors from a held town or SAM site he attacks; -1: only inside a town we hold part of
	INT32	iKeeps;			// per cent of a full garrison he keeps in every sector we hold
	INT32	iPatrols;
};

static const StanceRules gRules[ VR_MILITIA_STANCES ] =
{
	{ 0, -1, 100, PATROL_NONE },	// commands nothing
	{ 4, -1, 100, PATROL_NONE },	// defensive
	{ 3, 1, 75, PATROL_ROADS },		// balanced
	{ 2, 3, 50, PATROL_WIDE },		// aggressive
};

#define VR_MILITIA_NEARBY			3		// sectors: how far he sends militia for a garrison, a picket or an attack
#define VR_MILITIA_PICKET			2		// militia in a picket
#define VR_MILITIA_GUESS			25		// points of error more where the map shows no count
#define VR_MILITIA_SAM_PLACE		1000	// a SAM site outside the towns is a place of its own: this plus its sector
#define VR_MILITIA_NO_TEST_ERROR	-1000

// A commander who is awake and can lead, for the length of one hourly round.
struct AwakeCommander
{
	INT32			iIndex;			// in gAwake
	INT32			iRecord;		// in gCommanders
	SOLDIERTYPE*	pSoldier;
	UINT8			ubStance;
	INT32			iLeadership;
	INT32			iCap;			// militia in one group of his
	INT32			iFree;			// groups he may still send
	BOOLEAN			fLooks;			// it is his turn to look at the map
};

// What a commander sees of a sector: what the game knows of our side, what the player's map shows of the enemy.
struct SectorView
{
	BOOLEAN				fHeld;			// a town or SAM site sector in our hands, where militia belong
	BOOLEAN				fBusy;			// a battle is on there or about to be: hands off
	INT32				iPlace;			// the town or SAM site a held sector belongs to; 0 otherwise
	INT32				iFromHeld;		// sectors to the nearest held one
	INT32				iStanding;		// militia standing there
	INT32				iComing;		// militia on their way there
	INT32				iEnemies;		// enemies there, if the map shows any
	BOOLEAN				fCounted;		// and whether it shows how many
	INT32				iThreat;		// enemies the map shows on their way there
	BOOLEAN				fThreatCounted;
	UINT32				uiThreatArrives;
	INT32				iCommander;		// who decides for the militia there, in gAwake; -1 nobody
	VR_MILITIA_LEADER	leader;			// how he reaches them
};

static std::vector<AwakeCommander>	gAwake;
static SectorView					gView[ 17 ][ 17 ];		// [ row ][ column ], from 1
static VRMilitiaLog					gNote = NULL;			// a test wants to read what he weighs
static INT32						giTestError = VR_MILITIA_NO_TEST_ERROR;

static void Note( const char* szFormat, ... )
{
	if ( !gNote )
		return;

	char szLine[ 400 ];
	va_list args;
	va_start( args, szFormat );
	vsnprintf( szLine, sizeof( szLine ), szFormat, args );
	va_end( args );
	szLine[ sizeof( szLine ) - 1 ] = 0;

	gNote( "  %s", szLine );
}

static INT32 Standing( INT32 iX, INT32 iY )
{
	return( MilitiaInSectorOfRankStationary( (INT16)iX, (INT16)iY, GREEN_MILITIA ) + MilitiaInSectorOfRankStationary( (INT16)iX, (INT16)iY, REGULAR_MILITIA ) +
		MilitiaInSectorOfRankStationary( (INT16)iX, (INT16)iY, ELITE_MILITIA ) );
}

// "Never touches the sector of a running battle": enemies together with militia or mercs, the sector the
// game has loaded with enemies in it, and the sector the battle screen is up for.
static BOOLEAN BattleIn( INT32 iX, INT32 iY, INT32 iStanding, INT32 iEnemies )
{
	if ( iEnemies > 0 && ( iStanding > 0 || PlayerMercsInSector( (UINT8)iX, (UINT8)iY, 0 ) > 0 ) )
		return( TRUE );

	if ( iX == gWorldSectorX && iY == gWorldSectorY && gbWorldSectorZ == 0 && ( gTacticalStatus.fEnemyInSector || ( gTacticalStatus.uiFlags & INCOMBAT ) ) )
		return( TRUE );

	return( IsPreBattleInterfaceActive() && gubPBSectorX == iX && gubPBSectorY == iY && gubPBSectorZ == 0 );
}

static void BuildView( void )
{
	memset( gView, 0, sizeof( gView ) );

	for ( INT32 iY = 1; iY <= 16; ++iY )
	{
		for ( INT32 iX = 1; iX <= 16; ++iX )
		{
			SectorView& view = gView[ iY ][ iX ];
			const INT32 iEnemies = NumNonPlayerTeamMembersInSector( (INT16)iX, (INT16)iY, ENEMY_TEAM );
			const UINT32 uiKnows = WhatPlayerKnowsAboutEnemiesInSector( (INT16)iX, (INT16)iY );

			view.iStanding = Standing( iX, iY );
			view.iComing = VRMilitiaHeadingFor( (INT16)iX, (INT16)iY );
			view.fBusy = BattleIn( iX, iY, view.iStanding, iEnemies );
			view.iFromHeld = 99;
			view.iCommander = -1;

			if ( iEnemies > 0 && uiKnows != KNOWS_NOTHING )
			{
				view.iEnemies = iEnemies;
				view.fCounted = ( uiKnows == KNOWS_THEYRE_THERE_AND_HOW_MANY || uiKnows == KNOWS_THEYRE_THERE_AND_WHERE_GOING_AND_HOW_MANY );
			}

			if ( !StrategicMap[ CALCULATE_STRATEGIC_INDEX( iX, iY ) ].fEnemyControlled && MilitiaTrainingAllowedInSector( (INT16)iX, (INT16)iY, 0 ) )
			{
				const UINT8 ubTown = GetTownIdForSector( (INT16)iX, (INT16)iY );
				view.fHeld = TRUE;
				view.iPlace = ( ubTown != BLANK_SECTOR ) ? ubTown : VR_MILITIA_SAM_PLACE + SECTOR( iX, iY );
			}

			// the better leader decides; of equals the closer one
			for ( UINT32 uiAwake = 0; uiAwake < gAwake.size(); ++uiAwake )
			{
				VR_MILITIA_LEADER leader;
				if ( !VRMilitiaReachOf( gAwake[ uiAwake ].pSoldier, (INT16)iX, (INT16)iY, &leader ) )
					continue;

				if ( view.iCommander < 0 || leader.iLeadership > view.leader.iLeadership ||
					( leader.iLeadership == view.leader.iLeadership && leader.ubReach < view.leader.ubReach ) )
				{
					view.iCommander = (INT32)uiAwake;
					view.leader = leader;
				}
			}
		}
	}

	// how far every sector is from what we hold
	for ( INT32 iY = 1; iY <= 16; ++iY )
	{
		for ( INT32 iX = 1; iX <= 16; ++iX )
		{
			if ( !gView[ iY ][ iX ].fHeld )
				continue;

			for ( INT32 iOtherY = 1; iOtherY <= 16; ++iOtherY )
			{
				for ( INT32 iOtherX = 1; iOtherX <= 16; ++iOtherX )
					gView[ iOtherY ][ iOtherX ].iFromHeld = min( gView[ iOtherY ][ iOtherX ].iFromHeld, abs( iOtherX - iX ) + abs( iOtherY - iY ) );
			}
		}
	}

	// enemy groups on the march whose next sector the map shows, and that sector is ours
	for ( GROUP* pGroup = gpGroupList; pGroup; pGroup = pGroup->next )
	{
		if ( pGroup->usGroupTeam != ENEMY_TEAM || !pGroup->fBetweenSectors || pGroup->ubSectorZ != 0 || pGroup->ubGroupSize == 0 )
			continue;

		const INT32 iX = pGroup->ubSectorX, iY = pGroup->ubSectorY, iNextX = pGroup->ubNextX, iNextY = pGroup->ubNextY;
		if ( iX < 1 || iX > 16 || iY < 1 || iY > 16 || iNextX < 1 || iNextX > 16 || iNextY < 1 || iNextY > 16 || ( iX == iNextX && iY == iNextY ) )
			continue;

		const UINT32 uiKnows = WhatPlayerKnowsAboutEnemiesInSector( (INT16)iX, (INT16)iY );
		if ( uiKnows != KNOWS_THEYRE_THERE_AND_WHERE_GOING && uiKnows != KNOWS_THEYRE_THERE_AND_WHERE_GOING_AND_HOW_MANY )
			continue;

		SectorView& target = gView[ iNextY ][ iNextX ];
		if ( !target.fHeld )
			continue;

		if ( target.iThreat == 0 )
		{
			target.fThreatCounted = TRUE;
			target.uiThreatArrives = pGroup->uiArrivalTime;
		}
		target.iThreat += pGroup->ubGroupSize;
		target.uiThreatArrives = min( target.uiThreatArrives, pGroup->uiArrivalTime );
		if ( uiKnows != KNOWS_THEYRE_THERE_AND_WHERE_GOING_AND_HOW_MANY )
			target.fThreatCounted = FALSE;
	}
}

// A town or SAM site as a whole: the sectors of it we hold, and the militia in and on their way to them.
static void PlaceTotals( INT32 iPlace, INT32* piSectors, INT32* piStanding, INT32* piComing )
{
	*piSectors = 0;
	*piStanding = 0;
	*piComing = 0;

	for ( INT32 iY = 1; iY <= 16; ++iY )
	{
		for ( INT32 iX = 1; iX <= 16; ++iX )
		{
			if ( gView[ iY ][ iX ].iPlace != iPlace )
				continue;

			++*piSectors;
			*piStanding += gView[ iY ][ iX ].iStanding;
			*piComing += gView[ iY ][ iX ].iComing;
		}
	}
}

// What a behaviour keeps in every sector we hold: its share of a full garrison.
static INT32 SectorKeeps( INT32 iStance )
{
	return( ( gGameExternalOptions.iMaxMilitiaPerSector * gRules[ iStance ].iKeeps + 99 ) / 100 );
}

// Is the sector one where this behaviour keeps a picket?
static BOOLEAN IsPicket( INT32 iX, INT32 iY, INT32 iStance )
{
	const INT32 iPatrols = gRules[ iStance ].iPatrols;
	const INT32 iFromHeld = gView[ iY ][ iX ].iFromHeld;

	if ( iPatrols == PATROL_NONE || iFromHeld < 1 || iFromHeld > 2 )
		return( FALSE );

	if ( GetTownIdForSector( (INT16)iX, (INT16)iY ) != BLANK_SECTOR || IsThisSectorASAMSector( (INT16)iX, (INT16)iY, 0 ) || SectorIsImpassable( (INT16)SECTOR( iX, iY ) ) )
		return( FALSE );

	if ( IsSectorRoad( (INT16)iX, (INT16)iY ) )
		return( iFromHeld == 1 || iPatrols == PATROL_WIDE );

	return( iFromHeld == 1 && iPatrols == PATROL_WIDE );
}

// The militia of a sector this commander can send away.
// iHalfOfPlace: the town that is in danger, whose other sectors give up to half of theirs; 0 for any other task.
static INT32 Gives( const AwakeCommander& commander, INT32 iX, INT32 iY, INT32 iHalfOfPlace )
{
	const SectorView& view = gView[ iY ][ iX ];

	// not his to command, a battle, or the enemy is on his way there
	if ( view.iCommander != commander.iIndex || view.fBusy || view.iThreat > 0 || view.iStanding <= 0 )
		return( 0 );

	if ( iHalfOfPlace && view.iPlace == iHalfOfPlace )
		return( view.iStanding / 2 );

	// what stands there beyond what his behaviour keeps in a sector
	if ( view.fHeld )
		return( max( 0, view.iStanding - SectorKeeps( commander.ubStance ) ) );

	// outside the towns: all of them but the picket he keeps there
	return( max( 0, view.iStanding - ( IsPicket( iX, iY, commander.ubStance ) ? VR_MILITIA_PICKET : 0 ) ) );
}

static BOOLEAN Holds( const std::vector<INT32>& list, INT32 iValue )
{
	for ( UINT32 uiEntry = 0; uiEntry < list.size(); ++uiEntry )
	{
		if ( list[ uiEntry ] == iValue )
			return( TRUE );
	}
	return( FALSE );
}

// The nearest sector that can give at least so many militia for a task in this one.
// iNotPlace: sectors of this place do not count (they are the place that is being topped up).
// fAgainstEnemies: not militia who have refused him an order against enemies and still do.
static BOOLEAN FindSource( const AwakeCommander& commander, INT32 iToX, INT32 iToY, INT32 iAtLeast, INT32 iHalfOfPlace, INT32 iNotPlace,
	BOOLEAN fAgainstEnemies, const std::vector<INT32>& tried, INT32* piX, INT32* piY, INT32* piGives )
{
	INT32 iNearest = VR_MILITIA_NEARBY + 1;

	for ( INT32 iY = 1; iY <= 16; ++iY )
	{
		for ( INT32 iX = 1; iX <= 16; ++iX )
		{
			const INT32 iDistance = abs( iX - iToX ) + abs( iY - iToY );
			if ( iDistance == 0 || iDistance >= iNearest )
				continue;

			if ( ( iNotPlace && gView[ iY ][ iX ].iPlace == iNotPlace ) || Holds( tried, SECTOR( iX, iY ) ) )
				continue;

			const INT32 iGives = Gives( commander, iX, iY, iHalfOfPlace );
			if ( iGives < max( 1, iAtLeast ) )
				continue;

			if ( fAgainstEnemies && VRMilitiaRefusalHoursLeft( (INT16)iX, (INT16)iY, commander.pSoldier->ubProfile ) > 0 )
				continue;

			iNearest = iDistance;
			*piX = iX;
			*piY = iY;
			*piGives = iGives;
		}
	}
	return( iNearest <= VR_MILITIA_NEARBY );
}

// How many enemies he takes a force for: off by up to ( 100 - leadership ) / 2 per cent either way, and by
// more where the map shows no count. Drawn once for every force he weighs.
static INT32 Estimate( const AwakeCommander& commander, INT32 iEnemies, BOOLEAN fCounted )
{
	const INT32 iUpTo = ( 100 - commander.iLeadership ) / 2 + ( fCounted ? 0 : VR_MILITIA_GUESS );
	INT32 iError = (INT32)Random( (UINT32)( 2 * iUpTo + 1 ) ) - iUpTo;

	if ( giTestError != VR_MILITIA_NO_TEST_ERROR )
		iError = max( -iUpTo, min( iUpTo, giTestError ) );

	return( max( 1, ( iEnemies * ( 100 + iError ) + 50 ) / 100 ) );
}

// One group goes, by the commander's own leadership and reach: no more than he can send with one order, after
// his delay, and the militia may refuse him. Returns how many went.
static INT32 Send( AwakeCommander& commander, INT32 iFromX, INT32 iFromY, INT32 iToX, INT32 iToY, INT32 iCount, BOOLEAN fBestFirst,
	INT32 iJudgeAs, UINT32 uiArriveBy, INT32* piDelayHours, INT32* piResult = NULL )
{
	SectorView& from = gView[ iFromY ][ iFromX ];
	VR_MILITIA_ORDER order;
	INT32 iLeft = min( iCount, commander.iCap );
	const INT32 iGreens = MilitiaInSectorOfRankStationary( (INT16)iFromX, (INT16)iFromY, GREEN_MILITIA );
	const INT32 iRegulars = MilitiaInSectorOfRankStationary( (INT16)iFromX, (INT16)iFromY, REGULAR_MILITIA );
	const INT32 iElites = MilitiaInSectorOfRankStationary( (INT16)iFromX, (INT16)iFromY, ELITE_MILITIA );

	memset( &order, 0, sizeof( order ) );
	order.sFromX = (INT16)iFromX;
	order.sFromY = (INT16)iFromY;
	order.sToX = (INT16)iToX;
	order.sToY = (INT16)iToY;
	order.fCommanders = TRUE;
	order.iJudgeAs = iJudgeAs;
	order.uiArriveBy = uiArriveBy;

	// the best of them against the enemy, the least of them to stand guard
	if ( fBestFirst )
	{
		order.usElites = (UINT16)min( iLeft, iElites );
		iLeft -= order.usElites;
		order.usRegulars = (UINT16)min( iLeft, iRegulars );
		iLeft -= order.usRegulars;
		order.usGreens = (UINT16)min( iLeft, iGreens );
	}
	else
	{
		order.usGreens = (UINT16)min( iLeft, iGreens );
		iLeft -= order.usGreens;
		order.usRegulars = (UINT16)min( iLeft, iRegulars );
		iLeft -= order.usRegulars;
		order.usElites = (UINT16)min( iLeft, iElites );
	}

	const UINT8 ubGroupID = VRMilitiaIssueOrderBy( from.leader, &order );

	Note( "order: %d from (%d, %d) to (%d, %d): %s, chance of refusal %d; group %d with %d, sets off in %d h, there at minute %u",
		min( iCount, commander.iCap ), iFromX, iFromY, iToX, iToY, VRMilitiaOrderResultName( order.iResult ), order.iChance,
		(INT32)ubGroupID, order.iSent, order.iDelayHours, order.uiArrives );

	if ( piResult )
		*piResult = order.iResult;
	if ( !ubGroupID )
		return( 0 );

	from.iStanding -= order.iSent;
	gView[ iToY ][ iToX ].iComing += order.iSent;
	--commander.iFree;
	*piDelayHours = order.iDelayHours;
	return( order.iSent );
}

// "Full chat": every order of his leaves a line that says what it is for.
static void Tell( const AwakeCommander& commander, VRTextId line, INT32 iMilitia, INT32 iFromX, INT32 iFromY, INT32 iToX, INT32 iToY, INT32 iDelayHours )
{
	CHAR16 szText[ 400 ];
	CHAR16 szWait[ 80 ];
	CHAR16 szFrom[ 16 ];
	CHAR16 szTo[ 16 ];

	GetShortSectorString( (INT16)iFromX, (INT16)iFromY, szFrom );
	GetShortSectorString( (INT16)iToX, (INT16)iToY, szTo );
	swprintf( szText, 300, VRText( line ), commander.pSoldier->GetName(), iMilitia, szFrom, szTo );

	if ( iDelayHours > 0 )
	{
		swprintf( szWait, 80, VRText( VR_TEXT_MILITIA_CMD_SET_OFF ), iDelayHours );
		wcscat( szText, L" " );
		wcscat( szText, szWait );
	}

	ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, L"%s", szText );
}

// ---------------------------------------------------------------------------------------------------------
// What he does, first things first

// Garrison: a sector of ours with less than his behaviour keeps there is topped up from spare militia
// nearby. After that, inside a town, a sector with less than half the town's share is brought up to it
// from the town's fullest sector, spare or not.
static void Garrison( AwakeCommander& commander )
{
	const INT32 iMax = gGameExternalOptions.iMaxMilitiaPerSector;
	const INT32 iKeeps = SectorKeeps( commander.ubStance );

	for ( INT32 iY = 1; iY <= 16; ++iY )
	{
		for ( INT32 iX = 1; iX <= 16 && commander.iFree > 0; ++iX )
		{
			const SectorView& view = gView[ iY ][ iX ];
			INT32 iNeeds = min( iKeeps, iMax ) - view.iStanding - view.iComing;
			if ( !view.fHeld || view.fBusy || view.iEnemies > 0 || iNeeds <= 0 )
				continue;

			std::vector<INT32> tried;
			INT32 iFromX = 0, iFromY = 0, iGives = 0;
			BOOLEAN fFound = FALSE;
			while ( iNeeds > 0 && commander.iFree > 0 && tried.size() < 3 &&
				FindSource( commander, iX, iY, 1, 0, 0, FALSE, tried, &iFromX, &iFromY, &iGives ) )
			{
				INT32 iDelayHours = 0;
				fFound = TRUE;
				tried.push_back( SECTOR( iFromX, iFromY ) );
				Note( "garrison: (%d, %d) has %d and %d coming, he keeps %d: (%d, %d) can give %d", iX, iY, view.iStanding, view.iComing, iKeeps, iFromX, iFromY, iGives );

				const INT32 iSent = Send( commander, iFromX, iFromY, iX, iY, min( iNeeds, iGives ), FALSE, 0, 0, &iDelayHours );
				if ( iSent > 0 )
				{
					Tell( commander, VR_TEXT_MILITIA_CMD_GARRISON, iSent, iFromX, iFromY, iX, iY, iDelayHours );
					iNeeds -= iSent;
				}
			}
			if ( !fFound )
				Note( "garrison: (%d, %d) has %d and %d coming, he keeps %d: no spare militia nearby", iX, iY, view.iStanding, view.iComing, iKeeps );
		}
	}

	std::vector<INT32> seen;
	for ( INT32 iY = 1; iY <= 16; ++iY )
	{
		for ( INT32 iX = 1; iX <= 16 && commander.iFree > 0; ++iX )
		{
			const INT32 iPlace = gView[ iY ][ iX ].iPlace;
			if ( !iPlace || Holds( seen, iPlace ) )
				continue;
			seen.push_back( iPlace );

			// the sector of the town with the fewest militia, and the one he commands with the most
			INT32 iSectors = 0, iStanding = 0, iComing = 0;
			INT32 iLowX = 0, iLowY = 0, iLow = 9999, iHighX = 0, iHighY = 0, iHigh = 0;
			PlaceTotals( iPlace, &iSectors, &iStanding, &iComing );

			for ( INT32 iInY = 1; iInY <= 16; ++iInY )
			{
				for ( INT32 iInX = 1; iInX <= 16; ++iInX )
				{
					const SectorView& in = gView[ iInY ][ iInX ];
					if ( in.iPlace != iPlace || in.fBusy || in.iEnemies > 0 )
						continue;

					if ( in.iStanding + in.iComing < iLow )
					{
						iLow = in.iStanding + in.iComing;
						iLowX = iInX;
						iLowY = iInY;
					}
					if ( in.iCommander == commander.iIndex && in.iThreat == 0 && in.iStanding > iHigh )
					{
						iHigh = in.iStanding;
						iHighX = iInX;
						iHighY = iInY;
					}
				}
			}

			const INT32 iShare = ( iStanding + iComing ) / iSectors;
			if ( iLow == 9999 || iLow * 2 >= iShare || iHigh <= iLow || ( iHighX == iLowX && iHighY == iLowY ) )
				continue;

			INT32 iDelayHours = 0;
			const INT32 iGive = min( iShare - iLow, ( iHigh - iLow ) / 2 );
			Note( "garrison: place %d has %d in %d sectors; (%d, %d) has %d, under half the share of %d: %d from (%d, %d), which has %d",
				iPlace, iStanding + iComing, iSectors, iLowX, iLowY, iLow, iShare, iGive, iHighX, iHighY, iHigh );

			const INT32 iSent = Send( commander, iHighX, iHighY, iLowX, iLowY, iGive, FALSE, 0, 0, &iDelayHours );
			if ( iSent > 0 )
				Tell( commander, VR_TEXT_MILITIA_CMD_GARRISON, iSent, iHighX, iHighY, iLowX, iLowY, iDelayHours );
		}
	}
}

// Reinforce: a sector of ours that enemies the map shows are marching on gets militia until it has what his
// behaviour would attack that many with, if they can be there before the enemy: from the other sectors of
// the town, which give up to half of theirs, and from spare militia nearby.
static void Reinforce( AwakeCommander& commander )
{
	const INT32 iMax = gGameExternalOptions.iMaxMilitiaPerSector;

	for ( INT32 iY = 1; iY <= 16; ++iY )
	{
		for ( INT32 iX = 1; iX <= 16 && commander.iFree > 0; ++iX )
		{
			const SectorView& view = gView[ iY ][ iX ];
			if ( !view.fHeld || view.iThreat <= 0 || view.fBusy || view.iEnemies > 0 )
				continue;

			const INT32 iExpects = Estimate( commander, view.iThreat, view.fThreatCounted );
			INT32 iNeeds = min( iMax, ( iExpects * gRules[ commander.ubStance ].iOddsTimesTwo + 1 ) / 2 ) - view.iStanding - view.iComing;

			Note( "reinforce: %d enemies are marching on (%d, %d), there at minute %u; he takes them for %d; it has %d and %d coming, he wants %d more",
				view.iThreat, iX, iY, view.uiThreatArrives, iExpects, view.iStanding, view.iComing, max( 0, iNeeds ) );

			std::vector<INT32> tried;
			INT32 iFromX = 0, iFromY = 0, iGives = 0;
			if ( iNeeds > 0 && !FindSource( commander, iX, iY, 1, view.iPlace, 0, FALSE, tried, &iFromX, &iFromY, &iGives ) )
				Note( "reinforce: nobody nearby to send" );

			while ( iNeeds > 0 && commander.iFree > 0 && tried.size() < 3 &&
				FindSource( commander, iX, iY, 1, view.iPlace, 0, FALSE, tried, &iFromX, &iFromY, &iGives ) )
			{
				INT32 iDelayHours = 0;
				tried.push_back( SECTOR( iFromX, iFromY ) );

				const INT32 iSent = Send( commander, iFromX, iFromY, iX, iY, min( iNeeds, iGives ), TRUE, 0, view.uiThreatArrives, &iDelayHours );
				if ( iSent > 0 )
				{
					Tell( commander, VR_TEXT_MILITIA_CMD_REINFORCE, iSent, iFromX, iFromY, iX, iY, iDelayHours );
					iNeeds -= iSent;
				}
			}
		}
	}
}

// How far his behaviour goes out to attack.
static BOOLEAN InAttackRange( const AwakeCommander& commander, INT32 iX, INT32 iY )
{
	const INT32 iRange = gRules[ commander.ubStance ].iRange;

	if ( iRange >= 0 || gView[ iY ][ iX ].fHeld )
		return( gView[ iY ][ iX ].iFromHeld <= max( 0, iRange ) );

	// "does not go out": only inside a town we hold a part of
	const UINT8 ubTown = GetTownIdForSector( (INT16)iX, (INT16)iY );
	if ( ubTown == BLANK_SECTOR )
		return( FALSE );

	for ( INT32 iInY = 1; iInY <= 16; ++iInY )
	{
		for ( INT32 iInX = 1; iInX <= 16; ++iInX )
		{
			if ( gView[ iInY ][ iInX ].fHeld && gView[ iInY ][ iInX ].iPlace == ubTown )
				return( TRUE );
		}
	}
	return( FALSE );
}

// Attack: enemies the map shows, groups and garrisons alike, where his behaviour goes and the spare militia
// of one sector nearby outnumber them by what his behaviour asks. The force goes as several groups if one
// order of his cannot send it, and the militia judge the order as one.
static void Attack( AwakeCommander& commander )
{
	// the nearest to what we hold first
	for ( INT32 iDistance = 0; iDistance <= VR_MILITIA_NEARBY; ++iDistance )
	{
		for ( INT32 iY = 1; iY <= 16; ++iY )
		{
			for ( INT32 iX = 1; iX <= 16 && commander.iFree > 0; ++iX )
			{
				const SectorView& view = gView[ iY ][ iX ];
				if ( view.iEnemies <= 0 || view.fBusy || view.iComing > 0 || min( view.iFromHeld, VR_MILITIA_NEARBY ) != iDistance || !InAttackRange( commander, iX, iY ) )
					continue;

				INT32 iFromX = 0, iFromY = 0, iGives = 0;
				std::vector<INT32> tried;
				const INT32 iExpects = Estimate( commander, view.iEnemies, view.fCounted );
				const INT32 iNeeds = ( iExpects * gRules[ commander.ubStance ].iOddsTimesTwo + 1 ) / 2;
				const INT32 iGroups = ( iNeeds + commander.iCap - 1 ) / commander.iCap;
				BOOLEAN fFound = ( iGroups <= commander.iFree ) &&
					FindSource( commander, iX, iY, iNeeds, 0, 0, TRUE, tried, &iFromX, &iFromY, &iGives );

				Note( "attack: (%d, %d) shows %d enemies, counted %d; he takes them for %d and wants %d militia in %d groups; he has them %d",
					iX, iY, view.iEnemies, (INT32)view.fCounted, iExpects, iNeeds, iGroups, (INT32)fFound );

				// from the nearest sector that has them; from the next one if there is no way from there but through other enemies
				while ( fFound )
				{
					INT32 iWent = 0, iDelayHours = 0, iResult = VR_MILITIA_ORDER_OBEYED;
					while ( iWent < iNeeds )
					{
						const INT32 iSent = Send( commander, iFromX, iFromY, iX, iY, iNeeds - iWent, TRUE, ( iWent == 0 ) ? iNeeds : -1, 0, &iDelayHours, &iResult );
						if ( iSent <= 0 )
							break;
						iWent += iSent;
					}
					if ( iWent > 0 )
						Tell( commander, VR_TEXT_MILITIA_CMD_ATTACK, iWent, iFromX, iFromY, iX, iY, iDelayHours );

					tried.push_back( SECTOR( iFromX, iFromY ) );
					fFound = ( iWent == 0 && iResult == VR_MILITIA_ORDER_NO_PATH && tried.size() < 3 &&
						FindSource( commander, iX, iY, iNeeds, 0, 0, TRUE, tried, &iFromX, &iFromY, &iGives ) );
				}
			}
		}
	}
}

// Patrol: a picket in every sector his behaviour watches, from spare militia nearby.
static void Patrol( AwakeCommander& commander )
{
	if ( gRules[ commander.ubStance ].iPatrols == PATROL_NONE )
		return;

	for ( INT32 iY = 1; iY <= 16; ++iY )
	{
		for ( INT32 iX = 1; iX <= 16 && commander.iFree > 0; ++iX )
		{
			const SectorView& view = gView[ iY ][ iX ];
			const INT32 iNeeds = VR_MILITIA_PICKET - view.iStanding - view.iComing;
			if ( iNeeds <= 0 || view.fBusy || view.iEnemies > 0 || !IsPicket( iX, iY, commander.ubStance ) )
				continue;

			INT32 iFromX = 0, iFromY = 0, iGives = 0, iDelayHours = 0, iSent = 0;
			std::vector<INT32> tried;
			BOOLEAN fFound = FindSource( commander, iX, iY, iNeeds, 0, 0, FALSE, tried, &iFromX, &iFromY, &iGives );

			Note( "patrol: (%d, %d) wants a picket, %d more; spare militia nearby %d", iX, iY, iNeeds, fFound ? iGives : 0 );

			// from the nearest sector that has them; from the next one if there is no way from there but through enemies
			while ( fFound && iSent == 0 )
			{
				iSent = Send( commander, iFromX, iFromY, iX, iY, iNeeds, FALSE, 0, 0, &iDelayHours );
				if ( iSent > 0 )
					Tell( commander, VR_TEXT_MILITIA_CMD_PATROL, iSent, iFromX, iFromY, iX, iY, iDelayHours );

				tried.push_back( SECTOR( iFromX, iFromY ) );
				fFound = ( tried.size() < 3 && FindSource( commander, iX, iY, iNeeds, 0, 0, FALSE, tried, &iFromX, &iFromY, &iGives ) );
			}
		}
	}
}

static void Look( AwakeCommander& commander )
{
	MilitiaCommander& record = gCommanders[ commander.iRecord ];
	const INT32 iHours = 3 + ( 100 - commander.iLeadership ) / 10;

	record.uiNextLook = GetWorldTotalMin() + (UINT32)iHours * 60;
	commander.iFree = max( 1, commander.iLeadership / 20 ) - VRMilitiaCommanderGroups( record.usProfile );

	Note( "profile %d looks at the map: leadership %d, behaviour %d, up to %d in a group, %d more groups; he looks again in %d h",
		(INT32)record.usProfile, commander.iLeadership, (INT32)commander.ubStance, commander.iCap, commander.iFree, iHours );

	if ( commander.iFree > 0 )
		Garrison( commander );
	if ( commander.iFree > 0 )
		Reinforce( commander );
	if ( commander.iFree > 0 )
		Attack( commander );
	if ( commander.iFree > 0 )
		Patrol( commander );
}

// The commanders who are awake and can lead. iLooks: the profile of the one who looks now whatever the hour,
// for a test; -1 for those whose hour has come; -2 for nobody.
static BOOLEAN FindAwake( INT32 iLooks )
{
	const UINT32 uiNow = GetWorldTotalMin();
	BOOLEAN fAnyoneLooks = FALSE;

	gAwake.clear();

	if ( !gGameExternalOptions.fMilitiaStrategicCommand || !gGameExternalOptions.fMilitiaStrategicCommand_MercRequired )
		return( FALSE );

	for ( UINT32 uiCommander = 0; uiCommander < gCommanders.size(); )
	{
		MilitiaCommander& record = gCommanders[ uiCommander ];
		SOLDIERTYPE* pSoldier = FindSoldierByProfileID( record.usProfile, TRUE );

		// who has left the team commands nobody
		if ( !pSoldier )
		{
			gCommanders.erase( gCommanders.begin() + uiCommander );
			continue;
		}
		++uiCommander;

		// a look that is further off than the slowest commander waits is left from another game
		if ( record.uiNextLook > uiNow + 13 * 60 )
			record.uiNextLook = 0;

		VR_MILITIA_LEADER self;
		if ( !VRMilitiaReachOf( pSoldier, pSoldier->sSectorX, pSoldier->sSectorY, &self ) )
			continue;

		AwakeCommander awake;
		memset( &awake, 0, sizeof( awake ) );
		awake.iIndex = (INT32)gAwake.size();
		awake.iRecord = (INT32)uiCommander - 1;
		awake.pSoldier = pSoldier;
		awake.ubStance = record.ubStance;
		awake.iLeadership = self.iLeadership;
		awake.iCap = VRMilitiaGroupCap( self.iLeadership );
		awake.fLooks = ( iLooks == -1 ) ? ( uiNow >= record.uiNextLook ) : ( iLooks == (INT32)record.usProfile );
		gAwake.push_back( awake );

		fAnyoneLooks = fAnyoneLooks || awake.fLooks;
	}
	return( fAnyoneLooks );
}

static void Round( INT32 iLooks )
{
	if ( !FindAwake( iLooks ) )
		return;

	BuildView();

	// the better leader first
	for ( ;; )
	{
		INT32 iBest = -1;
		for ( UINT32 uiAwake = 0; uiAwake < gAwake.size(); ++uiAwake )
		{
			if ( gAwake[ uiAwake ].fLooks && ( iBest < 0 || gAwake[ uiAwake ].iLeadership > gAwake[ iBest ].iLeadership ) )
				iBest = (INT32)uiAwake;
		}
		if ( iBest < 0 )
			break;

		gAwake[ iBest ].fLooks = FALSE;
		Look( gAwake[ iBest ] );
	}
}

void VRMilitiaCommandersHourly( void )
{
	Round( -1 );
}

void VRMilitiaNewGame( void )
{
	gCommanders.clear();
	gAwake.clear();
}

// ---------------------------------------------------------------------------------------------------------
// The save game: a count and the commanders

static BOOLEAN WriteBlock( HWFILE hFile, void* pData, UINT32 uiSize )
{
	UINT32 uiWritten = 0;
	FileWrite( hFile, pData, uiSize, &uiWritten );
	return( uiWritten == uiSize );
}

BOOLEAN VRSaveMilitiaCommanders( HWFILE hFile )
{
	UINT32 uiCount = (UINT32)gCommanders.size();
	if ( !WriteBlock( hFile, &uiCount, sizeof( uiCount ) ) )
		return( FALSE );

	for ( UINT32 uiCommander = 0; uiCommander < uiCount; ++uiCommander )
	{
		if ( !WriteBlock( hFile, &gCommanders[ uiCommander ], sizeof( MilitiaCommander ) ) )
			return( FALSE );
	}
	return( TRUE );
}

BOOLEAN VRLoadMilitiaCommanders( CHAR8** ppBuffer )
{
	gCommanders.clear();

	// saves from before the commander hold nobody who commands
	if ( gubVRLoadingSaveGameVersion < VR_SAVE_MILITIA_COMMANDERS )
		return( TRUE );

	UINT32 uiCount = 0;
	if ( !LoadDataFromBuffer( &uiCount, *ppBuffer, sizeof( uiCount ), "V:R militia commander count" ) )
		return( FALSE );
	if ( uiCount > NUM_PROFILES )
		return( FALSE );

	for ( UINT32 uiCommander = 0; uiCommander < uiCount; ++uiCommander )
	{
		MilitiaCommander commander;
		if ( !LoadDataFromBuffer( &commander, *ppBuffer, sizeof( commander ), "V:R militia commander" ) )
			return( FALSE );
		if ( commander.ubStance != VR_MILITIA_STANCE_NONE && commander.ubStance < VR_MILITIA_STANCES )
			gCommanders.push_back( commander );
	}
	return( TRUE );
}

// ---------------------------------------------------------------------------------------------------------
// The test steps (VRTest.h)

static void TestView( INT32 iX, INT32 iY, const char* szLabel, VRMilitiaLog Log )
{
	FindAwake( -2 );
	BuildView();

	const SectorView& view = gView[ iY ][ iX ];
	Log( "MILITIA view %s: (%d, %d) at minute %u: held %d, place %d, %d from what we hold, battle %d; standing %d, coming %d; the map shows %d enemies, counted %d; marching on it %d, counted %d, there at minute %u",
		szLabel, iX, iY, GetWorldTotalMin(), (INT32)view.fHeld, view.iPlace, view.iFromHeld, (INT32)view.fBusy, view.iStanding, view.iComing,
		view.iEnemies, (INT32)view.fCounted, view.iThreat, (INT32)view.fThreatCounted, view.uiThreatArrives );
	Log( "  militia belong there %d, in enemy hands %d, a road %d; a picket for balanced %d, for aggressive %d",
		(INT32)MilitiaTrainingAllowedInSector( (INT16)iX, (INT16)iY, 0 ), (INT32)StrategicMap[ CALCULATE_STRATEGIC_INDEX( iX, iY ) ].fEnemyControlled,
		(INT32)IsSectorRoad( (INT16)iX, (INT16)iY ), (INT32)IsPicket( iX, iY, VR_MILITIA_STANCE_BALANCED ), (INT32)IsPicket( iX, iY, VR_MILITIA_STANCE_AGGRESSIVE ) );

	if ( view.iPlace )
	{
		INT32 iSectors = 0, iStanding = 0, iComing = 0;
		PlaceTotals( view.iPlace, &iSectors, &iStanding, &iComing );
		Log( "  its place: %d sectors held, %d standing, %d coming; kept in a sector: defensive %d, balanced %d, aggressive %d", iSectors, iStanding, iComing,
			SectorKeeps( VR_MILITIA_STANCE_DEFENSIVE ), SectorKeeps( VR_MILITIA_STANCE_BALANCED ), SectorKeeps( VR_MILITIA_STANCE_AGGRESSIVE ) );
	}

	if ( view.iCommander >= 0 )
	{
		const AwakeCommander& commander = gAwake[ view.iCommander ];
		Log( "  commander: profile %d, behaviour %d, leadership %d, reach %d; he can send %d of them away, groups of his on the move %d",
			(INT32)commander.pSoldier->ubProfile, (INT32)commander.ubStance, commander.iLeadership, (INT32)view.leader.ubReach,
			Gives( commander, iX, iY, 0 ), VRMilitiaCommanderGroups( commander.pSoldier->ubProfile ) );
	}
	else
	{
		Log( "  commander: NONE" );
	}
}

BOOLEAN VRMilitiaCommanderTest( const char* szLine, VRMilitiaLog Log )
{
	char szWhat[ 32 ] = "";
	char szLabel[ 64 ] = "";
	INT32 iA = 0, iB = 0, iC = 0, iD = 0, iE = 0;

	if ( sscanf( szLine, "%31s", szWhat ) != 1 )
		return( FALSE );
	const char* szRest = szLine + strlen( szWhat );

	if ( !strcmp( szWhat, "stance" ) )
	{
		const INT32 iRead = sscanf( szRest, "%d %d", &iA, &iB );
		if ( iRead < 1 || iA < 0 || iA >= NUM_PROFILES || ( iRead >= 2 && ( iB < 0 || iB >= VR_MILITIA_STANCES ) ) )
			Log( "MILITIA stance: needs a profile, and 0 to 3 to set his behaviour" );
		else
		{
			if ( iRead >= 2 )
				VRSetMilitiaStance( (ProfileID)iA, (UINT8)iB );

			const INT32 iCommander = FindCommander( (ProfileID)iA );
			Log( "MILITIA stance: profile %d has behaviour %d; he looks at the map next at minute %u, it is minute %u", iA, (INT32)VRMilitiaStanceOf( (ProfileID)iA ),
				( iCommander >= 0 ) ? gCommanders[ iCommander ].uiNextLook : 0, GetWorldTotalMin() );
		}
		return( TRUE );
	}

	if ( !strcmp( szWhat, "look" ) )
	{
		// he looks now, whatever the hour, and what he weighs is written down
		if ( sscanf( szRest, "%d", &iA ) != 1 || iA < 0 || iA >= NUM_PROFILES )
			Log( "MILITIA look: needs a profile" );
		else if ( FindCommander( (ProfileID)iA ) < 0 )
			Log( "MILITIA look: profile %d commands nothing", iA );
		else
		{
			Log( "MILITIA look: profile %d at minute %u", iA, GetWorldTotalMin() );
			gNote = Log;
			Round( iA );
			gNote = NULL;

			BOOLEAN fAwake = FALSE;
			for ( UINT32 uiAwake = 0; uiAwake < gAwake.size(); ++uiAwake )
				fAwake = fAwake || ( gAwake[ uiAwake ].pSoldier->ubProfile == iA );
			if ( !fAwake )
				Log( "  he is asleep, away or cannot lead: nothing" );
		}
		return( TRUE );
	}

	if ( !strcmp( szWhat, "view" ) )
	{
		if ( sscanf( szRest, "%d %d %63s", &iA, &iB, szLabel ) < 2 || iA < 1 || iA > 16 || iB < 1 || iB > 16 )
			Log( "MILITIA view: needs a column and a row" );
		else
			TestView( iA, iB, szLabel, Log );
		return( TRUE );
	}

	if ( !strcmp( szWhat, "hold" ) )
	{
		// for a test only: the sector changes hands on paper, nothing else of a liberation happens
		if ( sscanf( szRest, "%d %d %d", &iA, &iB, &iC ) != 3 || iA < 1 || iA > 16 || iB < 1 || iB > 16 )
			Log( "MILITIA hold: needs a column, a row and 0 or 1" );
		else
		{
			StrategicMap[ CALCULATE_STRATEGIC_INDEX( iA, iB ) ].fEnemyControlled = ( iC == 0 );
			Log( "MILITIA hold: (%d, %d) is in enemy hands %d; militia belong there %d", iA, iB, (INT32)StrategicMap[ CALCULATE_STRATEGIC_INDEX( iA, iB ) ].fEnemyControlled,
				(INT32)MilitiaTrainingAllowedInSector( (INT16)iA, (INT16)iB, 0 ) );
		}
		return( TRUE );
	}

	if ( !strcmp( szWhat, "error" ) )
	{
		// the commander's misjudgement in per cent instead of the dice, held to what his leadership allows
		if ( sscanf( szRest, "%d", &iA ) == 1 && iA >= -100 && iA <= 100 )
			giTestError = iA;
		else
			giTestError = VR_MILITIA_NO_TEST_ERROR;
		Log( "MILITIA error: the commanders misjudge by %d (%d: the dice)", giTestError, VR_MILITIA_NO_TEST_ERROR );
		return( TRUE );
	}

	if ( !strcmp( szWhat, "commanders" ) )
	{
		FindAwake( -2 );
		Log( "MILITIA commanders: %d at minute %u, of them awake and able to lead %d", (INT32)gCommanders.size(), GetWorldTotalMin(), (INT32)gAwake.size() );
		for ( UINT32 uiCommander = 0; uiCommander < gCommanders.size(); ++uiCommander )
			Log( "  profile %d, behaviour %d, looks next at minute %u, groups of his on the move %d", (INT32)gCommanders[ uiCommander ].usProfile,
				(INT32)gCommanders[ uiCommander ].ubStance, gCommanders[ uiCommander ].uiNextLook, VRMilitiaCommanderGroups( gCommanders[ uiCommander ].usProfile ) );
		return( TRUE );
	}

	if ( !strcmp( szWhat, "march" ) )
	{
		// for a test only: an enemy group sets off from the first sector to the one next to it, and the map
		// shows it with its number and where it is going
		if ( sscanf( szRest, "%d %d %d %d %d", &iA, &iB, &iC, &iD, &iE ) != 5 || iA < 1 || iA > 16 || iB < 1 || iB > 16 || iC < 1 || iC > 16 || iD < 1 || iD > 16 ||
			abs( iA - iC ) + abs( iB - iD ) != 1 || iE < 1 || iE > 100 )
			Log( "MILITIA march: needs a sector, the sector next to it and a count" );
		else
		{
			GROUP* pGroup = CreateNewEnemyGroupDepartingFromSector( SECTOR( iA, iB ), 0, (UINT8)iE, 0, 0, 0, 0 );
			if ( pGroup )
			{
				AddWaypointToPGroup( pGroup, (UINT8)iC, (UINT8)iD );
				SectorInfo[ SECTOR( iA, iB ) ].ubDetectionLevel |= 5;
			}
			Log( "MILITIA march: group %d with %d from (%d, %d) to (%d, %d), on the march %d, there at minute %u; the map knows %d", pGroup ? (INT32)pGroup->ubGroupID : 0,
				pGroup ? (INT32)pGroup->ubGroupSize : 0, iA, iB, iC, iD, pGroup ? (INT32)pGroup->fBetweenSectors : 0, pGroup ? pGroup->uiArrivalTime : 0,
				(INT32)WhatPlayerKnowsAboutEnemiesInSector( (INT16)iA, (INT16)iB ) );
		}
		return( TRUE );
	}

	return( FALSE );
}
