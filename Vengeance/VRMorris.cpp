#include "VRMorris.h"
#include "VRProfiles.h"
#include "VRStoryNumbers.h"
#include "VRText.h"
#include "VRPilot.h"
#include "Faces.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Soldier Init List.h"
#include "Soldier Create.h"
#include "Overhead.h"
#include "Quests.h"
#include "ai.h"
#include "worldman.h"
#include "Isometric Utils.h"
#include "opplist.h"
#include "Items.h"
#include "Weapons.h"
#include "Dialogue Control.h"
#include "Civ Quotes.h"
#include "merc entering.h"
#include "Encrypted File.h"
#include "Sound Control.h"
#include "FileMan.h"
#include "message.h"
#include "Font Control.h"
#include "Timer Control.h"
#include "Strategic Town Loyalty.h"
#include "Strategic Movement.h"
#include "strategicmap.h"
#include "Campaign Types.h"
#include "Random.h"
#include "screenids.h"
#include <stdio.h>

// Tactical/Soldier Init List.cpp
extern BOOLEAN AddPlacementToWorld( SOLDIERINITNODE *curr, GROUP *pGroup );

// Fact 628.
enum
{
	EXECUTION_NOT_BEGUN = 0,
	EXECUTION_RUNNING,
	EXECUTION_OVER
};

#define SCENE_SECTOR_X			10
#define SCENE_SECTOR_Y			MAP_ROW_I

#define SQUAD					3
#define LINE_SIZE				480		// of a line in a line file (as in Tactical/Dialogue Control.cpp)

// The places in V:R's map of I10: the firing squad, and the prisoner in front of each.
static const INT32 gsShooterTile[ SQUAD ] = { 7773, 7453, 7133 };
static const INT32 gsPrisonerTile[ SQUAD ] = { 7622, 7302, 6982 };

// The order of the shots: from the far end of the line towards Morris, so that the
// one who falls, the last, lies nearest him.
static const INT32 giShotOrder[ SQUAD ] = { 2, 1, 0 };

#define PAUSE_BEFORE_START		1000	// the squad is in the sector this long before anything happens
#define TOO_CLOSE				8		// a merc this near to Morris, a soldier of the squad or a prisoner is noticed
#define PAUSE_AFTER_HIS_WORDS	3500
#define PAUSE_BETWEEN_SHOTS		3000
#define PAUSE_BEFORE_NUDGE		4000	// a soldier who has not got his shot off is reminded
#define LIFE_OF_THE_FALLEN		8		// under OKLIFE: he lies where he stood
#define TIME_TO_WALK_OVER		15000	// Morris has this long to reach the one who fell
#define AIM_OF_THE_SQUAD		2		// the soldiers take a moment to aim; in a fight they do not
#define TRIES_IN_A_FIGHT		2		// shots a soldier is told to fire at his prisoner once a fight is on

// His lines (NPCData\641.EDT).
#define LINE_ILYA_ANSWER		1
#define LINE_GREETING			14
#define LINE_AT_THE_WALL		15
// Ilya's (NPCData\568.EDT)
#define LINE_ILYA_TO_MORRIS		25

#define PAUSE_BETWEEN_LINES		9000	// in a fight he does not comment on every shot
#define WAIT_FOR_QUIET			8000	// the scene waits this long, at most, for the squad's own lines to end
#define KILL_LINE_KEEPS			10000	// his line over a merc he killed waits this long, at most, for quiet
#define ANSWER_KEEPS			30000	// his answer to Ilya waits this long, at most, for Ilya's line to begin

// What every town's loyalty gains for each prisoner alive when the sector is won. The size is not
// Andrzej's ("maybe with loyalty bonus for each saved men after clearing the sector").
#define LOYALTY_FOR_A_SAVED_MAN	( 3 * GAIN_PTS_PER_LOYALTY_PT )

// What this run of the game knows of the scene; none of it is saved. After a load the cast is
// found again by where it stands.
static BOOLEAN		gfCastKnown = FALSE;
static SOLDIERTYPE*	gpShooter[ SQUAD ] = { NULL, NULL, NULL };
static BOOLEAN		gfShooterHit[ SQUAD ] = { FALSE, FALSE, FALSE };	// hit before his shot: he does not fire it
static INT32		giTriesInAFight[ SQUAD ] = { 0, 0, 0 };
static BOOLEAN		gfPlayerBrokeIn = FALSE;							// a merc has fired, or hurt someone: the fight is on
static BOOLEAN		gfInterrupted = FALSE;								// a fight began before the end
static INT32		giFallen = -1;										// the prisoner who fell and lives
static INT32		giStep = -1;
static UINT32		guiStepAt = 0;
static UINT32		guiNudgeAt = 0;
static UINT32		guiSquadHereSince = 0;
static INT8			gbPistolSlot = -1;									// where his rifle went while he holds the pistol
static UINT32		guiWalkUntil = 0;									// after this he shoots the fallen man from where he stands

static UINT32		guiNextLineAt = 0;
static INT32		giLastLine = -1;									// for the test log: the last line said aloud, and by whom
static INT32		giLastSpeaker = -1;
static INT32		giSaved = 0;										// for the test log: prisoners saved at the last victory
static INT32		giHisFace = -1;										// the face his lines are shown with
static UINT32		guiKillLineUntil = 0;								// his line over a merc he killed is due
static UINT32		guiAnswerUntil = 0;									// his answer to Ilya is due, once Ilya's line has begun

static BOOLEAN InSceneSector( void )
{
	return( gWorldSectorX == SCENE_SECTOR_X && gWorldSectorY == SCENE_SECTOR_Y && gbWorldSectorZ == 0 );
}

