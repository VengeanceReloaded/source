#include "VRSandbags.h"
#include "VRGameOptions.h"
#include "VRText.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "Items.h"
#include "Item Types.h"
#include "Handle Items.h"
#include "Points.h"
#include "worldman.h"
#include "tiledef.h"
#include "Isometric Utils.h"
#include "message.h"
#include "Font Control.h"
#include "GameSettings.h"
#include "Soldier Profile.h"
#include "World Items.h"

#define VR_ITEM_EMPTY_SANDBAG		1540
#define VR_ITEM_FILLED_SANDBAG		1541
#define VR_ITEM_SHOVEL				1543

BOOLEAN VRIsSandbagToFill( UINT16 usItem )
{
	// only where the data has both kinds of sandbag
	return( usItem == VR_ITEM_EMPTY_SANDBAG && Item[ VR_ITEM_EMPTY_SANDBAG ].usItemClass != 0 && Item[ VR_ITEM_FILLED_SANDBAG ].usItemClass != 0 );
}

BOOLEAN VRFillSandbag( SOLDIERTYPE* pSoldier, INT32 sGridNo )
{
	if ( !pSoldier || TileIsOutOfBounds( sGridNo ) || !VRIsSandbagToFill( pSoldier->inv[ HANDPOS ].usItem ) )
		return( FALSE );

	const UINT8 ubTerrain = GetTerrainType( sGridNo );
	if ( ubTerrain != FLAT_GROUND && ubTerrain != DIRT_ROAD && ubTerrain != LOW_GRASS )
	{
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, VRText( VR_TEXT_SANDBAG_NO_EARTH ) );
		return( FALSE );
	}

	if ( gVRExternalOptions.fSandbagFillingNeedsShovel &&
		 !( pSoldier->inv[ SECONDHANDPOS ].exists() && pSoldier->inv[ SECONDHANDPOS ].usItem == VR_ITEM_SHOVEL ) )
	{
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, VRText( VR_TEXT_SANDBAG_NEEDS_SHOVEL ), pSoldier->GetName() );
		return( FALSE );
	}

	// four fifths of building a piece of wall
	const INT16 sAPCost = (INT16)( GetAPsForMultiTurnAction( pSoldier, MTA_FORTIFY ) * 4 / 5 );
	const INT32 iBPCost = APBPConstants[ BP_FORTIFICATION ] * 4 / 5;

	if ( ( gTacticalStatus.uiFlags & TURNBASED ) && ( gTacticalStatus.uiFlags & INCOMBAT ) )
	{
		if ( !EnoughPoints( pSoldier, sAPCost, iBPCost, TRUE ) )
			return( FALSE );
	}

	OBJECTTYPE filled;
	if ( !CreateItem( VR_ITEM_FILLED_SANDBAG, (*( &pSoldier->inv[ HANDPOS ] ))[ 0 ]->data.objectStatus, &filled ) )
		return( FALSE );

	DeductPoints( pSoldier, sAPCost, iBPCost );

	if ( pSoldier->inv[ HANDPOS ].ubNumberOfObjects <= 1 )
	{
		// the one in his hand
		pSoldier->inv[ HANDPOS ] = filled;
	}
	else
	{
		// one from the pile; the filled one into his pack, or to his feet
		pSoldier->inv[ HANDPOS ].RemoveObjectsFromStack( 1 );
		if ( !AutoPlaceObject( pSoldier, &filled, FALSE ) )
			AddItemToPool( pSoldier->sGridNo, &filled, 1, pSoldier->pathing.bLevel, 0, -1 );
	}

	DirtyMercPanelInterface( pSoldier, DIRTYLEVEL2 );
	ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, VRText( VR_TEXT_SANDBAG_FILLED ), pSoldier->GetName() );

	return( TRUE );
}

static INT32 CountOnHim( SOLDIERTYPE* pSoldier, UINT16 usItem )
{
	INT32 iCount = 0;
	const UINT32 uiSlots = pSoldier->inv.size();
	for ( UINT32 slot = 0; slot < uiSlots; ++slot )
	{
		if ( pSoldier->inv[ slot ].exists() && pSoldier->inv[ slot ].usItem == usItem )
			iCount += pSoldier->inv[ slot ].ubNumberOfObjects;
	}
	return( iCount );
}

