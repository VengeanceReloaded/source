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
#include "Handle UI.h"
#include "Animation Control.h"
#include "worlddef.h"
#include <stdio.h>

// Tactical/Soldier Init List.cpp
extern BOOLEAN AddPlacementToWorld( SOLDIERINITNODE *curr, GROUP *pGroup );
// Tactical/Handle UI.cpp
extern BOOLEAN gfDisableRegionActive;

// Fact 628.
enum
{
	EXECUTION_NOT_BEGUN = 0,	// the squad has never been in I10
	EXECUTION_RUNNING,			// the camp knows of the squad: the execution is being carried out
	EXECUTION_OVER,
	EXECUTION_WAITING,			// the prisoners stand at the wall, the firing squad has them in its sights
	EXECUTION_NOTICED			// the camp knows of the squad; the squad has one turn before the execution
};

#define SCENE_SECTOR_X			10
#define SCENE_SECTOR_Y			MAP_ROW_I

#define SQUAD					3
#define LINE_SIZE				480		// of a line in a line file (as in Tactical/Dialogue Control.cpp)

// The places in V:R's map of I10, as column and row of the map at its first size, 160 by 160: the firing
// squad at column 93, rows 48, 46 and 44 (tiles 7773, 7453, 7133 then), the prisoner in front of each at
// column 102, rows 47, 45 and 43 (7622, 7302, 6982). An enlarged map has the old one in its centre (the
// editor's rule for resizing, MAPTRANSLATION::GetTrnCnt), so the places follow the map's size.
#define FIRST_MAP_SIZE			160

static INT32 Tile( INT32 iColumn, INT32 iRow )
{
	return( ( iColumn + ( WORLD_COLS - FIRST_MAP_SIZE ) / 2 ) + ( iRow + ( WORLD_ROWS - FIRST_MAP_SIZE ) / 2 ) * WORLD_COLS );
}

static INT32 ShooterTile( INT32 iPlace )
{
	return( Tile( 93, 48 - 2 * iPlace ) );
}

static INT32 PrisonerTile( INT32 iPlace )
{
	return( Tile( 102, 47 - 2 * iPlace ) );
}

// The order of the shots: from the far end of the line towards Morris, so that the
// one who falls, the last, lies nearest him.
static const INT32 giShotOrder[ SQUAD ] = { 2, 1, 0 };

#define AIM_CHECK_EVERY			2000	// while they wait, the firing squad is looked at this often: still aiming?
#define SHOT_IN_THE_AIR			3000	// a merc's shot is judged when its bullet has landed; it is given this long at most
#define PAUSE_AFTER_HIS_WORDS	3500
#define PAUSE_BETWEEN_SHOTS		3000
#define PAUSE_BEFORE_NUDGE		4000	// a soldier who has not got his shot off is reminded
#define LIFE_OF_THE_FALLEN		8		// under OKLIFE: he lies where he stood
#define LIFE_IN_A_FIGHT			100		// a prisoner's life once the execution is off: the most the game has (the number is this code's)
#define TIME_TO_WALK_OVER		15000	// Morris has this long to reach the one who fell
#define AIM_OF_THE_SQUAD		2		// the soldiers take a moment to aim
#define EXECUTION_AT_MOST		60000	// the player's controls are never locked for longer than this

// His lines (NPCData\641.EDT).
#define LINE_ILYA_ANSWER		1
#define LINE_GREETING			14
#define LINE_AT_THE_WALL		15
// Ilya's (NPCData\568.EDT)
#define LINE_ILYA_TO_MORRIS		25

#define PAUSE_BETWEEN_LINES		9000	// in a fight he does not comment on every shot
#define KILL_LINE_KEEPS			10000	// his line over a merc he killed waits this long, at most, for quiet
#define ANSWER_KEEPS			30000	// his answer to Ilya waits this long, at most, for Ilya's line to begin

// What the nearest town's loyalty gains for each prisoner alive when the sector is won ("maybe with loyalty
// bonus for each saved men after clearing the sector"). The size was this code's, put to Andrzej with "in
// every town" on 29 November 2026: "Every town? That's a lot. Can we do it in the closest town only?"
#define LOYALTY_FOR_A_SAVED_MAN	( 3 * GAIN_PTS_PER_LOYALTY_PT )

