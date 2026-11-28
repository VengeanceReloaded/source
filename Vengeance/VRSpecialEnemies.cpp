#include "VRSpecialEnemies.h"
#include "VRIggy.h"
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
	{ VR_IGGY,		VR_SPECIAL_HUNTS_THE_PLAYER | VR_SPECIAL_IS_HITMAN,	0 },					// was in the slot of the hitman Jim; now 1.13's profile for Iggy
	{ VR_MORRIS,	VR_SPECIAL_HUNTS_THE_PLAYER | VR_SPECIAL_IS_HITMAN,	VR_ITEM_MORRIS_HEAD },	// was in the slot of the hitman Jack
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

// ---------------------------------------------------------------------------------------
// What the bosses had from the two lists their old slots were on

BOOLEAN VRIsHitman( ProfileID profile )
{
	BOOLEAN fListed = FALSE;

	return( ( Rules( profile, &fListed ) & VR_SPECIAL_IS_HITMAN ) != 0 );
}

#define LIST_LENGTH		6
#define HITMAN_TOWNS	5

// 1.13's gubTerrorists and gubAssassins (Tactical/Soldier Profile.cpp), with V:R's numbers where the
// bosses' old slots were. The order is 1.13's: the towns below go by it.
static const ProfileID gWantedMen[ LIST_LENGTH ] = { VR_MENDAX, SLAY, ANNIE, CHRIS, TIFFANY, VR_DENTIST };
static const ProfileID gHitmen[ LIST_LENGTH ] = { VR_IGGY, VR_MORRIS, OLAF, VR_AYALA, OLGA, TYRONE };

extern INT8 gbAssassinTown[ LIST_LENGTH ][ HITMAN_TOWNS ];	// Tactical/Soldier Profile.cpp: the towns a hitman may be sent to

BOOLEAN VRBossListEntry( INT32 iList, INT32 iPlace, ProfileID* pProfile )
{
	if ( iPlace < 0 || iPlace >= LIST_LENGTH || iList < 0 || iList > 1 )
		return( FALSE );

	*pProfile = ( iList == 0 ) ? gWantedMen[ iPlace ] : gHitmen[ iPlace ];
	return( TRUE );
}

// A copy of the ladder both of 1.13's functions climb: how far the list has been thinned decides what
// the survivors get, and what it replaces. FALSE: nothing yet.
static BOOLEAN NextGear( INT32 iDifficulty, UINT16* pusOldItem, UINT16* pusNewItem )
{
	switch ( gGameOptions.ubDifficultyLevel )
	{
		case DIF_LEVEL_MEDIUM:	iDifficulty = ( iDifficulty * 13 ) / 10;	break;
		case DIF_LEVEL_HARD:	iDifficulty = ( iDifficulty * 16 ) / 10;	break;
		case DIF_LEVEL_INSANE:	iDifficulty = ( iDifficulty * 19 ) / 10;	break;
		default:															break;
	}

	if ( iDifficulty < 14 )
		return( FALSE );

	if ( iDifficulty < 28 )
	{
		*pusOldItem = NOTHING;
		*pusNewItem = MINI_GRENADE;
	}
	else if ( iDifficulty < 42 )
	{
		*pusOldItem = MINI_GRENADE;
		*pusNewItem = HAND_GRENADE;
	}
	else if ( iDifficulty < 56 )
	{
		*pusOldItem = HAND_GRENADE;
		*pusNewItem = MUSTARD_GRENADE;
	}
	else if ( iDifficulty < 70 )
	{
		*pusOldItem = MUSTARD_GRENADE;
		*pusNewItem = ROCKET_LAUNCHER;
	}
	else
	{
		// the launcher and a hand grenade
		*pusOldItem = NOTHING;
		*pusNewItem = HAND_GRENADE;
	}

	return( TRUE );
}

static void Equip( ProfileID profile, UINT16 usOldItem, UINT16 usNewItem )
{
	OBJECTTYPE object;

	CreateItem( usNewItem, 100, &object );
	if ( usOldItem != NOTHING )
		RemoveObjectFromSoldierProfile( profile, usOldItem );
	PlaceObjectInSoldierProfile( profile, &object );
}

// A wanted man who is still to be dealt with: alive and somewhere on the map. Slay on the player's
// team is not.
static BOOLEAN WantedManRemains( ProfileID profile )
{
	const MERCPROFILESTRUCT& character = gMercProfiles[ profile ];

	if ( character.bMercStatus == MERC_IS_DEAD || character.sSectorX == 0 || character.sSectorY == 0 )
		return( FALSE );
	if ( profile == SLAY && FindSoldierByProfileID( SLAY, TRUE ) != NULL )
		return( FALSE );

	return( TRUE );
}

