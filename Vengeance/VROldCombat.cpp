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
#include "Weapons.h"
#include "Dialogue Control.h"
#include "Buildings.h"
#include "opplist.h"
#include "GameSettings.h"
#include "strategicmap.h"
#include "Item Types.h"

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
// one turn of the animation (the count starts at 1); 1.13's own locators use 3 or 5, so a mark
// left from a noise locator never lets one of those be drawn over an unseen soldier
#define NOISE_LOCATOR_CYCLES 2

BOOLEAN VRNoiseLocator( SOLDIERTYPE* pListener, SoldierID ubNoiseMaker, INT32 sGridNo, INT8 bLevel, UINT8 ubVolumeIndex )
{
	if ( !gVRExternalOptions.fShowNoiseLocator )
		return( FALSE );

	if ( ubVolumeIndex >= 2 || ( ubVolumeIndex >= 1 && FindHearingAid( pListener ) != NO_SLOT ) )	// old V:R tested it as TRUE/FALSE
	{
		if ( ubNoiseMaker != NOBODY )
		{
			SOLDIERTYPE* pMaker = ubNoiseMaker;
			ShowRadioLocator( ubNoiseMaker, SHOW_LOCATOR_FAST );
			pMaker->ubNumLocateCycles = NOISE_LOCATOR_CYCLES;
			gfNoiseLocator[ ubNoiseMaker.i ] = TRUE;
		}
		else
		{
			BeginMultiPurposeLocator( sGridNo, bLevel, FALSE );
		}
	}
	return( TRUE );
}

BOOLEAN VRNoiseLocatorOn( SoldierID ubID )
{
	return( ubID < TOTAL_SOLDIERS && gfNoiseLocator[ ubID.i ] && ubID->flags.fFlashLocator && ubID->ubNumLocateCycles == NOISE_LOCATOR_CYCLES );
}

void VRDrawLocatorOverUnseen( SOLDIERTYPE* pSoldier )
{
	if ( !pSoldier || pSoldier->ubID >= TOTAL_SOLDIERS )
		return;

	const UINT16 usID = pSoldier->ubID.i;
	if ( !gfNoiseLocator[ usID ] )
		return;
	if ( !pSoldier->flags.fFlashLocator || pSoldier->ubNumLocateCycles != NOISE_LOCATOR_CYCLES || TileIsOutOfBounds( pSoldier->sGridNo ) || ( gTacticalStatus.uiFlags & SHOW_ALL_MERCS ) )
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

// --- Flashbang protection ---

static BOOLEAN FaceItemBonus( SOLDIERTYPE* pSoldier, BOOLEAN fEars )
{
	const INT32 iSlots[ 2 ] = { HEAD1POS, HEAD2POS };
	for ( INT32 i = 0; i < 2; ++i )
	{
		if ( !pSoldier->inv[ iSlots[ i ] ].exists() )
			continue;
		const INVTYPE& item = Item[ pSoldier->inv[ iSlots[ i ] ].usItem ];
		if ( ( fEars ? item.hearingrangebonus : item.brightlightvisionrangebonus ) > 0 )
			return( TRUE );
	}
	return( fEars && FindWalkman( pSoldier ) != NO_SLOT );
}

UINT8 VRFlashbangEffect( SOLDIERTYPE* pSoldier, INT8 bNumTurns, BOOLEAN fInBuilding )
{
	const BOOLEAN fEars = FaceItemBonus( pSoldier, TRUE );
	if ( FaceItemBonus( pSoldier, FALSE ) || bNumTurns > 1 || ( !gbWorldSectorZ && !NightTime() && !fInBuilding ) )
		return( fEars ? 0 : FIRE_WEAPON_DEAFENED );

	return( fEars ? FIRE_WEAPON_BLINDED : FIRE_WEAPON_BLINDED_AND_DEAFENED );
}

void VRFlashBlind( SOLDIERTYPE* pSoldier, UINT16 usWeaponIndex, INT32 sLocationGrid )
{
	const INT8 bDuration = (INT8)Explosive[ Item[ usWeaponIndex ].ubClassIndex ].ubDuration;
	if ( InBuilding( sLocationGrid ) || gbWorldSectorZ )
		pSoldier->bBlindedCounter = bDuration;
	else if ( NightTime() )
		pSoldier->bBlindedCounter = max( 1, bDuration / 2 );
	else
		return;

	if ( pSoldier->flags.uiStatusFlags & SOLDIER_PC )
		TacticalCharacterDialogue( pSoldier, QUOTE_BLINDED );
	DecayIndividualOpplist( pSoldier );
}

// --- Attached explosives ---

static BOOLEAN IsBinder( UINT16 usItem )
{
	return( usItem == ELASTIC || usItem == STRING || usItem == DUCT_TAPE );
}

// the item, or what it stands for, is of these classes
static BOOLEAN ExplosiveOf( UINT16 usItem, UINT32 uiClass )
{
	if ( Item[ usItem ].usItemClass & uiClass )
		return( TRUE );
	const UINT16 usBuddy = Item[ usItem ].usBuddyItem;
	return( usBuddy != 0 && ( Item[ usBuddy ].usItemClass & uiClass ) );
}

BOOLEAN VRExplosiveAttachment( UINT16 usAttachment, UINT16 usItem )
{
	if ( !gGameExternalOptions.bAllowExplosiveAttachments )
		return( FALSE );

	if ( ( usAttachment == ELASTIC || usAttachment == STRING ) && ( Item[ usItem ].usItemClass & IC_GRENADE ) )
		return( TRUE );
	if ( ( usItem == ELASTIC || usItem == STRING ) && ExplosiveOf( usAttachment, IC_GRENADE ) )
		return( TRUE );
	if ( usAttachment == DUCT_TAPE && ( Item[ usItem ].usItemClass & IC_BOMB ) )
		return( TRUE );
	if ( usItem == DUCT_TAPE && ExplosiveOf( usAttachment, IC_GRENADE | IC_BOMB ) )
		return( TRUE );
	return( ItemIsTripwire( usItem ) && ItemHasTripwireActivation( usAttachment ) && !ItemIsTripwire( usAttachment ) );
}

UINT64 VRExplosiveAttachmentSlots( UINT16 usItem )
{
	if ( !gGameExternalOptions.bAllowExplosiveAttachments )
		return( 0 );
	if ( !( Item[ usItem ].usItemClass & ( IC_GRENADE | IC_BOMB ) ) && !IsBinder( usItem ) && !ItemIsTripwire( usItem ) )
		return( 0 );
	return( Item[ ELASTIC ].nasAttachmentClass | Item[ STRING ].nasAttachmentClass | Item[ DUCT_TAPE ].nasAttachmentClass );
}
