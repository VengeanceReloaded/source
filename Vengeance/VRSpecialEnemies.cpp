#include "VRSpecialEnemies.h"
#include "VRProfiles.h"
#include "VRStoryNumbers.h"
#include "Item Types.h"
#include "Soldier Profile.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "ai.h"
#include "opplist.h"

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
	{ VR_IGGY,		VR_SPECIAL_HUNTS_THE_PLAYER,	0 },					// was in the slot of the hitman Jim
	{ VR_MORRIS,	VR_SPECIAL_HUNTS_THE_PLAYER,	VR_ITEM_MORRIS_HEAD },	// was in the slot of the hitman Jack
	{ VR_AYALA,		VR_SPECIAL_HOSTILE_FROM_START,	0 },					// was in the slot of the hitman Ray, with the hitman's behaviour switched off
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

ProfileID VRCombatRulesProfile( ProfileID profile )
{
	// Mike is on every one of 1.13's lists
	return( VRIsSpecialEnemy( profile ) ? (ProfileID)MIKE : profile );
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