BOOLEAN VRMakeRemainingTerroristsTougher( void )
{
	// a copy of 1.13's MakeRemainingTerroristsTougher over V:R's list
	const INT32 iWanted = gubNumTerrorists;
	INT32 iRemaining = 0;
	UINT16 usOldItem = NOTHING, usNewItem = NOTHING;

	// nobody has been chosen yet (1.13 would divide by nothing)
	if ( iWanted <= 0 )
		return( TRUE );

	for ( INT32 i = 0; i < LIST_LENGTH; ++i )
	{
		if ( WantedManRemains( gWantedMen[ i ] ) )
			++iRemaining;
	}

	if ( !NextGear( ( 60 / iWanted ) * __max( 0, iWanted - iRemaining ), &usOldItem, &usNewItem ) )
		return( TRUE );

	for ( INT32 i = 0; i < LIST_LENGTH; ++i )
	{
		if ( WantedManRemains( gWantedMen[ i ] ) )
			Equip( gWantedMen[ i ], usOldItem, usNewItem );
	}

	return( TRUE );
}

BOOLEAN VRMakeRemainingAssassinsTougher( void )
{
	// a copy of 1.13's MakeRemainingAssassinsTougher over V:R's list
	INT32 iRemaining = 0;
	UINT16 usOldItem = NOTHING, usNewItem = NOTHING;

	for ( INT32 i = 0; i < LIST_LENGTH; ++i )
	{
		if ( gMercProfiles[ gHitmen[ i ] ].bMercStatus != MERC_IS_DEAD )
			++iRemaining;
	}

	if ( !NextGear( ( 60 / LIST_LENGTH ) * ( LIST_LENGTH - iRemaining ), &usOldItem, &usNewItem ) )
		return( TRUE );

	for ( INT32 i = 0; i < LIST_LENGTH; ++i )
	{
		if ( gMercProfiles[ gHitmen[ i ] ].bMercStatus != MERC_IS_DEAD )
			Equip( gHitmen[ i ], usOldItem, usNewItem );
	}

	return( TRUE );
}

BOOLEAN VRDecideOnAssassin( void )
{
	// a copy of 1.13's DecideOnAssassin over V:R's list
	ProfileID possible[ LIST_LENGTH * HITMAN_TOWNS ];
	INT32 iPossible = 0;
	const UINT8 ubTown = GetTownIdForSector( gWorldSectorX, gWorldSectorY );

	for ( INT32 i = 0; i < LIST_LENGTH; ++i )
	{
		const MERCPROFILESTRUCT& hitman = gMercProfiles[ gHitmen[ i ] ];

		// alive and not placed already
		if ( hitman.bMercStatus == MERC_IS_DEAD || hitman.sSectorX != 0 || hitman.sSectorY != 0 )
			continue;

		for ( INT32 iTown = 0; iTown < HITMAN_TOWNS; ++iTown )
		{
			if ( gbAssassinTown[ i ][ iTown ] == ubTown )
				possible[ iPossible++ ] = gHitmen[ i ];
		}
	}

	if ( iPossible != 0 )
	{
		const ProfileID chosen = possible[ Random( iPossible ) ];

		gMercProfiles[ chosen ].sSectorX = gWorldSectorX;
		gMercProfiles[ chosen ].sSectorY = gWorldSectorY;
		AddStrategicEvent( EVENT_REMOVE_ASSASSIN, GetWorldTotalMin() + 60 * ( 3 + Random( 3 ) ), chosen );
	}

	return( TRUE );
}

BOOLEAN VRHitmanWalksUpToTalk( SOLDIERTYPE* pSoldier )
{
	return( VRIggyWalksUpToTalk( pSoldier ) );
}

BOOLEAN VRHitmanTalksWhenAddressed( SOLDIERTYPE* pSoldier )
{
	return( VRIggyTalksWhenAddressed( pSoldier ) );
}

void VRBossDied( ProfileID profile )
{
	// 1.13 does this for the characters of its two lists by their numbers; these are the numbers V:R's
	// bosses have now. The Colonel is left out: the old executable had taken his slot off the list.
	if ( profile == VR_DENTIST || profile == VR_MENDAX )
		MakeRemainingTerroristsTougher();
	else if ( profile == VR_IGGY || profile == VR_MORRIS )
		MakeRemainingAssassinsTougher();
}