// What this run of the game knows of the scene; none of it is saved. After a load the cast is
// found again by where it stands.
static BOOLEAN		gfCastKnown = FALSE;
static SOLDIERTYPE*	gpShooter[ SQUAD ] = { NULL, NULL, NULL };
static BOOLEAN		gfCalledOff = FALSE;								// a merc hit the firing squad first: no execution
static BOOLEAN		gfFightDue = FALSE;									// ... and the fight over it has yet to start
static UINT32		guiFightDueSince = 0;
static UINT32		guiKnownSince = 0;									// since when the camp has known of the squad
static INT32		giKnownTo = -1;										// for the test log: who knew first, and how
static INT32		giKnownHow = 0;										//   (1 the army's alarm, 2 on alert, 3 sees a merc)
static UINT32		guiAimCheckAt = 0;
static UINT32		guiNoticedAt = 0;									// when the squad's one turn began
static BOOLEAN		gfSquadHadItsTurn = FALSE;							// ... and it has ended: after the execution the army is next
static BOOLEAN		gfViewLocked = FALSE;								// the player's controls are locked for the execution
static UINT32		guiSceneUntil = 0;
static BOOLEAN		gfRanOut = FALSE;									// for the test log: the execution was ended by the clock
static INT32		giFallen = -1;										// the prisoner who fell and lives
static INT32		giStep = -1;
static UINT32		guiStepAt = 0;
static UINT32		guiNudgeAt = 0;
static INT8			gbPistolSlot = -1;									// where his rifle went while he holds the pistol
static UINT32		guiWalkUntil = 0;									// after this he shoots the fallen man from where he stands

static UINT32		guiNextLineAt = 0;
static INT32		giLastLine = -1;									// for the test log: the last line said aloud, and by whom
static INT32		giLastSpeaker = -1;
static INT32		giSaved = 0;										// for the test log: prisoners saved at the last victory
static INT32		giSavedTown = -1;									//   ... and the town that heard of it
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
	SoldierID id = WhoIsThere2( PrisonerTile( iPlace ), 0 );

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
		if ( pSoldier->sGridNo == PrisonerTile( i ) )
			return( i );
	}

	return( -1 );
}

static void FindCast( void )
{
	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		SoldierID id = WhoIsThere2( ShooterTile( i ), 0 );
		SOLDIERTYPE* pSoldier = ( id == NOBODY ) ? NULL : (SOLDIERTYPE*)id;

		gpShooter[ i ] = ( OnHisFeet( pSoldier ) && pSoldier->bTeam == ENEMY_TEAM ) ? pSoldier : NULL;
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
	return( OnHisFeet( gpShooter[ iPlace ] ) && gpShooter[ iPlace ]->bTeam == ENEMY_TEAM );
}

// One of the three soldiers of the firing squad.
static BOOLEAN IsOfTheSquad( const SOLDIERTYPE* pSoldier )
{
	if ( !pSoldier || pSoldier->bTeam != ENEMY_TEAM )
		return( FALSE );

	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		if ( gfCastKnown ? ( pSoldier == gpShooter[ i ] ) : ( pSoldier->sGridNo == ShooterTile( i ) ) )
			return( TRUE );
	}

	return( FALSE );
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
// No fight starts while the firing squad waits, or while the execution is carried out

// While the firing squad waits, a fight could only start because the camp has come to know of the squad, and
// then the execution comes first; or because a merc has hit the firing squad, and then the waiting is over
// anyway. So the start of a turn-based fight is held from the moment the sector is loaded until the scene
// is over. (Sightings are worked out as always; only the start of the fight waits.)
static BOOLEAN Held( void )
{
	if ( !InSceneSector() )
		return( FALSE );

	const UINT8 ubState = gubFact[ VR_FACT_MORRIS_EXECUTION ];

	if ( ubState == EXECUTION_RUNNING || ubState == EXECUTION_WAITING )
		return( TRUE );

	// the moment between the sector's loading and the scene's setting up
	return( ubState == EXECUTION_NOT_BEGUN && Morris() != NULL );
}

BOOLEAN VRMorrisHoldsFight( void )
{
	return( Held() );
}

// The hold is over (fact 628 says so by now): the fight starts if anyone sees an opponent.
// fSquadStruck: a merc has hit the firing squad, and the fight is on whoever sees whom.
static void StartTheFight( BOOLEAN fSquadStruck )
{
	if ( gTacticalStatus.uiFlags & INCOMBAT )
		return;

	// the squad had its turn before the execution: the army is next
	if ( gfSquadHadItsTurn )
	{
		gfSquadHadItsTurn = FALSE;
		EnterCombatMode( ENEMY_TEAM );
		return;
	}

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

	if ( fSquadSees || fSquadStruck )
		EnterCombatMode( gbPlayerNum );
	else if ( fCampSees )
		EnterCombatMode( ENEMY_TEAM );
}