static BOOLEAN OnHisFeet( const SOLDIERTYPE* pSoldier )
{
	return( pSoldier && pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife >= OKLIFE );
}

static BOOLEAN Alive( const SOLDIERTYPE* pSoldier )
{
	return( pSoldier && pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife > 0 );
}

static SOLDIERTYPE* Morris( void )
{
	SOLDIERTYPE* pMorris = FindSoldierByProfileID( VR_MORRIS, FALSE );

	return( OnHisFeet( pMorris ) && pMorris->bTeam != gbPlayerNum ? pMorris : NULL );
}

// The prisoner at one of the three places: a civilian without a profile who stands, or lies, there.
static SOLDIERTYPE* Prisoner( INT32 iPlace )
{
	SoldierID id = WhoIsThere2( gsPrisonerTile[ iPlace ], 0 );

	if ( id == NOBODY )
		return( NULL );

	SOLDIERTYPE* pSoldier = id;
	if ( pSoldier->bTeam != CIV_TEAM || pSoldier->ubProfile != NO_PROFILE || !Alive( pSoldier ) )
		return( NULL );

	return( pSoldier );
}

static INT32 PlaceOfPrisoner( const SOLDIERTYPE* pSoldier )
{
	if ( !pSoldier || pSoldier->bTeam != CIV_TEAM || pSoldier->ubProfile != NO_PROFILE )
		return( -1 );

	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		if ( pSoldier->sGridNo == gsPrisonerTile[ i ] )
			return( i );
	}

	return( -1 );
}

static void FindCast( void )
{
	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		SoldierID id = WhoIsThere2( gsShooterTile[ i ], 0 );
		SOLDIERTYPE* pSoldier = ( id == NOBODY ) ? NULL : (SOLDIERTYPE*)id;

		gpShooter[ i ] = ( OnHisFeet( pSoldier ) && pSoldier->bTeam == ENEMY_TEAM ) ? pSoldier : NULL;
		gfShooterHit[ i ] = FALSE;
		giTriesInAFight[ i ] = 0;
	}

	giFallen = -1;
	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		SOLDIERTYPE* pPrisoner = Prisoner( i );
		if ( pPrisoner && pPrisoner->stats.bLife < OKLIFE )
			giFallen = i;
	}

	gfCastKnown = TRUE;
}

// A soldier of the squad who may still fire his shot.
static BOOLEAN ShooterReady( INT32 iPlace )
{
	return( OnHisFeet( gpShooter[ iPlace ] ) && gpShooter[ iPlace ]->bTeam == ENEMY_TEAM && !gfShooterHit[ iPlace ] );
}

static BOOLEAN PrisonerStands( INT32 iPlace )
{
	return( OnHisFeet( Prisoner( iPlace ) ) );
}

// ---------------------------------------------------------------------------------------
// A line said above the speaker's head, from his own line file, without the talk panel

static void SayAloud( SOLDIERTYPE* pSpeaker, UINT16 usLine )
{
	if ( !pSpeaker || pSpeaker->ubProfile == NO_PROFILE )
		return;

	CHAR8 szFile[ 64 ];
	CHAR16 zLine[ LINE_SIZE ];
	CHAR16 zQuoted[ LINE_SIZE + 4 ];

	sprintf( szFile, "NPCDATA\\%03d.EDT", (INT32)pSpeaker->ubProfile );
	zLine[ 0 ] = 0;
	if ( !FileExists( szFile ) || !LoadEncryptedDataFromFile( szFile, zLine, usLine * LINE_SIZE, LINE_SIZE ) || zLine[ 0 ] == 0 )
		return;

	swprintf( zQuoted, L"\"%s\"", zLine );

	ShutDownQuoteBoxIfActive();
	ShowTauntPopupBox( pSpeaker, zQuoted );
	ScreenMsg( FONT_MCOLOR_WHITE, MSG_INTERFACE, L"%s: %s", gMercProfiles[ pSpeaker->ubProfile ].zNickname, zQuoted );

	sprintf( szFile, "NPC_SPEECH\\%03d_%03d.ogg", (INT32)pSpeaker->ubProfile, (INT32)usLine );
	if ( !FileExists( szFile ) )
		sprintf( szFile, "NPC_SPEECH\\%03d_%03d.wav", (INT32)pSpeaker->ubProfile, (INT32)usLine );
	if ( FileExists( szFile ) )
		PlayJA2SampleFromFile( szFile, RATE_11025, HIGHVOLUME, 1, MIDDLEPAN );

	guiNextLineAt = GetJA2Clock() + PAUSE_BETWEEN_LINES;
	giLastLine = usLine;
	giLastSpeaker = pSpeaker->ubProfile;
}

// Somebody is speaking with a face, or a line waits its turn.
static BOOLEAN SomeoneSpeaks( void )
{
	return( DialogueActive() || !DialogueQueueIsEmpty() );
}

// A line said as the game says its lines: with the speaker's face, text and recording, in turn with
// whatever else is being said (Andrzej, 29 November 2026, on the lines above heads: "it appeared
// without portraits for either one, and was overlapping with other faced quotes being said").
// A merc of the team speaks through his own face; Morris gets a face of his own beside the view.
static void SayWithFace( SOLDIERTYPE* pSpeaker, UINT16 usLine )
{
	if ( !pSpeaker || pSpeaker->ubProfile == NO_PROFILE )
		return;

	BOOLEAN fQueued = FALSE;

	if ( pSpeaker->bTeam == gbPlayerNum )
	{
		fQueued = VRTeamMemberSaysNPCLine( pSpeaker, usLine );
	}
	else
	{
		if ( giHisFace < 0 || giHisFace >= NUM_FACE_SLOTS || !gFacesData[ giHisFace ].fAllocated ||
			 gFacesData[ giHisFace ].ubCharacterNum != pSpeaker->ubProfile )
		{
			giHisFace = InitFace( pSpeaker->ubProfile, NOBODY, 0 );
		}

		if ( giHisFace >= 0 )
			fQueued = CharacterDialogue( pSpeaker->ubProfile, usLine, giHisFace, DIALOGUE_EXTERNAL_NPC_UI, FALSE, FALSE );
	}

	if ( fQueued )
	{
		guiNextLineAt = GetJA2Clock() + PAUSE_BETWEEN_LINES;
		giLastLine = usLine;
		giLastSpeaker = pSpeaker->ubProfile;
	}
	else
	{
		// no face to be had: above his head, as his remarks in a fight
		SayAloud( pSpeaker, usLine );
	}
}

