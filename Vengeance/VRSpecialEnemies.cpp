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
	UINT16		usHeadItem;	// corpse's head item; 0: an ordinary head
};

static const VR_SPECIAL_ENEMY gVRSpecialEnemies[] =
{
	{ VR_DENTIST,	0,								HEAD_3 },				// "The Dentist's Head" in V:R's data
	{ VR_MENDAX,	0,								VR_ITEM_MENDAX_HEAD },
	{ VR_IGGY,		VR_SPECIAL_HUNTS_THE_PLAYER,	0 },					// walks up to talk (VRIggy.h)
	{ VR_MORRIS,	VR_SPECIAL_HOSTILE_FROM_START,	VR_ITEM_MORRIS_HEAD },	// has a scene (VRMorris.h)
	{ VR_AYALA,		VR_SPECIAL_HOSTILE_FROM_START,	0 },
	{ VR_BUBBA,		VR_SPECIAL_ONLY_AS_ENEMY,		0 },					// boss of Tixa while he is the invaders' man (VRBubba.h)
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

	// bonuses of the boss, not of the man who has come over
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
	// V:R's own items; the Dentist's is 1.13's, which 1.13 knows as a head
	return( usItem == VR_ITEM_MENDAX_HEAD || usItem == VR_ITEM_MORRIS_HEAD );
}

void VRSpecialEnemySeesPlayer( SOLDIERTYPE* pViewer )
{
	if ( !VRHuntsThePlayer( pViewer ) )
		return;

	// As ManSeesMan does for Kingpin's hitmen: he looks for the enemy from now on, dropping what he was doing.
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

// --- V:R's wanted men

#define WANTED_MEN		4
#define HITMEN			6

// 1.13's are the Druggist, Slay, Annie, Chris, Tiffany and T-Rex; in V:R's story all but Slay are dead.
// Keep in step with the laptop's files (VRAddWantedMenFiles).
static const ProfileID gWantedMen[ WANTED_MEN ] = { VR_MENDAX, SLAY, VR_DENTIST, VR_MORRIS };
static const ProfileID gHitmen[ HITMEN ] = { JIM, JACK, OLAF, RAY, OLGA, TYRONE };

// Dead in V:R's story, but still placed on some maps; without a sector they do not show.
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
	// 1.13 draws who is in the game and where; V:R's three are always in, at their profile's home.
	for ( UINT32 i = 0; i < sizeof( gDeadWantedMen ) / sizeof( gDeadWantedMen[0] ); ++i )
	{
		gMercProfiles[ gDeadWantedMen[ i ] ].sSectorX = 0;
		gMercProfiles[ gDeadWantedMen[ i ] ].sSectorY = 0;
		gMercProfiles[ gDeadWantedMen[ i ] ].bSectorZ = 0;
	}

	gubNumTerrorists = WANTED_MEN;

	// Carmen's count of heads to come, which the replaced draw sets; at 0 the first head ends the bounty.
	gMercProfiles[ CARMEN ].bNPCData = WANTED_MEN;

	return( TRUE );
}

BOOLEAN VRMakeRemainingTerroristsTougher( void )
{
	// No gear upgrades as wanted men die, unlike 1.13: V:R's keep their own gear.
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

