#include "VROldCombat.h"
#include "VRGameOptions.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "Interface.h"
#include "Interface Panels.h"
#include "Items.h"
#include "structure.h"
#include "Structure Internals.h"
#include "random.h"
#include "vobject.h"
#include "Render Dirty.h"
#include "Vehicles.h"
#include "Isometric Utils.h"
#include "Rotting Corpses.h"
#include "LightEffects.h"
#include "Game Clock.h"
#include "Animation Data.h"
#include "ai.h"

extern UINT8 gubMaterialArmour[];
extern UINT32 guiRADIO2;
void GetSoldierAboveGuyPositions( SOLDIERTYPE* pSoldier, INT16* psX, INT16* psY, BOOLEAN fRadio );

// --- Bullets chip weak structures ---

INT32 VRGunfireStructureImpact( TAG_STRUCTURE* pStructure, INT32 iImpactLeft )
{
	if ( !gVRExternalOptions.fTotalDestruction || !pStructure || iImpactLeft <= 0 )
		return( 0 );

	const INT32 iArmour = gubMaterialArmour[ pStructure->pDBStructureRef->pDBStructure->ubArmour ];
	if ( iArmour <= 0 || iArmour >= 75 || iImpactLeft <= iArmour / 2 )
		return( 0 );

	return( Chance( 20 + 20 * iImpactLeft / iArmour ) ? iImpactLeft : 0 );
}

// --- Noise locator ---

// soldiers whose locator is a noise locator, the only ones drawn while unseen
static BOOLEAN gfNoiseLocator[ TOTAL_SOLDIERS ] = { FALSE };

BOOLEAN VRNoiseLocator( SOLDIERTYPE* pListener, SoldierID ubNoiseMaker, INT32 sGridNo, INT8 bLevel, UINT8 ubVolumeIndex )
{
	if ( !gVRExternalOptions.fShowNoiseLocator )
		return( FALSE );

	if ( ubVolumeIndex >= 2 || ( ubVolumeIndex >= 1 && FindHearingAid( pListener ) ) )
	{
		if ( ubNoiseMaker != NOBODY )
		{
			SOLDIERTYPE* pMaker = ubNoiseMaker;
			ShowRadioLocator( ubNoiseMaker, SHOW_LOCATOR_FAST );
			pMaker->ubNumLocateCycles = 1;	// old V:R's noise locator: one cycle
			gfNoiseLocator[ ubNoiseMaker.i ] = TRUE;
		}
		else
		{
			BeginMultiPurposeLocator( sGridNo, bLevel, FALSE );
		}
	}
	return( TRUE );
}

void VRDrawLocatorOverUnseen( SOLDIERTYPE* pSoldier )
{
	if ( !pSoldier || pSoldier->ubID >= TOTAL_SOLDIERS )
		return;

	const UINT16 usID = pSoldier->ubID.i;
	if ( !gfNoiseLocator[ usID ] )
		return;
	if ( !pSoldier->flags.fFlashLocator || TileIsOutOfBounds( pSoldier->sGridNo ) || ( gTacticalStatus.uiFlags & SHOW_ALL_MERCS ) )
	{
		gfNoiseLocator[ usID ] = FALSE;
		return;
	}

	// as 1.13's DrawSelectedUIAboveGuy does for a seen soldier
	if ( TIMECOUNTERDONE( pSoldier->timeCounters.BlinkSelCounter, 80 ) )
	{
		RESETTIMECOUNTER( pSoldier->timeCounters.BlinkSelCounter, 80 );
		pSoldier->flags.fShowLocator = TRUE;
		if ( ++pSoldier->sLocatorFrame == 5 )
		{
			pSoldier->flags.fFlashLocator++;
			pSoldier->sLocatorFrame = 0;
		}
	}

	if ( pSoldier->flags.fFlashLocator == pSoldier->ubNumLocateCycles )
	{
		pSoldier->flags.fFlashLocator = FALSE;
		pSoldier->flags.fShowLocator = FALSE;
		gfNoiseLocator[ usID ] = FALSE;
		return;
	}

	INT16 sXPos, sYPos;
	if ( pSoldier->flags.uiStatusFlags & ( SOLDIER_DRIVER | SOLDIER_PASSENGER ) )
		GetSoldierAboveGuyPositions( GetSoldierStructureForVehicle( pSoldier->iVehicleId ), &sXPos, &sYPos, TRUE );
	else
		GetSoldierAboveGuyPositions( pSoldier, &sXPos, &sYPos, TRUE );
	sXPos += 25;
	sYPos += 25;

	const INT32 iBack = RegisterBackgroundRect( BGND_FLAG_SINGLE, NULL, sXPos, sYPos, (INT16)( sXPos + 40 ), (INT16)( sYPos + 40 ) );
	if ( iBack != -1 )
		SetBackgroundRectFilled( iBack );

	BltVideoObjectFromIndex( FRAME_BUFFER, ( !pSoldier->aiData.bNeutral && pSoldier->bSide != gbPlayerNum ) ? guiRADIO2 : guiRADIO,
		pSoldier->sLocatorFrame, sXPos, sYPos, VO_BLT_SRCTRANSPARENCY, NULL );
}

// --- Tank wreck lights ---

void VRTankWreckLights( void )
{
	for ( INT32 cnt = 0; cnt < giNumRottingCorpse; ++cnt )
	{
		ROTTING_CORPSE* pCorpse = &gRottingCorpse[ cnt ];
		if ( !pCorpse->fActivated || pCorpse->def.bLevel != 0 || TileIsOutOfBounds( pCorpse->def.sGridNo )
			|| ( pCorpse->def.ubBodyType != TANK_NE && pCorpse->def.ubBodyType != TANK_NW ) )
			continue;

		const UINT8 ubRadius = ( GetWorldTotalMin() - pCorpse->def.uiTimeOfDeath > 60 ) ? 1 : 2;
		if ( NightLight() )
		{
			if ( !IsLightEffectAtTile( pCorpse->def.sGridNo ) )
				NewLightEffect( pCorpse->def.sGridNo, 255, ubRadius );
		}
		else if ( IsLightEffectAtTile( pCorpse->def.sGridNo ) )
		{
			RemoveLightEffectFromTile( pCorpse->def.sGridNo );
		}
	}
}