static INT32 CountAtHisFeet( SOLDIERTYPE* pSoldier, UINT16 usItem )
{
	INT32 iCount = 0;
	for ( UINT32 i = 0; i < guiNumWorldItems; ++i )
	{
		if ( gWorldItems[ i ].fExists && gWorldItems[ i ].sGridNo == pSoldier->sGridNo && gWorldItems[ i ].object.usItem == usItem )
			iCount += gWorldItems[ i ].object.ubNumberOfObjects;
	}
	return( iCount );
}

void VRSandbagTestWrite( UINT16 usProfile, const char* szLabel, VRSandbagLog Log )
{
	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)usProfile, FALSE );
	if ( !pSoldier )
	{
		Log( "SANDBAGS %s: profile %d is not in the sector", szLabel ? szLabel : "", (int)usProfile );
		return;
	}

	Log( "SANDBAGS %s: profile %d main hand item %d x%d, other hand item %d; on him empty %d filled %d; at his feet filled %d; action points %d; needs_shovel=%d",
		 szLabel ? szLabel : "", (int)usProfile,
		 pSoldier->inv[ HANDPOS ].exists() ? (int)pSoldier->inv[ HANDPOS ].usItem : 0,
		 pSoldier->inv[ HANDPOS ].exists() ? (int)pSoldier->inv[ HANDPOS ].ubNumberOfObjects : 0,
		 pSoldier->inv[ SECONDHANDPOS ].exists() ? (int)pSoldier->inv[ SECONDHANDPOS ].usItem : 0,
		 (int)CountOnHim( pSoldier, VR_ITEM_EMPTY_SANDBAG ), (int)CountOnHim( pSoldier, VR_ITEM_FILLED_SANDBAG ),
		 (int)CountAtHisFeet( pSoldier, VR_ITEM_FILLED_SANDBAG ), (int)pSoldier->bActionPoints, (int)gVRExternalOptions.fSandbagFillingNeedsShovel );
}

void VRSandbagTestUse( UINT16 usProfile, BOOLEAN fShovel, INT32 iPile, VRSandbagLog Log )
{
	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)usProfile, FALSE );
	if ( !pSoldier )
	{
		Log( "SANDBAG: profile %d is not in the sector", (int)usProfile );
		return;
	}

	// what he held goes elsewhere on him, or to the ground
	for ( INT32 hand = HANDPOS; hand <= SECONDHANDPOS; ++hand )
	{
		if ( pSoldier->inv[ hand ].exists() )
		{
			OBJECTTYPE old = pSoldier->inv[ hand ];
			DeleteObj( &pSoldier->inv[ hand ] );
			if ( !AutoPlaceObject( pSoldier, &old, FALSE, hand == HANDPOS ? SECONDHANDPOS : HANDPOS ) )
				AutoPlaceObjectToWorld( pSoldier, &old );
		}
	}
	// he may have got them back into the hands; make sure of the two
	DeleteObj( &pSoldier->inv[ HANDPOS ] );
	DeleteObj( &pSoldier->inv[ SECONDHANDPOS ] );

	OBJECTTYPE bags;
	CreateItems( VR_ITEM_EMPTY_SANDBAG, 100, (INT8)( iPile < 1 ? 1 : iPile ), &bags );
	pSoldier->inv[ HANDPOS ] = bags;
	if ( fShovel )
	{
		OBJECTTYPE shovel;
		CreateItem( VR_ITEM_SHOVEL, 100, &shovel );
		pSoldier->inv[ SECONDHANDPOS ] = shovel;
	}

	const INT32 sTile = pSoldier->sGridNo + 1;	// the tile east of him
	const INT32 iResult = HandleItem( pSoldier, sTile, pSoldier->pathing.bLevel, VR_ITEM_EMPTY_SANDBAG, FALSE );

	Log( "SANDBAG: profile %d at tile %d uses %d empty sandbag(s) on tile %d (ground type %d; flat ground %d, dirt road %d, low grass %d), shovel in the other hand %d: the game answers %d (1 means it took the order; whether a bag was filled is in the next line)",
		 (int)usProfile, (int)pSoldier->sGridNo, (int)( iPile < 1 ? 1 : iPile ), (int)sTile, (int)GetTerrainType( sTile ),
		 (int)FLAT_GROUND, (int)DIRT_ROAD, (int)LOW_GRASS, (int)fShovel, (int)iResult );
}