// ---------------------------------------------------------------------------------------
// The fight is held while the execution runs

// The squad comes into I10 in plain sight of the camp. The camp is busy with the execution: until it is
// over nobody reacts to the squad, and no turn-based fight starts, unless a merc fires, hurts someone or
// comes close. (Sightings are worked out as always; only the start of the fight waits.)
static BOOLEAN Held( void )
{
	if ( !InSceneSector() )
		return( FALSE );

	if ( gubFact[ VR_FACT_MORRIS_EXECUTION ] == EXECUTION_RUNNING )
		return( TRUE );

	// from the moment the sector is loaded: the scene begins as soon as the squad has arrived
	return( gubFact[ VR_FACT_MORRIS_EXECUTION ] == EXECUTION_NOT_BEGUN && Morris() != NULL );
}

BOOLEAN VRMorrisHoldsFight( void )
{
	return( Held() );
}

// The hold is over (fact 628 says so by now): the fight starts if anyone sees an opponent.
static void StartTheFight( BOOLEAN fArmyFirst )
{
	if ( gTacticalStatus.uiFlags & INCOMBAT )
		return;

	BOOLEAN fSquadSees = FALSE;
	BOOLEAN fCampSees = FALSE;

	for ( SoldierID id = 0; id < TOTAL_SOLDIERS; ++id )
	{
		SOLDIERTYPE* pSoldier = id;

		if ( !OnHisFeet( pSoldier ) || pSoldier->aiData.bNeutral || pSoldier->aiData.bOppCnt <= 0 )
			continue;

		if ( pSoldier->bTeam == gbPlayerNum )
			fSquadSees = TRUE;
		else if ( pSoldier->bSide != gbPlayerNum )
			fCampSees = TRUE;
	}

	if ( fArmyFirst && fCampSees )
		EnterCombatMode( ENEMY_TEAM );
	else if ( fSquadSees || gfPlayerBrokeIn )
		EnterCombatMode( gbPlayerNum );
	else if ( fCampSees )
		EnterCombatMode( ENEMY_TEAM );
}

static BOOLEAN AMercIsTooClose( void )
{
	SOLDIERTYPE* pMorris = Morris();

	for ( SoldierID id = gTacticalStatus.Team[ gbPlayerNum ].bFirstID; id <= gTacticalStatus.Team[ gbPlayerNum ].bLastID; ++id )
	{
		SOLDIERTYPE* pMerc = id;
		if ( !OnHisFeet( pMerc ) )
			continue;

		if ( pMorris && PythSpacesAway( pMerc->sGridNo, pMorris->sGridNo ) <= TOO_CLOSE )
			return( TRUE );

		for ( INT32 i = 0; i < SQUAD; ++i )
		{
			if ( OnHisFeet( gpShooter[ i ] ) && PythSpacesAway( pMerc->sGridNo, gpShooter[ i ]->sGridNo ) <= TOO_CLOSE )
				return( TRUE );
			if ( PythSpacesAway( pMerc->sGridNo, gsPrisonerTile[ i ] ) <= TOO_CLOSE )
				return( TRUE );
		}
	}

	return( FALSE );
}

// ---------------------------------------------------------------------------------------
// The prisoners

UINT8 VRMorrisMapMilitia( UINT8 ubMaxNum )
{
	// the map of I10 has the prisoners as militia, and nobody else; the scene brings them in itself,
	// once, as civilians. (The player's own militia are placed by another routine.)
	return( InSceneSector() ? 0 : ubMaxNum );
}

static void AddPrisoners( void )
{
	for ( SOLDIERINITNODE* pNode = gSoldierInitHead; pNode; pNode = pNode->next )
	{
		if ( !pNode->pBasicPlacement || pNode->pSoldier || pNode->pBasicPlacement->bTeam != MILITIA_TEAM )
			continue;

		BOOLEAN fAtTheWall = FALSE;
		for ( INT32 i = 0; i < SQUAD; ++i )
		{
			if ( pNode->pBasicPlacement->usStartingGridNo == gsPrisonerTile[ i ] )
				fAtTheWall = TRUE;
		}
		if ( !fAtTheWall )
			continue;

		// civilians who are nobody's enemy: no fight starts over them, and nobody shoots at them on his own
		pNode->pBasicPlacement->bTeam = CIV_TEAM;
		pNode->pBasicPlacement->ubSoldierClass = SOLDIER_CLASS_NONE;
		pNode->pBasicPlacement->bOrders = STATIONARY;
		if ( pNode->pDetailedPlacement )
		{
			pNode->pDetailedPlacement->bTeam = CIV_TEAM;
			pNode->pDetailedPlacement->ubSoldierClass = SOLDIER_CLASS_NONE;
			pNode->pDetailedPlacement->bOrders = STATIONARY;
		}

		if ( AddPlacementToWorld( pNode, NULL ) && pNode->pSoldier )
		{
			pNode->pSoldier->aiData.bNeutral = TRUE;
			pNode->pSoldier->ubCivilianGroup = NON_CIV_GROUP;
			pNode->pSoldier->ubSoldierClass = SOLDIER_CLASS_NONE;
			pNode->pSoldier->aiData.bOrders = STATIONARY;
		}
	}
}

