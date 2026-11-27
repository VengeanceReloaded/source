#include "VRItems.h"
#include "Soldier Control.h"
#include "Soldier macros.h"
#include "Item Types.h"
#include "Animation Control.h"
#include "Animation Data.h"
#include <string.h>
#include <stdlib.h>

static UINT8 gubPhosphorus[ MAXITEMS ];

// the value read for the item that is being read
static BOOLEAN gfReadPhosphorus = FALSE;

BOOLEAN VRIsItemTag( const CHAR8* szName )
{
	return( strcmp( szName, "PhosphorusGrenade" ) == 0 );
}

BOOLEAN VRReadItemTag( const CHAR8* szName, const CHAR8* szValue )
{
	if ( strcmp( szName, "PhosphorusGrenade" ) != 0 )
		return( FALSE );

	gfReadPhosphorus = ( atol( szValue ) != 0 );
	return( TRUE );
}

void VRItemRead( UINT32 uiItem, BOOLEAN fKeepValues )
{
	if ( !fKeepValues && uiItem < MAXITEMS )
		gubPhosphorus[ uiItem ] = gfReadPhosphorus ? 1 : 0;

	gfReadPhosphorus = FALSE;
}

BOOLEAN VRIsPhosphorus( UINT16 usItem )
{
	return( usItem < MAXITEMS && gubPhosphorus[ usItem ] != 0 );
}

void VRSetPhosphorus( UINT16 usItem, BOOLEAN fPhosphorus )
{
	if ( usItem < MAXITEMS )
		gubPhosphorus[ usItem ] = fPhosphorus ? 1 : 0;
}

static BOOLEAN Burns( SOLDIERTYPE* pSoldier )
{
	return( pSoldier != NULL && !TANK( pSoldier ) && !AM_A_ROBOT( pSoldier ) );
}

INT16 VRBlastWound( SOLDIERTYPE* pSoldier, UINT16 usItem, INT16 sWoundAmt, INT16 sUsual )
{
	if ( !VRIsPhosphorus( usItem ) || !Burns( pSoldier ) )
		return( sUsual );

	const INT32 iWound = 2 * (INT32)sWoundAmt;
	return( (INT16)__min( iWound, 32767 ) );
}

BOOLEAN VRDiesBurning( SOLDIERTYPE* pSoldier, UINT16 usItem )
{
	if ( !VRIsPhosphorus( usItem ) || !Burns( pSoldier ) )
		return( FALSE );
	if ( pSoldier->stats.bLife != 0 || gAnimControl[ pSoldier->usAnimState ].ubEndHeight == ANIM_PRONE )
		return( FALSE );

	pSoldier->DoMercBattleSound( BATTLE_SOUND_HIT1 );
	pSoldier->EVENT_InitNewSoldierAnim( CHARIOTS_OF_FIRE, 0, FALSE );
	return( TRUE );
}
