#include "VRSpecialEnemies.h"
#include "VRIggy.h"
#include "VRBubba.h"
#include "VRProfiles.h"
#include "VRStoryNumbers.h"
#include "Item Types.h"
#include "Soldier Profile.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "ai.h"
#include "opplist.h"
#include "Items.h"
#include "GameSettings.h"
#include "Game Event Hook.h"
#include "Game Clock.h"
#include "strategicmap.h"
#include "random.h"

struct VR_SPECIAL_ENEMY
{
	ProfileID	profile;
	UINT8		ubRules;	// VRSpecialEnemyRule
	UINT16		usHeadItem;	// what his corpse gives when the head is cut off; 0: an ordinary head
};

static const VR_SPECIAL_ENEMY gVRSpecialEnemies[] =
{
	{ VR_DENTIST,	0,								HEAD_3 },				// was in T-Rex's slot; the item is "The Dentist's Head" in V:R's data
	{ VR_MENDAX,	0,								VR_ITEM_MENDAX_HEAD },	// was in the Druggist's slot
	{ VR_IGGY,		VR_SPECIAL_HUNTS_THE_PLAYER,	0 },					// was in the slot of the hitman Jim; now 1.13's profile for Iggy. He walks up to talk (VRIggy.h)
	{ VR_MORRIS,	VR_SPECIAL_HOSTILE_FROM_START,	VR_ITEM_MORRIS_HEAD },	// was in the slot of the hitman Jack; he fights beside his soldiers and has a scene (VRMorris.h)
	{ VR_AYALA,		VR_SPECIAL_HOSTILE_FROM_START,	0 },					// was in the slot of the hitman Ray, with the hitman's behaviour switched off
	{ VR_BUBBA,		VR_SPECIAL_ONLY_AS_ENEMY,		0 },					// the prison boss of Tixa while he is the invaders' man (VRBubba.h; Andrzej, 15 December 2026, "5a")
};

static UINT8 Rules( ProfileID profile, BOOLEAN* pfListed )
{
	for ( UINT32 uiLoop = 0; uiLoop < sizeof( gVRSpecialEnemies ) / sizeof( gVRSpecialEnemies[ 0 ] ); ++uiLoop )
	{
		if ( gVRSpecialEnemies[ uiLoop ].profile == profile )
		{
			*pfListed = TRUE;
			return( gVRSpecialEnemies[ uiLoop ].ubRules );
		}
	}

	*pfListed = FALSE;
	return( 0 );
}

BOOLEAN VRIsSpecialEnemy( ProfileID profile )
{
	BOOLEAN fListed = FALSE;

	Rules( profile, &fListed );
	return( fListed );
}

// A character who has come over to the player's side: hired, or a merc for hire (not a character of the
// country's any more).
static BOOLEAN HasComeOver( ProfileID profile )
{
	const MERCPROFILESTRUCT& prof = gMercProfiles[ profile ];

	if ( prof.ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED )
		return( TRUE );
	return( prof.Type != PROFILETYPE_RPC && prof.Type != PROFILETYPE_NPC );
}

ProfileID VRCombatRulesProfile( ProfileID profile )
{
	BOOLEAN fListed = FALSE;
	const UINT8 ubRules = Rules( profile, &fListed );

	if ( !fListed )
		return( profile );

	// the bonuses of the boss, not of the man who has come over to the player
	if ( ( ubRules & VR_SPECIAL_ONLY_AS_ENEMY ) && HasComeOver( profile ) )
		return( profile );

	// Mike is on every one of 1.13's lists
	return( (ProfileID)MIKE );
}

BOOLEAN VRIsHostileFromStart( ProfileID profile )
{
	BOOLEAN fListed = FALSE;

	return( ( Rules( profile, &fListed ) & VR_SPECIAL_HOSTILE_FROM_START ) != 0 );
}

BOOLEAN VRHuntsThePlayer( const SOLDIERTYPE* pSoldier )
{
	BOOLEAN fListed = FALSE;

	if ( pSoldier->ubProfile == NO_PROFILE || pSoldier->bTeam != CIV_TEAM )
		return( FALSE );

	return( ( Rules( pSoldier->ubProfile, &fListed ) & VR_SPECIAL_HUNTS_THE_PLAYER ) != 0 );
}

UINT16 VRHeadItemOf( ProfileID profile )
{
	for ( UINT32 uiLoop = 0; uiLoop < sizeof( gVRSpecialEnemies ) / sizeof( gVRSpecialEnemies[ 0 ] ); ++uiLoop )
	{
		if ( gVRSpecialEnemies[ uiLoop ].profile == profile )
			return( gVRSpecialEnemies[ uiLoop ].usHeadItem );
	}
	return( 0 );
}