// ---------------------------------------------------------------------------------------
// The scene

static void WakeUp( SOLDIERTYPE* pSoldier, BOOLEAN fAgain )
{
	// he stops whatever wait he is in and decides again at once: VRMorrisAIOrders has his order.
	// fAgain: his shot was ordered a while ago and nothing has come of it (the game drops a shot for
	// more than one reason); the order is given anew.
	if ( pSoldier->aiData.bAction != AI_ACTION_NONE && pSoldier->aiData.bAction != AI_ACTION_WAIT &&
		 !( fAgain && pSoldier->aiData.bAction == AI_ACTION_FIRE_GUN ) )
	{
		return;
	}
	CancelAIAction( pSoldier, TRUE );
	ZEROTIMECOUNTER( pSoldier->timeCounters.AICounter );
}

static void PistolOut( SOLDIERTYPE* pMorris )
{
	if ( gbPistolSlot != -1 )
		return;

	// a handgun from his pockets; failing that, any other gun he carries (his kit has the one)
	for ( INT32 iPass = 0; iPass < 2; ++iPass )
	{
		for ( INT8 bSlot = 0; bSlot < (INT8)pMorris->inv.size(); ++bSlot )
		{
			const UINT16 usItem = pMorris->inv[ bSlot ].usItem;

			if ( bSlot != HANDPOS && bSlot != SECONDHANDPOS && pMorris->inv[ bSlot ].exists() && Item[ usItem ].usItemClass == IC_GUN &&
				 ( iPass == 1 || Weapon[ usItem ].ubWeaponClass == HANDGUNCLASS ) )
			{
				SwapObjs( pMorris, HANDPOS, bSlot, TRUE );
				gbPistolSlot = bSlot;
				return;
			}
		}
	}
}

static void PistolAway( void )
{
	SOLDIERTYPE* pMorris = FindSoldierByProfileID( VR_MORRIS, FALSE );

	if ( gbPistolSlot != -1 && Alive( pMorris ) )
		SwapObjs( pMorris, HANDPOS, gbPistolSlot, TRUE );
	gbPistolSlot = -1;
}

// The cast is shown to the player while the scene runs, wherever the squad stands.
static void ShowCast( BOOLEAN fShow )
{
	SOLDIERTYPE* cast[ 1 + 2 * SQUAD ];
	INT32 iCast = 0;

	cast[ iCast++ ] = FindSoldierByProfileID( VR_MORRIS, FALSE );
	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		cast[ iCast++ ] = gpShooter[ i ];
		cast[ iCast++ ] = Prisoner( i );
	}

	for ( INT32 i = 0; i < iCast; ++i )
	{
		if ( !Alive( cast[ i ] ) || cast[ i ]->bTeam == gbPlayerNum )
			continue;

		if ( fShow )
			cast[ i ]->bVisible = TRUE;
		else if ( gbPublicOpplist[ gbPlayerNum ][ cast[ i ]->ubID ] != SEEN_CURRENTLY )
			cast[ i ]->bVisible = -1;
	}
}

// The firing squad stands as a firing squad: each soldier faces his prisoner with his weapon raised, from
// the beginning, and keeps that place and facing until the scene is over or a fight has begun (Andrzej,
// 29 November 2026: "face the prisoners without rotating around and stand in place, until sequence gets
// interrupted or finished").
static void SquadTakesAim( void )
{
	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		SOLDIERTYPE* pSoldier = gpShooter[ i ];
		if ( !OnHisFeet( pSoldier ) )
			continue;

		const UINT8 ubDirection = (UINT8)GetDirectionToGridNoFromGridNo( pSoldier->sGridNo, gsPrisonerTile[ i ] );
		INT16 sX, sY;

		// at once, without the turn being seen
		pSoldier->EVENT_SetSoldierDirection( ubDirection );
		pSoldier->EVENT_SetSoldierDesiredDirection( ubDirection );

		ConvertGridNoToXY( gsPrisonerTile[ i ], &sX, &sY );
		pSoldier->SoldierReadyWeapon( sX, sY, FALSE, FALSE );
	}
}

static void EndScene( void )
{
	gubFact[ VR_FACT_MORRIS_EXECUTION ] = EXECUTION_OVER;
	PistolAway();
	ShowCast( FALSE );

	// the camp turns from the wall: whoever sees the squad now, the fight is on
	StartTheFight( FALSE );
}

static void Interrupt( void )
{
	// a fight has begun: the scene is over, and what is left of it is each soldier's own business
	// (VRMorrisAIOrders)
	gfInterrupted = TRUE;
	gubFact[ VR_FACT_MORRIS_EXECUTION ] = EXECUTION_OVER;
	PistolAway();
}

static void Begin( void )
{
	SOLDIERTYPE* pMorris = Morris();

	FindCast();

	// without him, or without a single soldier of the squad, there is no execution; the prisoners never come
	if ( !pMorris || ( !gpShooter[ 0 ] && !gpShooter[ 1 ] && !gpShooter[ 2 ] ) )
	{
		gubFact[ VR_FACT_MORRIS_EXECUTION ] = EXECUTION_OVER;
		return;
	}

	AddPrisoners();
	SquadTakesAim();

	gubFact[ VR_FACT_MORRIS_EXECUTION ] = EXECUTION_RUNNING;
	gfInterrupted = FALSE;
	giFallen = -1;
	giStep = -1;
	guiWalkUntil = 0;
	guiStepAt = GetJA2Clock() + PAUSE_AFTER_HIS_WORDS;

	ShowCast( TRUE );
	LocateGridNo( gsShooterTile[ 1 ] + 4 );
	SayAloud( pMorris, LINE_AT_THE_WALL );

	if ( gTacticalStatus.uiFlags & INCOMBAT )
		Interrupt();
}