// Does the camp know that the squad is there? (Andrzej, 29 November 2026: "Enemies alerted to your presence.")
// A soldier knows who sees a merc, or who is on alert: he has heard a shot or an explosion, has been shot at,
// or has been told by one who knows. A soldier who goes to look at an odd noise does not know yet.
static BOOLEAN CampKnowsOfTheSquad( void )
{
	if ( gTacticalStatus.Team[ ENEMY_TEAM ].bAwareOfOpposition )
	{
		giKnownTo = -1;
		giKnownHow = 1;
		return( TRUE );
	}

	for ( SoldierID id = 0; id < TOTAL_SOLDIERS; ++id )
	{
		SOLDIERTYPE* pSoldier = id;

		if ( !OnHisFeet( pSoldier ) || pSoldier->bTeam == gbPlayerNum || pSoldier->bSide == gbPlayerNum || pSoldier->aiData.bNeutral )
			continue;

		if ( pSoldier->aiData.bAlertStatus >= STATUS_RED )
		{
			giKnownTo = pSoldier->ubID;
			giKnownHow = 2;
			return( TRUE );
		}

		for ( SoldierID idMerc = gTacticalStatus.Team[ gbPlayerNum ].bFirstID; idMerc <= gTacticalStatus.Team[ gbPlayerNum ].bLastID; ++idMerc )
		{
			SOLDIERTYPE* pMerc = idMerc;
			if ( OnHisFeet( pMerc ) && pSoldier->aiData.bOppList[ pMerc->ubID ] == SEEN_CURRENTLY )
			{
				giKnownTo = pSoldier->ubID;
				giKnownHow = 3;
				return( TRUE );
			}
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

// The map editor brings a map's militia places in itself, as militia, and they are still there when the map
// is played from the editor: the army shoots at them, which Andrzej saw on 29 November 2026 ("some enemies
// started shooting at civvies out of their own volition (not the firing squad)"; asked whether the scene
// should take them over there: "OK, let's do that."). Not in the editor itself.
static BOOLEAN IsEditorsMilitia( const SOLDIERTYPE* pSoldier )
{
	return( guiCurrentScreen == GAME_SCREEN && pSoldier && pSoldier->bActive && pSoldier->bInSector &&
			pSoldier->bTeam == MILITIA_TEAM && pSoldier->ubProfile == NO_PROFILE );
}

static BOOLEAN EditorsMilitiaAtTheWall( void )
{
	for ( SOLDIERINITNODE* pNode = gSoldierInitHead; pNode; pNode = pNode->next )
	{
		if ( !pNode->pBasicPlacement || pNode->pBasicPlacement->bTeam != MILITIA_TEAM || !IsEditorsMilitia( pNode->pSoldier ) )
			continue;

		for ( INT32 i = 0; i < SQUAD; ++i )
		{
			if ( pNode->pBasicPlacement->usStartingGridNo == PrisonerTile( i ) )
				return( TRUE );
		}
	}

	return( FALSE );
}

static void AddPrisoners( void )
{
	for ( SOLDIERINITNODE* pNode = gSoldierInitHead; pNode; pNode = pNode->next )
	{
		if ( !pNode->pBasicPlacement || pNode->pBasicPlacement->bTeam != MILITIA_TEAM )
			continue;

		// the editor's own soldier for this place goes, and the scene brings the prisoner in as in the game
		const BOOLEAN fFromEditor = IsEditorsMilitia( pNode->pSoldier );
		if ( pNode->pSoldier && !fFromEditor )
			continue;

		BOOLEAN fAtTheWall = FALSE;
		for ( INT32 i = 0; i < SQUAD; ++i )
		{
			if ( pNode->pBasicPlacement->usStartingGridNo == PrisonerTile( i ) && Prisoner( i ) == NULL )
				fAtTheWall = TRUE;
		}
		if ( !fAtTheWall )
			continue;

		if ( fFromEditor )
		{
			TacticalRemoveSoldier( pNode->pSoldier->ubID );
			pNode->pSoldier = NULL;
		}

		const INT8 bMapsOrders = pNode->pBasicPlacement->bOrders;
		const UINT8 ubMapsClass = pNode->pBasicPlacement->ubSoldierClass;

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

		// played from the editor, the map's own places stay what the map says: a map saved from there
		// afterwards must still have its three militia places
		if ( fFromEditor )
		{
			pNode->pBasicPlacement->bTeam = MILITIA_TEAM;
			pNode->pBasicPlacement->ubSoldierClass = ubMapsClass;
			pNode->pBasicPlacement->bOrders = bMapsOrders;
			if ( pNode->pDetailedPlacement )
			{
				pNode->pDetailedPlacement->bTeam = MILITIA_TEAM;
				pNode->pDetailedPlacement->ubSoldierClass = ubMapsClass;
				pNode->pDetailedPlacement->bOrders = bMapsOrders;
			}
		}
	}
}

// The execution is off, or over with a prisoner still alive: from now on the prisoners are on the player's
// side and the army's opponents like anyone else (Andrzej, 29 November 2026: "they enemies can still target
// civvies, but not instakill them"). They stay at the wall.
static void PrisonersAreFairGame( void )
{
	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		SOLDIERTYPE* pPrisoner = Prisoner( i );
		if ( !pPrisoner || !pPrisoner->aiData.bNeutral )
			continue;

		pPrisoner->aiData.bNeutral = FALSE;
		pPrisoner->bSide = gbPlayerNum;

		// in an ordinary fight they are to last a little (Andrzej, 29 November 2026: "We might increase the
		// prisoners health during normal combat, while still keeping one-shot/wound for the sequence."): the
		// map gives them 20 to 60, and a rifle hit took about 50 in the first runs
		if ( pPrisoner->stats.bLife >= OKLIFE )
		{
			pPrisoner->stats.bLifeMax = LIFE_IN_A_FIGHT;
			pPrisoner->stats.bLife = LIFE_IN_A_FIGHT;
		}
		RecalculateOppCntsDueToNoLongerNeutral( pPrisoner );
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
// the moment the sector is loaded, and keeps that place and facing until the scene is over (Andrzej,
// 29 November 2026: "face the prisoners without rotating around and stand in place, until sequence gets
// interrupted or finished"; and of the new plan, the same day: "bonus if our 3 shooter are already aiming
// their guns at the civvies").
// fOnlyIfLost: only a soldier who no longer aims, or has turned, takes aim again.
static void SquadTakesAim( BOOLEAN fOnlyIfLost )
{
	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		SOLDIERTYPE* pSoldier = gpShooter[ i ];
		if ( !OnHisFeet( pSoldier ) )
			continue;

		const UINT8 ubDirection = (UINT8)GetDirectionToGridNoFromGridNo( pSoldier->sGridNo, PrisonerTile( i ) );
		INT16 sX, sY;

		if ( fOnlyIfLost && pSoldier->ubDirection == ubDirection && ( gAnimControl[ pSoldier->usAnimState ].uiFlags & ANIM_FIREREADY ) )
			continue;

		// at once, without the turn being seen
		pSoldier->EVENT_SetSoldierDirection( ubDirection );
		pSoldier->EVENT_SetSoldierDesiredDirection( ubDirection );

		ConvertGridNoToXY( PrisonerTile( i ), &sX, &sY );
		pSoldier->SoldierReadyWeapon( sX, sY, FALSE, FALSE );
	}
}

// "Uninterruptable means watch timer active." (Andrzej, 29 November 2026): while the execution is carried
// out the player's controls are locked as the game locks them for its own scenes, and the mercs stop where
// they are.
static void LockTheView( BOOLEAN fLock )
{
	if ( fLock )
	{
		// (the end of a merc's spoken line unlocks the controls: the lock is put back)
		if ( !gfDisableRegionActive )
			guiPendingOverrideEvent = LU_BEGINUILOCK;
		gfViewLocked = TRUE;
	}
	else if ( gfViewLocked )
	{
		guiPendingOverrideEvent = LU_ENDUILOCK;
		gfViewLocked = FALSE;
	}
}

static void TheSquadStops( void )
{
	for ( SoldierID id = gTacticalStatus.Team[ gbPlayerNum ].bFirstID; id <= gTacticalStatus.Team[ gbPlayerNum ].bLastID; ++id )
	{
		SOLDIERTYPE* pMerc = id;
		if ( !OnHisFeet( pMerc ) )
			continue;

		pMerc->aiData.ubPendingAction = NO_PENDING_ACTION;
		if ( gAnimControl[ pMerc->usAnimState ].uiFlags & ANIM_MOVING )
			pMerc->EVENT_StopMerc( pMerc->sGridNo, pMerc->ubDirection );
	}
}

static void EndScene( void )
{
	gubFact[ VR_FACT_MORRIS_EXECUTION ] = EXECUTION_OVER;
	PistolAway();
	ShowCast( FALSE );
	LockTheView( FALSE );

	// (a prisoner is alive only if the execution could not be finished)
	PrisonersAreFairGame();

	// the camp turns from the wall: whoever sees the squad now, the fight is on
	StartTheFight( FALSE );
}

// A merc has hit Morris or a soldier of the firing squad before the camp knew of the squad (Andrzej,
// 29 November 2026: "if we get spotted, but as a result of messing up a sequence (e.g. shot Morris or one of
// the shooters) then, the execution doesn't begin"). Also: the firing squad is not whole and on its feet
// when the execution should begin.
static void CallOff( void )
{
	gubFact[ VR_FACT_MORRIS_EXECUTION ] = EXECUTION_OVER;
	gfCalledOff = TRUE;
	PrisonersAreFairGame();

	// (this may be the middle of a bullet's hit: the fight is started from the tick)
	gfFightDue = TRUE;
	guiFightDueSince = GetJA2Clock();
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

// The sector is loaded: the prisoners are brought to the wall and the firing squad takes aim. TRUE: they wait.
static BOOLEAN SetUp( void )
{
	const BOOLEAN fFirstTime = ( gubFact[ VR_FACT_MORRIS_EXECUTION ] == EXECUTION_NOT_BEGUN );

	// the map is being played from the map editor: its militia at the wall become the prisoners, whatever
	// else is there or not
	if ( EditorsMilitiaAtTheWall() )
		AddPrisoners();

	FindCast();

	// without him, or without a single soldier of the squad, there is no execution
	if ( !Morris() || ( !gpShooter[ 0 ] && !gpShooter[ 1 ] && !gpShooter[ 2 ] ) )
	{
		gfCastKnown = FALSE;

		// (the sector may still be filling up: nothing is concluded before the squad is there)
		if ( SquadIsHere() && !gfIngagedInDrop )
		{
			gubFact[ VR_FACT_MORRIS_EXECUTION ] = EXECUTION_OVER;
			if ( !fFirstTime )
				PrisonersAreFairGame();
		}
		return( FALSE );
	}

	// the prisoners: the first time; and on coming back to the sector, if the game has not kept them
	if ( fFirstTime || ( !Prisoner( 0 ) && !Prisoner( 1 ) && !Prisoner( 2 ) ) )
		AddPrisoners();

	if ( fFirstTime )
		gubFact[ VR_FACT_MORRIS_EXECUTION ] = EXECUTION_WAITING;
	gfCalledOff = FALSE;
	gfRanOut = FALSE;
	guiKnownSince = 0;
	giKnownTo = -1;
	giKnownHow = 0;
	guiAimCheckAt = GetJA2Clock() + AIM_CHECK_EVERY;
	SquadTakesAim( FALSE );

	return( TRUE );
}

// A firing squad that is not whole and on its feet (gassed, for one) does not fire.
static BOOLEAN FiringSquadIsReady( void )
{
	return( Morris() != NULL && ShooterReady( 0 ) && ShooterReady( 1 ) && ShooterReady( 2 ) );
}

// The execution is carried out, and nothing the player does can stop it now (Andrzej, 29 November 2026:
// "if we get spotted, the execution begins, uninterruptable").
static void Begin( void )
{
	SOLDIERTYPE* pMorris = Morris();

	if ( !FiringSquadIsReady() )
	{
		CallOff();
		return;
	}

	gubFact[ VR_FACT_MORRIS_EXECUTION ] = EXECUTION_RUNNING;
	giFallen = -1;
	giStep = -1;
	guiWalkUntil = 0;
	guiNudgeAt = 0;
	guiStepAt = GetJA2Clock() + PAUSE_AFTER_HIS_WORDS;
	guiSceneUntil = GetJA2Clock() + EXECUTION_AT_MOST;

	TheSquadStops();
	LockTheView( TRUE );
	SquadTakesAim( TRUE );

	ShowCast( TRUE );
	LocateGridNo( ShooterTile( 1 ) + 4 );
	SayAloud( pMorris, LINE_AT_THE_WALL );
}

// The firing squad waits, for as long as the camp does not know of the squad.
static void Wait( void )
{
	const UINT32 uiNow = GetJA2Clock();

	if ( !gfCastKnown || gubFact[ VR_FACT_MORRIS_EXECUTION ] == EXECUTION_NOT_BEGUN )
	{
		if ( !SetUp() )
			return;
	}

	if ( uiNow >= guiAimCheckAt )
	{
		guiAimCheckAt = uiNow + AIM_CHECK_EVERY;
		SquadTakesAim( TRUE );
	}

	// (a squad that is roping down from a helicopter has not arrived yet)
	if ( gfIngagedInDrop || !SquadIsHere() || !CampKnowsOfTheSquad() )
	{
		guiKnownSince = 0;
		return;
	}

	if ( guiKnownSince == 0 )
		guiKnownSince = uiNow;

	// a merc's shot is heard before its bullet lands: it is judged when it has landed, so that a hit on the
	// firing squad from afar calls the execution off (VRMorrisLifeLoss) although the camp heard the shot first
	if ( gTacticalStatus.ubAttackBusyCount > 0 && uiNow - guiKnownSince < SHOT_IN_THE_AIR )
		return;

	// the camp knows of the squad: the squad has one turn (Andrzej, 29 November 2026: "To consider: give one
	// turn after being spotted before execution starts."). The hold is off from here, and the fight begins
	// with the squad's turn; the end of that turn (VRMorrisTurnEnds) brings the execution.
	gubFact[ VR_FACT_MORRIS_EXECUTION ] = EXECUTION_NOTICED;
	guiNoticedAt = uiNow;
	gfSquadHadItsTurn = FALSE;
	EnterCombatMode( gbPlayerNum );
}

// The squad has its one turn.
static void Noticed( void )
{
	const UINT32 uiNow = GetJA2Clock();

	if ( !gfCastKnown )
	{
		// the game was loaded during that turn
		FindCast();
		guiNoticedAt = uiNow;
	}

	if ( uiNow >= guiAimCheckAt )
	{
		guiAimCheckAt = uiNow + AIM_CHECK_EVERY;
		SquadTakesAim( TRUE );
	}

	if ( gTacticalStatus.uiFlags & INCOMBAT )
	{
		guiNoticedAt = uiNow;
		return;
	}

	// no fight has come of it, or it has ended by itself: there is no turn to wait for
	if ( uiNow - guiNoticedAt >= SHOT_IN_THE_AIR )
		Begin();
}

BOOLEAN VRMorrisTurnEnds( UINT8 ubNextTeam )
{
	(void)ubNextTeam;

	if ( !InSceneSector() || gubFact[ VR_FACT_MORRIS_EXECUTION ] != EXECUTION_NOTICED || gTacticalStatus.ubCurrentTeam != gbPlayerNum ||
		 !( gTacticalStatus.uiFlags & INCOMBAT ) )
	{
		return( FALSE );
	}

	if ( !gfCastKnown )
		FindCast();

	// (the fight simply goes on)
	if ( !FiringSquadIsReady() )
	{
		CallOff();
		gfFightDue = FALSE;
		return( FALSE );
	}

	// the squad's turn is over and nobody has hit the firing squad: the execution, outside the fight's turns,
	// as the game itself leaves them when a fight dies down; the army has its turn when it is over
	ExitCombatMode();
	gfSquadHadItsTurn = TRUE;
	Begin();

	return( TRUE );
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
		// the game was loaded while the execution ran: it goes on from where the cast stands
		FindCast();
		giStep = -1;
		guiStepAt = uiNow + PAUSE_BETWEEN_SHOTS;
		guiSceneUntil = uiNow + EXECUTION_AT_MOST;
	}

	// neither should happen: a fight is on all the same, or the execution does not come to its end
	if ( ( gTacticalStatus.uiFlags & INCOMBAT ) || uiNow > guiSceneUntil )
	{
		gfRanOut = TRUE;
		EndScene();
		return;
	}

	LockTheView( TRUE );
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

	// the moment between the sector's loading and the scene's setting up: the camp stands as it stood
	if ( ubState == EXECUTION_NOT_BEGUN && Held() )
	{
		pSoldier->aiData.bAction = AI_ACTION_NONE;
		return( TRUE );
	}

	// they wait, or the squad has its one turn: Morris and the firing squad keep their places, the rest of
	// the camp does what it would
	if ( ubState == EXECUTION_WAITING || ubState == EXECUTION_NOTICED )
	{
		if ( ( pSoldier->ubProfile == VR_MORRIS && pSoldier->bTeam != gbPlayerNum ) || IsOfTheSquad( pSoldier ) )
		{
			pSoldier->aiData.bAction = AI_ACTION_NONE;
			return( TRUE );
		}
		return( FALSE );
	}

	if ( ubState == EXECUTION_RUNNING && gfCastKnown )
	{
		pSoldier->aiData.bAction = AI_ACTION_NONE;	// the camp stands still

		const UINT32 uiNow = GetJA2Clock();

		if ( giStep >= 0 && pSoldier == gpShooter[ giStep ] && uiNow >= guiStepAt && PrisonerStands( giStep ) && ShooterReady( giStep ) )
		{
			Shoot( pSoldier, PrisonerTile( giStep ), AIM_OF_THE_SQUAD );
		}
		else if ( pSoldier->ubProfile == VR_MORRIS && NextShot() < 0 && giFallen >= 0 && Alive( Prisoner( giFallen ) ) )
		{
			// he walks up to the one who fell, and shoots him from beside him
			if ( guiWalkUntil == 0 )
				guiWalkUntil = uiNow + TIME_TO_WALK_OVER;

			if ( PythSpacesAway( pSoldier->sGridNo, PrisonerTile( giFallen ) ) > 2 && uiNow < guiWalkUntil )
			{
				pSoldier->aiData.bAction = AI_ACTION_WALK;
				pSoldier->aiData.usActionData = PrisonerTile( giFallen ) - 1;
			}
			else
			{
				Shoot( pSoldier, PrisonerTile( giFallen ), 0 );
			}
		}

		return( TRUE );
	}

	// over, or called off: everyone is on his own
	return( FALSE );
}

BOOLEAN VRMorrisMutesNoise( SoldierID ubNoiseMaker, UINT8 ubNoiseType )
{
	(void)ubNoiseType;

	if ( !InSceneSector() || ubNoiseMaker == NOBODY )
		return( FALSE );

	if ( gubFact[ VR_FACT_MORRIS_EXECUTION ] != EXECUTION_RUNNING || !gfCastKnown )
		return( FALSE );

	SOLDIERTYPE* pMaker = ubNoiseMaker;

	// the shots of the firing squad, and Morris's, bring nobody running
	if ( pMaker->ubProfile == VR_MORRIS && pMaker->bTeam != gbPlayerNum )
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

	const UINT8 ubState = gubFact[ VR_FACT_MORRIS_EXECUTION ];
	SOLDIERTYPE* pAttacker = ( ubAttacker == NOBODY ) ? NULL : (SOLDIERTYPE*)ubAttacker;

	// a merc's hit on Morris or a soldier of the firing squad, before the camp knows of the squad or in the
	// squad's one turn after: no execution
	if ( ( ubState == EXECUTION_WAITING || ubState == EXECUTION_NOTICED ) && ubReason != TAKE_DAMAGE_BLOODLOSS && pAttacker && pAttacker->bTeam == gbPlayerNum &&
		 ( ( pVictim->ubProfile == VR_MORRIS && pVictim->bTeam != gbPlayerNum ) || IsOfTheSquad( pVictim ) ) )
	{
		CallOff();
		return( sLifeDeduct );
	}

	// his own soldiers' stray bullets do not wound Morris here ("One of soldier wounded Morris trying to
	// hit a prisoners" was what Andrzej saw in the old game)
	if ( pVictim->ubProfile == VR_MORRIS && pVictim->bTeam != gbPlayerNum && pAttacker && pAttacker->bTeam == ENEMY_TEAM &&
		 ubReason == TAKE_DAMAGE_GUNFIRE )
	{
		return( 0 );
	}

	// what follows is the execution itself; at any other time a prisoner's wound is a wound like any other
	// ("they enemies can still target civvies, but not instakill them")
	if ( ubState != EXECUTION_RUNNING || !gfCastKnown )
		return( sLifeDeduct );

	const INT32 iPlace = PlaceOfPrisoner( pVictim );
	if ( iPlace == -1 )
		return( sLifeDeduct );

	// bleeding is no hit; and the one who fell does not bleed to death while Morris is on his way
	if ( ubReason == TAKE_DAMAGE_BLOODLOSS )
		return( ( giFallen == iPlace ) ? (INT16)0 : sLifeDeduct );

	// "Each hit prisoner dies automatically." One exception: the last one standing only falls, and Morris
	// walks over to him.
	if ( giFallen == -1 && pVictim->stats.bLife >= OKLIFE && Morris() != NULL )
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
		gfFightDue = FALSE;
		gfSquadHadItsTurn = FALSE;
		guiKnownSince = 0;
		LockTheView( FALSE );
		return;
	}

	// the execution was called off by a merc's hit: the fight over it starts once the bullet has done its work
	if ( gfFightDue && ( gTacticalStatus.ubAttackBusyCount == 0 || GetJA2Clock() - guiFightDueSince >= SHOT_IN_THE_AIR ) )
	{
		gfFightDue = FALSE;
		StartTheFight( TRUE );
	}

	switch ( gubFact[ VR_FACT_MORRIS_EXECUTION ] )
	{
		case EXECUTION_NOT_BEGUN:
		case EXECUTION_WAITING:
			Wait();
			break;

		case EXECUTION_NOTICED:
			Noticed();
			break;

		case EXECUTION_RUNNING:
			RunScene();
			break;

		default:
			LockTheView( FALSE );
			break;
	}
}

// The town nearest to the camp, of those where loyalty counts: by the shortest way from one of its sectors,
// as the crow flies. -1: there is none.
static INT8 NearestTown( void )
{
	INT8 bNearest = -1;
	INT32 iLeast = 0;

	for ( INT16 sX = 1; sX <= 16; ++sX )
	{
		for ( INT16 sY = 1; sY <= 16; ++sY )
		{
			const INT8 bTown = (INT8)GetTownIdForSector( sX, sY );
			if ( bTown <= BLANK_SECTOR || bTown >= NUM_TOWNS || !gfTownUsesLoyalty[ bTown ] )
				continue;

			const INT32 iDistance = ( sX - SCENE_SECTOR_X ) * ( sX - SCENE_SECTOR_X ) + ( sY - SCENE_SECTOR_Y ) * ( sY - SCENE_SECTOR_Y );
			if ( bNearest == -1 || iDistance < iLeast )
			{
				bNearest = bTown;
				iLeast = iDistance;
			}
		}
	}

	return( bNearest );
}

void VRMorrisVictoryInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ )
{
	if ( sSectorX != SCENE_SECTOR_X || sSectorY != SCENE_SECTOR_Y || sSectorZ != 0 || !InSceneSector() )
		return;

	// whoever of the prisoners is alive is saved, and leaves; the nearest town hears of it (a town the
	// player has not been to yet takes no notice: the game's own rule for loyalty)
	const INT8 bTown = NearestTown();
	INT32 iSaved = 0;
	for ( INT32 i = 0; i < SQUAD; ++i )
	{
		SOLDIERTYPE* pPrisoner = Prisoner( i );
		if ( !pPrisoner )
			continue;

		++iSaved;
		if ( bTown != -1 )
			IncrementTownLoyalty( bTown, LOYALTY_FOR_A_SAVED_MAN );
		TacticalRemoveSoldier( pPrisoner->ubID );
	}

	gubFact[ VR_FACT_MORRIS_EXECUTION ] = EXECUTION_OVER;
	gfFightDue = FALSE;
	LockTheView( FALSE );
	giSaved = iSaved;
	giSavedTown = ( iSaved > 0 ) ? bTown : -1;

	if ( iSaved > 0 )
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, VRText( VR_TEXT_PRISONERS_SAVED ), iSaved );
}