BOOLEAN VRIsBountyHead( UINT16 usItem )
{
	// the heads that are items of V:R's own; the Dentist's is one of 1.13's, which 1.13 knows as a head
	return( usItem == VR_ITEM_MENDAX_HEAD || usItem == VR_ITEM_MORRIS_HEAD );
}

void VRSpecialEnemySeesPlayer( SOLDIERTYPE* pViewer )
{
	if ( !VRHuntsThePlayer( pViewer ) )
		return;

	// What ManSeesMan (Tactical/opplist.cpp) does for Kingpin's hitmen: from now on he
	// looks for the enemy, and drops whatever he was doing if this is the first he sees.
	if ( pViewer->aiData.bOrders != SEEKENEMY )
	{
		pViewer->aiData.bOrders = SEEKENEMY;
		if ( pViewer->aiData.bOppCnt == 0 )
		{
			CancelAIAction( pViewer, TRUE );
			SetNewSituation( pViewer );
		}
	}
}

// ---------------------------------------------------------------------------------------
// V:R's wanted men

#define WANTED_MEN		4
#define HITMEN			6

// 1.13's wanted men are six numbers in its code: the Druggist, Slay, Annie, Chris, Tiffany and T-Rex.
// In V:R's story all of them but Slay died in the original game (Andrzej, 29 November 2026:
// "Canonically all the wanted men except Slay died in vanilla game, hence the replacements"; on Annie,
// Chris and Tiffany: "Yes, take them off"). V:R's are Slay and three of V:R's own: Mendax (the
// Druggist's old slot), the Dentist (T-Rex's) and Morris, whose file the laptop has where the original
// game has Tiffany's ("Whatever's the game list of wanted men, it has to by synced with what the
// laptop says. Morris should be on both."). The files are handed over by VRAddWantedMenFiles
// (VRFiles): keep the two in step. Kingpin's hitmen are 1.13's own six since the same day; that list
// is here only for the test that prints both.
static const ProfileID gWantedMen[ WANTED_MEN ] = { VR_MENDAX, SLAY, VR_DENTIST, VR_MORRIS };
static const ProfileID gHitmen[ HITMEN ] = { JIM, JACK, OLAF, RAY, OLGA, TYRONE };

// 1.13's wanted men who are dead in V:R's story. The game has their profiles, scripts and lines, and
// V:R's maps still have the original game's placements for some; without a sector none of it shows.
static const ProfileID gDeadWantedMen[] = { ANNIE, CHRIS, TIFFANY, T_REX, DRUGGIST };

BOOLEAN VRBossListEntry( INT32 iList, INT32 iPlace, ProfileID* pProfile )
{
	if ( iPlace < 0 || iList < 0 || iList > 1 || iPlace >= ( iList == 0 ? WANTED_MEN : HITMEN ) )
		return( FALSE );

	*pProfile = ( iList == 0 ) ? gWantedMen[ iPlace ] : gHitmen[ iPlace ];
	return( TRUE );
}

BOOLEAN VRDecideActiveWantedMen( void )
{
	// 1.13 draws which of its six are in this game and where each of them hides. V:R's three are
	// always in it, each at the home his profile gives him; the dead ones get no sector.
	for ( UINT32 i = 0; i < sizeof( gDeadWantedMen ) / sizeof( gDeadWantedMen[0] ); ++i )
	{
		gMercProfiles[ gDeadWantedMen[ i ] ].sSectorX = 0;
		gMercProfiles[ gDeadWantedMen[ i ] ].sSectorY = 0;
		gMercProfiles[ gDeadWantedMen[ i ] ].bSectorZ = 0;
	}

	gubNumTerrorists = WANTED_MEN;

	// Carmen counts the heads still to come in his profile, and 1.13 sets that count in the draw this
	// replaces. Left at nothing, the first head handed to him ended the whole bounty (found by the
	// data session, 29 November 2026).
	gMercProfiles[ CARMEN ].bNPCData = WANTED_MEN;

	return( TRUE );
}

BOOLEAN VRMakeRemainingTerroristsTougher( void )
{
	// 1.13 hands the wanted men who are left a grenade, and later a rocket launcher, each time one of
	// them dies. V:R's keep what they come with (Andrzej, 29 November 2026: "Gear upgrades should be
	// disabled, and wanted men should always use their predefined equipment."), and 1.13's own, over
	// its six, is not run either. Kingpin's hitmen keep their upgrade; that is 1.13's own code.
	return( TRUE );
}

BOOLEAN VRHunterWalksUpToTalk( SOLDIERTYPE* pSoldier )
{
	return( VRIggyWalksUpToTalk( pSoldier ) );
}

void VRNeutralCharacterAddressed( SOLDIERTYPE* pSoldier )
{
	VRIggyTalksWhenAddressed( pSoldier );
	VRBubbaTalksWhenAddressed( pSoldier );
}