static BOOLEAN SquadIsHere( void )
{
	for ( SoldierID id = gTacticalStatus.Team[ gbPlayerNum ].bFirstID; id <= gTacticalStatus.Team[ gbPlayerNum ].bLastID; ++id )
	{
		SOLDIERTYPE* pMerc = id;
		if ( OnHisFeet( pMerc ) )
			return( TRUE );
	}

	return( FALSE );
}

// Which shot is next: the first in the order whose prisoner stands and whose soldier may still fire.
static INT32 NextShot( void )
{
	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		const INT32 iPlace = giShotOrder[ i ];
		if ( PrisonerStands( iPlace ) && ShooterReady( iPlace ) )
			return( iPlace );
	}

	return( -1 );
}

static void RunScene( void )
{
	const UINT32 uiNow = GetJA2Clock();

	if ( !gfCastKnown )
	{
		// the game was loaded while the scene ran: it goes on from where the cast stands
		FindCast();
		giStep = -1;
		guiStepAt = uiNow + PAUSE_BETWEEN_SHOTS;
	}

	if ( gTacticalStatus.uiFlags & INCOMBAT )
	{
		Interrupt();
		return;
	}

	// a merc has fired or hurt someone: the squad has the first turn. A merc has come close: the camp has.
	if ( gfPlayerBrokeIn || AMercIsTooClose() )
	{
		const BOOLEAN fArmyFirst = !gfPlayerBrokeIn;
		Interrupt();
		StartTheFight( fArmyFirst );
		return;
	}

	ShowCast( TRUE );

	const INT32 iNext = NextShot();
	if ( iNext >= 0 )
	{
		if ( iNext != giStep )
		{
			// a new shot: a pause first (the first one waits for Morris's words)
			if ( giStep != -1 )
				guiStepAt = uiNow + PAUSE_BETWEEN_SHOTS;
			giStep = iNext;
			guiNudgeAt = 0;
		}

		if ( uiNow >= guiStepAt && uiNow >= guiNudgeAt )
		{
			WakeUp( gpShooter[ iNext ], guiNudgeAt != 0 );
			guiNudgeAt = uiNow + PAUSE_BEFORE_NUDGE;
		}
		return;
	}

	// nobody is left to be shot standing: the one who fell is Morris's
	SOLDIERTYPE* pMorris = Morris();
	if ( giFallen >= 0 && Alive( Prisoner( giFallen ) ) && pMorris )
	{
		PistolOut( pMorris );
		if ( uiNow >= guiNudgeAt )
		{
			WakeUp( pMorris, guiNudgeAt != 0 );
			guiNudgeAt = uiNow + PAUSE_BEFORE_NUDGE;
		}
		return;
	}

	EndScene();
}

static void Shoot( SOLDIERTYPE* pSoldier, INT32 sTile, INT8 bAimTime )
{
	pSoldier->aiData.bAction = AI_ACTION_FIRE_GUN;
	pSoldier->aiData.usActionData = sTile;
	pSoldier->bTargetLevel = 0;
	pSoldier->aiData.bAimTime = bAimTime;
	pSoldier->bDoBurst = 0;
	pSoldier->bDoAutofire = 0;
}

BOOLEAN VRMorrisAIOrders( SOLDIERTYPE* pSoldier )
{
	if ( !InSceneSector() || !pSoldier )
		return( FALSE );

	// a prisoner does nothing, ever
	if ( PlaceOfPrisoner( pSoldier ) != -1 )
	{
		pSoldier->aiData.bAction = AI_ACTION_NONE;
		return( TRUE );
	}

	const UINT8 ubState = gubFact[ VR_FACT_MORRIS_EXECUTION ];

	// the moments between the sector's loading and the scene's beginning: the camp stands as it stood
	if ( ubState == EXECUTION_NOT_BEGUN && Held() && !( gTacticalStatus.uiFlags & INCOMBAT ) )
	{
		pSoldier->aiData.bAction = AI_ACTION_NONE;
		return( TRUE );
	}

	if ( ubState == EXECUTION_RUNNING && gfCastKnown && !( gTacticalStatus.uiFlags & INCOMBAT ) )
	{
		pSoldier->aiData.bAction = AI_ACTION_NONE;	// the camp stands still

		const UINT32 uiNow = GetJA2Clock();

		if ( giStep >= 0 && pSoldier == gpShooter[ giStep ] && uiNow >= guiStepAt && PrisonerStands( giStep ) && ShooterReady( giStep ) )
		{
			Shoot( pSoldier, gsPrisonerTile[ giStep ], AIM_OF_THE_SQUAD );
		}
		else if ( pSoldier->ubProfile == VR_MORRIS && NextShot() < 0 && giFallen >= 0 && Alive( Prisoner( giFallen ) ) )
		{
			// he walks up to the one who fell, and shoots him from beside him
			if ( guiWalkUntil == 0 )
				guiWalkUntil = uiNow + TIME_TO_WALK_OVER;

			if ( PythSpacesAway( pSoldier->sGridNo, gsPrisonerTile[ giFallen ] ) > 2 && uiNow < guiWalkUntil )
			{
				pSoldier->aiData.bAction = AI_ACTION_WALK;
				pSoldier->aiData.usActionData = gsPrisonerTile[ giFallen ] - 1;
			}
			else
			{
				Shoot( pSoldier, gsPrisonerTile[ giFallen ], 0 );
			}
		}

		return( TRUE );
	}

	// the scene was cut short by a fight: a soldier of the squad whose prisoner still stands shoots him
	// first, unless he has been hit
	// (the fight may be a moment older than the scene's knowledge of it)
	if ( gfCastKnown && ( gfInterrupted || ( ubState == EXECUTION_RUNNING && ( gTacticalStatus.uiFlags & INCOMBAT ) ) ) )
	{
		INT32 iMine = -1;
		BOOLEAN fOthersNotDone = FALSE;

		for ( INT32 i = 0; i < SQUAD; ++i )
		{
			// so many tries and no more: a soldier who cannot get the shot off fights on like the others
			const BOOLEAN fHasHisShot = ShooterReady( i ) && PrisonerStands( i ) && giTriesInAFight[ i ] < TRIES_IN_A_FIGHT;

			if ( pSoldier == gpShooter[ i ] )
			{
				iMine = i;
				if ( fHasHisShot )
				{
					++giTriesInAFight[ i ];
					Shoot( pSoldier, gsPrisonerTile[ i ], 0 );
					return( TRUE );
				}
			}
			else if ( fHasHisShot )
			{
				fOthersNotDone = TRUE;
			}
		}

		// his own shot is behind him: he keeps his place and his facing until the others of the squad
		// have had theirs, and does not run across their line of fire (Andrzej, 29 November 2026:
		// "one of the shooters, after shooting, runs towards the fight, in front of the others. Not very
		// cinematic."). A soldier who has been hit is free at once.
		if ( iMine != -1 && fOthersNotDone && !gfShooterHit[ iMine ] && OnHisFeet( pSoldier ) )
		{
			pSoldier->aiData.bAction = AI_ACTION_NONE;
			return( TRUE );
		}
	}

	return( FALSE );
}