// ---------------------------------------------------------------------------------------
// For the test log (VRTest.cpp, step "morris")

void VRMorrisReport( CHAR8* pText, UINT32 uiSize )
{
	if ( !pText || uiSize < 64 )
		return;

	// fact628: 0 not begun, 3 waiting, 4 noticed (the squad's one turn), 1 the execution, 2 over. known_to/how: who of the camp knew of the squad
	// first (-1 nobody or the army as a whole) and how (1 the army's alarm, 2 on alert, 3 sees a merc).
	INT32 n = _snprintf( pText, uiSize, "MORRIS in_I10=%d fact628=%d fact629=%d fact630=%d combat=%d cast_known=%d called_off=%d known_to=%d how=%d locked=%d ran_out=%d step=%d fallen=%d saved=%d town=%d last_line=%d by=%d map=%d team_on_turn=%d",
		(INT32)InSceneSector(), (INT32)gubFact[ VR_FACT_MORRIS_EXECUTION ], (INT32)gubFact[ VR_FACT_MORRIS_GREETED_SQUAD ],
		(INT32)gubFact[ VR_FACT_ILYA_SPOKE_TO_MORRIS ], ( gTacticalStatus.uiFlags & INCOMBAT ) ? 1 : 0, (INT32)gfCastKnown,
		(INT32)gfCalledOff, giKnownTo, giKnownHow, (INT32)gfDisableRegionActive, (INT32)gfRanOut, giStep, giFallen, giSaved, giSavedTown, giLastLine,
		giLastSpeaker, (INT32)WORLD_COLS, (INT32)gTacticalStatus.ubCurrentTeam );

	SOLDIERTYPE* pMorris = FindSoldierByProfileID( VR_MORRIS, FALSE );
	if ( n > 0 && (UINT32)n < uiSize )
	{
		if ( pMorris && pMorris->bActive && pMorris->bInSector )
			n += _snprintf( pText + n, uiSize - n, "\n  Morris: tile %d life %d team %d side %d neutral %d visible %d hand item %d action %d alert %d sees %d",
				pMorris->sGridNo, (INT32)pMorris->stats.bLife, (INT32)pMorris->bTeam, (INT32)pMorris->bSide, (INT32)pMorris->aiData.bNeutral,
				(INT32)pMorris->bVisible, (INT32)pMorris->inv[ HANDPOS ].usItem, (INT32)pMorris->aiData.bAction,
				(INT32)pMorris->aiData.bAlertStatus, (INT32)pMorris->aiData.bOppCnt );
		else
			n += _snprintf( pText + n, uiSize - n, "\n  Morris: not in the sector" );
	}

	if ( InSceneSector() )
	{
		for ( INT32 i = 0; i < 2 * SQUAD && n > 0 && (UINT32)n < uiSize; ++i )
		{
			const BOOLEAN fShooter = ( i < SQUAD );
			const INT32 iPlace = fShooter ? i : i - SQUAD;
			const INT32 sTile = fShooter ? ShooterTile( iPlace ) : PrisonerTile( iPlace );
			SoldierID id = WhoIsThere2( sTile, 0 );

			if ( id == NOBODY )
			{
				n += _snprintf( pText + n, uiSize - n, "\n  %s %d, tile %d: nobody", fShooter ? "soldier" : "prisoner", iPlace, sTile );
				continue;
			}

			SOLDIERTYPE* pSoldier = id;
			n += _snprintf( pText + n, uiSize - n, "\n  %s %d, tile %d: id %d team %d side %d life %d neutral %d visible %d body %d profile %d action %d",
				fShooter ? "soldier" : "prisoner", iPlace, sTile, (INT32)pSoldier->ubID, (INT32)pSoldier->bTeam, (INT32)pSoldier->bSide,
				(INT32)pSoldier->stats.bLife, (INT32)pSoldier->aiData.bNeutral, (INT32)pSoldier->bVisible, (INT32)pSoldier->ubBodyType,
				(INT32)pSoldier->ubProfile, (INT32)pSoldier->aiData.bAction );
			if ( fShooter && n > 0 && (UINT32)n < uiSize )
				n += _snprintf( pText + n, uiSize - n, " [in progress %d, turning to shoot %d, facing %d wants %d, animation %d, weapon raised %d, alert %d, sees %d, done this turn %d, action points %d, last action %d, AI has him %d]",
					(INT32)pSoldier->aiData.bActionInProgress, (INT32)pSoldier->flags.fTurningToShoot, (INT32)pSoldier->ubDirection,
					(INT32)pSoldier->pathing.bDesiredDirection, (INT32)pSoldier->usAnimState,
					( gAnimControl[ pSoldier->usAnimState ].uiFlags & ANIM_FIREREADY ) ? 1 : 0,
					(INT32)pSoldier->aiData.bAlertStatus, (INT32)pSoldier->aiData.bOppCnt, (INT32)pSoldier->aiData.bMoved,
					(INT32)pSoldier->bActionPoints, (INT32)pSoldier->aiData.bLastAction,
					( pSoldier->flags.uiStatusFlags & SOLDIER_UNDERAICONTROL ) ? 1 : 0 );
		}
	}

	pText[ uiSize - 1 ] = 0;
}
