#include "VRCoverDisplay.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "opplist.h"
#include "LOS.h"
#include "Handle UI.h"
#include "Interface.h"
#include "Isometric Utils.h"
#include "Animation Control.h"
#include "Rebel Command.h"
#include "english.h"
#include "input.h"

static INT32 gsTestSpot = NOWHERE;

void VRCoverTestSpot( INT32 sGridNo )
{
	gsTestSpot = sGridNo;
}

static const UINT8 sStances[ 3 ] = { ANIM_PRONE, ANIM_CROUCH, ANIM_STAND };

static SOLDIERTYPE* HoveredOpponent( SOLDIERTYPE* pSoldier )
{
	if ( !gfUIFullTargetFound || gusUIFullTargetID == NOBODY )
		return( NULL );

	SOLDIERTYPE* pTarget = gusUIFullTargetID;
	if ( !pTarget || pTarget->bVisible == -1 || pTarget->stats.bLife < OKLIFE )
		return( NULL );
	if ( pTarget->bSide == pSoldier->bSide || CONSIDERED_NEUTRAL( pSoldier, pTarget ) )
		return( NULL );
	return( pTarget );
}

BOOLEAN VRCoverSkipOpponent( SOLDIERTYPE* pSoldier, SOLDIERTYPE* pOpponent )
{
	SOLDIERTYPE* pTarget = HoveredOpponent( pSoldier );
	return( pTarget && pTarget != pOpponent );
}

BOOLEAN VRCoverFromSoldier( SOLDIERTYPE* pFromSoldier, INT32 sTargetGridNo, BOOLEAN fRoof, INT8& bOverlayType, SOLDIERTYPE* pToSoldier )
{
	if ( pToSoldier )
		return( FALSE );

	const INT32 sRealGridNo = pFromSoldier->sGridNo;
	const INT8 bRealLevel = pFromSoldier->pathing.bLevel;
	BOOLEAN fMoved = FALSE;
	INT32 sMouseGridNo = NOWHERE;
	BOOLEAN fSpot = FALSE;
	if ( gsTestSpot != NOWHERE )
	{
		sMouseGridNo = gsTestSpot;
		fSpot = TRUE;
	}
	else
		fSpot = _KeyDown( SHIFT ) && GetMouseMapPos( &sMouseGridNo );
	if ( pFromSoldier->bTeam == gbPlayerNum && fSpot && !TileIsOutOfBounds( sMouseGridNo )
		&& ( gsInterfaceLevel == 0 || FlatRoofAboveGridNo( sMouseGridNo ) ) && IsLocationSittableExcludingPeople( sMouseGridNo, gsInterfaceLevel > 0 ) )
	{
		// put back below; nothing runs in between
		pFromSoldier->sGridNo = sMouseGridNo;
		pFromSoldier->pathing.bLevel = (INT8)gsInterfaceLevel;
		fMoved = TRUE;
	}

	const INT32 iSightLimit = pFromSoldier->GetMaxDistanceVisible( sTargetGridNo, (INT8)fRoof, fMoved ? CALC_FROM_ALL_DIRS : CALC_FROM_WANTED_DIR );
	SOLDIERTYPE* pTarget = HoveredOpponent( pFromSoldier );
	const INT8 bStealth = pTarget ? GetStealth( pTarget ) : 0;
	const INT8 bLBE = pTarget ? GetSightAdjustmentBasedOnLBE( pTarget ) : 0;

	for ( int i = 0; i < 3; ++i )
	{
		const UINT8 ubStance = sStances[ i ];
		const INT32 iAdjust = pTarget ? GetSightAdjustment( pTarget, bStealth, bLBE, sTargetGridNo, (INT8)fRoof, ubStance ) : GetSightAdjustmentThroughStance( ubStance );
		INT32 iSight = max( min( 1, iSightLimit ), iSightLimit + iSightLimit * iAdjust / 100 );
		RebelCommand::ApplyVisionModifier( pFromSoldier, iSight );
		if ( SoldierToVirtualSoldierLineOfSightTest( pFromSoldier, sTargetGridNo, (INT8)fRoof, ubStance, FALSE, iSight ) != 0 )
		{
			if ( bOverlayType > i )
				bOverlayType = i;
			break;
		}
	}

	if ( fMoved )
	{
		pFromSoldier->sGridNo = sRealGridNo;
		pFromSoldier->pathing.bLevel = bRealLevel;
	}
	return( TRUE );
}