BOOLEAN VRMorrisMutesNoise( SoldierID ubNoiseMaker, UINT8 ubNoiseType )
{
	if ( !InSceneSector() || ubNoiseMaker == NOBODY || !Held() )
		return( FALSE );

	SOLDIERTYPE* pMaker = ubNoiseMaker;

	// a merc's shot or explosion ends the watching
	if ( pMaker->bTeam == gbPlayerNum )
	{
		if ( ubNoiseType == NOISE_GUNFIRE || ubNoiseType == NOISE_EXPLOSION )
			gfPlayerBrokeIn = TRUE;
		return( FALSE );
	}

	if ( gubFact[ VR_FACT_MORRIS_EXECUTION ] != EXECUTION_RUNNING || !gfCastKnown )
		return( FALSE );

	// the shots of the firing squad, and Morris's, bring nobody running
	if ( pMaker->ubProfile == VR_MORRIS )
		return( TRUE );
	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		if ( pMaker == gpShooter[ i ] )
			return( TRUE );
	}

	return( FALSE );
}

INT16 VRMorrisLifeLoss( SOLDIERTYPE* pVictim, INT16 sLifeDeduct, UINT8 ubReason, SoldierID ubAttacker )
{
	if ( !InSceneSector() || !pVictim || sLifeDeduct <= 0 )
		return( sLifeDeduct );

	// a merc who hurts anyone ends the watching
	if ( ubAttacker != NOBODY && Held() )
	{
		SOLDIERTYPE* pAttacker = ubAttacker;
		if ( pAttacker->bTeam == gbPlayerNum )
			gfPlayerBrokeIn = TRUE;
	}

	// his own soldiers' stray bullets do not wound Morris here ("One of soldier wounded Morris trying to
	// hit a prisoners" was what Andrzej saw in the old game)
	if ( pVictim->ubProfile == VR_MORRIS && pVictim->bTeam != gbPlayerNum && ubAttacker != NOBODY && ubReason == TAKE_DAMAGE_GUNFIRE )
	{
		SOLDIERTYPE* pAttacker = ubAttacker;
		if ( pAttacker->bTeam == ENEMY_TEAM )
			return( 0 );
	}

	// bleeding is no hit; and the one who fell does not bleed to death while Morris is on his way
	if ( ubReason == TAKE_DAMAGE_BLOODLOSS )
	{
		return( ( gubFact[ VR_FACT_MORRIS_EXECUTION ] == EXECUTION_RUNNING && giFallen != -1 && PlaceOfPrisoner( pVictim ) == giFallen )
				? (INT16)0 : sLifeDeduct );
	}

	// a soldier of the squad who is hit before his shot does not fire it
	if ( gfCastKnown )
	{
		for ( INT32 i = 0; i < SQUAD; ++i )
		{
			if ( pVictim == gpShooter[ i ] )
				gfShooterHit[ i ] = TRUE;
		}
	}

	const INT32 iPlace = PlaceOfPrisoner( pVictim );
	if ( iPlace == -1 )
		return( sLifeDeduct );

	// "Each hit prisoner dies automatically." One exception, while the scene runs undisturbed: the last
	// one standing only falls, and Morris walks over to him.
	if ( gubFact[ VR_FACT_MORRIS_EXECUTION ] == EXECUTION_RUNNING && gfCastKnown && !gfInterrupted && giFallen == -1 &&
		 pVictim->stats.bLife >= OKLIFE && Morris() != NULL )
	{
		BOOLEAN fLastStanding = TRUE;
		for ( INT32 i = 0; i < SQUAD; ++i )
		{
			if ( i != iPlace && PrisonerStands( i ) )
				fLastStanding = FALSE;
		}

		if ( fLastStanding )
		{
			giFallen = iPlace;
			guiNudgeAt = 0;
			return( (INT16)__max( 1, pVictim->stats.bLife - LIFE_OF_THE_FALLEN ) );
		}
	}

	if ( giFallen == iPlace )
		giFallen = -1;

	return( (INT16)( pVictim->stats.bLife + 100 ) );
}

// ---------------------------------------------------------------------------------------
// His lines, and Ilya's word with him

BOOLEAN VRMorrisTaunts( SOLDIERTYPE* pSoldier, INT32 iTauntType, SoldierID ubTarget )
{
	// nobody of the camp shouts while the execution runs: Morris's line is the only one
	if ( pSoldier && pSoldier->bTeam != gbPlayerNum && Held() )
		return( TRUE );

	if ( !pSoldier || pSoldier->ubProfile != VR_MORRIS || pSoldier->bTeam == gbPlayerNum )
		return( FALSE );

	static const UINT16 usMissed[] = { 5, 7 };
	static const UINT16 usHits[] = { 11, 10, 6, LINE_AT_THE_WALL, 9 };
	const UINT32 uiNow = GetJA2Clock();

	if ( !OnHisFeet( pSoldier ) || gubFact[ VR_FACT_MORRIS_EXECUTION ] == EXECUTION_RUNNING )
		return( TRUE );

	// his lines are for the mercs: who shot at him, or whom he hit
	SOLDIERTYPE* pTarget = ( ubTarget == NOBODY ) ? NULL : (SOLDIERTYPE*)ubTarget;
	if ( !pTarget || pTarget->bTeam != gbPlayerNum )
		return( TRUE );

	if ( iTauntType >= TAUNT_KILL && iTauntType <= TAUNT_HEAD_POP )
	{
		// "This is where your journey stops!": always, whatever he said a moment ago; but not over
		// somebody else's line (the tick says it when there is quiet)
		guiKillLineUntil = uiNow + KILL_LINE_KEEPS;
	}
	else if ( uiNow >= guiNextLineAt && !SomeoneSpeaks() )
	{
		if ( iTauntType >= TAUNT_GOT_MISSED && iTauntType <= TAUNT_GOT_MISSED_THROWING_KNIFE )
			SayAloud( pSoldier, usMissed[ Random( sizeof( usMissed ) / sizeof( usMissed[0] ) ) ] );
		else if ( iTauntType >= TAUNT_HIT && iTauntType <= TAUNT_HIT_THROWING_KNIFE )
			SayAloud( pSoldier, usHits[ Random( sizeof( usHits ) / sizeof( usHits[0] ) ) ] );
	}

	return( TRUE );
}

// His greeting: the first time he sees a merc, but not before the execution is over.
static void Greeting( void )
{
	if ( gubFact[ VR_FACT_MORRIS_GREETED_SQUAD ] || Held() )
		return;

	SOLDIERTYPE* pMorris = Morris();
	if ( !pMorris )
		return;

	for ( SoldierID id = gTacticalStatus.Team[ gbPlayerNum ].bFirstID; id <= gTacticalStatus.Team[ gbPlayerNum ].bLastID; ++id )
	{
		SOLDIERTYPE* pMerc = id;
		if ( OnHisFeet( pMerc ) && pMorris->aiData.bOppList[ pMerc->ubID ] == SEEN_CURRENTLY )
		{
			gubFact[ VR_FACT_MORRIS_GREETED_SQUAD ] = TRUE;
			SayWithFace( pMorris, LINE_GREETING );
			return;
		}
	}
}

void VRMorrisSeesPlayer( SOLDIERTYPE* pViewer )
{
	// (the sighting itself is not on his list yet at this moment: the tick says the line)
	(void)pViewer;
}

static void KillLine( void )
{
	if ( guiKillLineUntil == 0 )
		return;

	SOLDIERTYPE* pMorris = Morris();
	if ( !pMorris || GetJA2Clock() > guiKillLineUntil )
	{
		guiKillLineUntil = 0;
		return;
	}

	if ( SomeoneSpeaks() )
		return;

	guiKillLineUntil = 0;
	SayAloud( pMorris, 13 );
}

static void IlyaAndMorris( void )
{
	if ( gubFact[ VR_FACT_ILYA_SPOKE_TO_MORRIS ] || Held() )
		return;

	SOLDIERTYPE* pMorris = Morris();
	SOLDIERTYPE* pIlya = FindSoldierByProfileID( VR_ILYA, TRUE );

	if ( !pMorris || !OnHisFeet( pIlya ) || pIlya->aiData.bOppList[ pMorris->ubID ] != SEEN_CURRENTLY )
		return;

	// Ilya's line waits its turn; the answer is sent after it once it has begun (the game may put a
	// merc's line back at the end of the queue, and the answer must not come first: seen on 29 November)
	gubFact[ VR_FACT_ILYA_SPOKE_TO_MORRIS ] = TRUE;
	SayWithFace( pIlya, LINE_ILYA_TO_MORRIS );
	guiAnswerUntil = GetJA2Clock() + ANSWER_KEEPS;
}

static void AnswerToIlya( void )
{
	if ( guiAnswerUntil == 0 )
		return;

	SOLDIERTYPE* pMorris = Morris();
	if ( !pMorris || GetJA2Clock() > guiAnswerUntil )
	{
		guiAnswerUntil = 0;
		return;
	}

	if ( VRTeamNPCLineWaits( VR_ILYA, LINE_ILYA_TO_MORRIS ) )
		return;

	guiAnswerUntil = 0;
	SayWithFace( pMorris, LINE_ILYA_ANSWER );
}

// ---------------------------------------------------------------------------------------

void VRMorrisTick( void )
{
	// wherever he is met
	Greeting();
	IlyaAndMorris();
	AnswerToIlya();
	KillLine();

	if ( !InSceneSector() )
	{
		gfCastKnown = FALSE;
		gfPlayerBrokeIn = FALSE;
		guiSquadHereSince = 0;
		return;
	}

	switch ( gubFact[ VR_FACT_MORRIS_EXECUTION ] )
	{
		case EXECUTION_NOT_BEGUN:
			// (a squad that is roping down from a helicopter has not arrived yet)
			if ( gfIngagedInDrop || !SquadIsHere() )
			{
				guiSquadHereSince = 0;
				return;
			}
			if ( guiSquadHereSince == 0 )
				guiSquadHereSince = GetJA2Clock();
			// his line at the wall is not said over the squad's own lines on arriving
			if ( GetJA2Clock() - guiSquadHereSince >= PAUSE_BEFORE_START &&
				 ( !SomeoneSpeaks() || GetJA2Clock() - guiSquadHereSince >= WAIT_FOR_QUIET ) )
			{
				Begin();
			}
			break;

		case EXECUTION_RUNNING:
			RunScene();
			break;
	}
}

void VRMorrisVictoryInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ )
{
	if ( sSectorX != SCENE_SECTOR_X || sSectorY != SCENE_SECTOR_Y || sSectorZ != 0 || !InSceneSector() )
		return;

	// whoever of the prisoners is alive is saved, and leaves
	INT32 iSaved = 0;
	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		SOLDIERTYPE* pPrisoner = Prisoner( i );
		if ( !pPrisoner )
			continue;

		++iSaved;
		IncrementTownLoyaltyEverywhere( LOYALTY_FOR_A_SAVED_MAN );
		TacticalRemoveSoldier( pPrisoner->ubID );
	}

	gubFact[ VR_FACT_MORRIS_EXECUTION ] = EXECUTION_OVER;
	gfInterrupted = FALSE;
	giSaved = iSaved;

	if ( iSaved > 0 )
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, VRText( VR_TEXT_PRISONERS_SAVED ), iSaved );
}

// ---------------------------------------------------------------------------------------
// For the test log (VRTest.cpp, step "morris")

void VRMorrisReport( CHAR8* pText, UINT32 uiSize )
{
	if ( !pText || uiSize < 64 )
		return;

	INT32 n = _snprintf( pText, uiSize, "MORRIS in_I10=%d fact628=%d fact629=%d fact630=%d combat=%d cast_known=%d interrupted=%d step=%d fallen=%d saved=%d last_line=%d by=%d",
		(INT32)InSceneSector(), (INT32)gubFact[ VR_FACT_MORRIS_EXECUTION ], (INT32)gubFact[ VR_FACT_MORRIS_GREETED_SQUAD ],
		(INT32)gubFact[ VR_FACT_ILYA_SPOKE_TO_MORRIS ], ( gTacticalStatus.uiFlags & INCOMBAT ) ? 1 : 0, (INT32)gfCastKnown,
		(INT32)gfInterrupted, giStep, giFallen, giSaved, giLastLine, giLastSpeaker );

	SOLDIERTYPE* pMorris = FindSoldierByProfileID( VR_MORRIS, FALSE );
	if ( n > 0 && (UINT32)n < uiSize )
	{
		if ( pMorris && pMorris->bActive && pMorris->bInSector )
			n += _snprintf( pText + n, uiSize - n, "\n  Morris: tile %d life %d team %d side %d neutral %d visible %d hand item %d action %d",
				pMorris->sGridNo, (INT32)pMorris->stats.bLife, (INT32)pMorris->bTeam, (INT32)pMorris->bSide, (INT32)pMorris->aiData.bNeutral,
				(INT32)pMorris->bVisible, (INT32)pMorris->inv[ HANDPOS ].usItem, (INT32)pMorris->aiData.bAction );
		else
			n += _snprintf( pText + n, uiSize - n, "\n  Morris: not in the sector" );
	}

	if ( InSceneSector() )
	{
		for ( INT32 i = 0; i < 2 * SQUAD && n > 0 && (UINT32)n < uiSize; ++i )
		{
			const BOOLEAN fShooter = ( i < SQUAD );
			const INT32 iPlace = fShooter ? i : i - SQUAD;
			const INT32 sTile = fShooter ? gsShooterTile[ iPlace ] : gsPrisonerTile[ iPlace ];
			SoldierID id = WhoIsThere2( sTile, 0 );

			if ( id == NOBODY )
			{
				n += _snprintf( pText + n, uiSize - n, "\n  %s %d, tile %d: nobody", fShooter ? "soldier" : "prisoner", iPlace, sTile );
				continue;
			}

			SOLDIERTYPE* pSoldier = id;
			n += _snprintf( pText + n, uiSize - n, "\n  %s %d, tile %d: id %d team %d life %d neutral %d visible %d body %d profile %d action %d%s",
				fShooter ? "soldier" : "prisoner", iPlace, sTile, (INT32)pSoldier->ubID, (INT32)pSoldier->bTeam, (INT32)pSoldier->stats.bLife,
				(INT32)pSoldier->aiData.bNeutral, (INT32)pSoldier->bVisible, (INT32)pSoldier->ubBodyType, (INT32)pSoldier->ubProfile,
				(INT32)pSoldier->aiData.bAction, ( fShooter && gfShooterHit[ iPlace ] ) ? " (hit before his shot)" : "" );
			if ( fShooter && n > 0 && (UINT32)n < uiSize )
				n += _snprintf( pText + n, uiSize - n, " [in progress %d, turning to shoot %d, facing %d wants %d, animation %d, sees %d]",
					(INT32)pSoldier->aiData.bActionInProgress, (INT32)pSoldier->flags.fTurningToShoot, (INT32)pSoldier->ubDirection,
					(INT32)pSoldier->pathing.bDesiredDirection, (INT32)pSoldier->usAnimState, (INT32)pSoldier->aiData.bOppCnt );
		}
	}

	pText[ uiSize - 1 ] = 0;
}
