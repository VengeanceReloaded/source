#include "VRArrival.h"
#include "Soldier Control.h"
#include "Animation Control.h"
#include "Animation Data.h"
#include "Overhead.h"
#include "Items.h"
#include "Item Types.h"
#include "FileMan.h"
#include "Random.h"
#include "Sound Control.h"
#include "soundman.h"
#include <set>

#define VR_ITEM_USED_PARACHUTE		3001

#define AIRCRAFT_PICTURE			"TILECACHE\\VR_PLANE.STI"
#define AIRCRAFT_SOUND				"SOUNDS\\VR_PLANE.WAV"

// the soldiers who took their seats as parachutists, and what the last one seated was
static std::set<UINT16>	gParachutists;
static BOOLEAN			gfDropByParachute = FALSE;

// V:R's pictures are in the data (looked up once)
static BOOLEAN PicturesThere( void )
{
	static INT8 bThere = -1;

	if ( bThere < 0 )
	{
		bThere = ( FileExists( (STR)gAnimSurfaceDatabase[ VR_RGMPARADROP ].Filename ) &&
				   FileExists( (STR)gAnimSurfaceDatabase[ VR_BGMPARADROP ].Filename ) &&
				   FileExists( (STR)gAnimSurfaceDatabase[ VR_RGFPARADROP ].Filename ) ) ? 1 : 0;
	}

	return( bThere == 1 );
}

void VRSeatedForDrop( SoldierID ubID )
{
	if ( ubID >= TOTAL_SOLDIERS )
		return;

	SOLDIERTYPE* pSoldier = MercPtrs[ ubID.i ];

	// Skyrider's passengers and the enemy's troops come down the helicopter's rope
	const BOOLEAN fParachute = ( pSoldier && pSoldier->bTeam == gbPlayerNum &&
								 !( pSoldier->usSoldierFlagMask & SOLDIER_AIRDROP ) && PicturesThere() );

	if ( fParachute )
		gParachutists.insert( ubID.i );
	else
		gParachutists.erase( ubID.i );

	gfDropByParachute = fParachute;
}

BOOLEAN VRDropIsByParachute( void )
{
	return( gfDropByParachute );
}

static BOOLEAN IsParachutist( SOLDIERTYPE* pSoldier )
{
	return( pSoldier && pSoldier->usAnimState == HELIDROP && gParachutists.count( pSoldier->ubID.i ) != 0 );
}

UINT16 VRArrivalSurface( SOLDIERTYPE* pSoldier, UINT16 usAnimState, UINT16 usAnimSurface )
{
	if ( usAnimState != HELIDROP || !pSoldier || gParachutists.count( pSoldier->ubID.i ) == 0 )
		return( usAnimSurface );

	switch ( usAnimSurface )
	{
		case RGMHELIDROP:	return( VR_RGMPARADROP );
		case BGMHELIDROP:	return( VR_BGMPARADROP );
		case RGFHELIDROP:	return( VR_RGFPARADROP );
	}

	return( usAnimSurface );
}

BOOLEAN VRDrawnWhole( SOLDIERTYPE* pSoldier )
{
	return( IsParachutist( pSoldier ) );
}

const char* VRDropAircraftPicture( void )
{
	if ( gfDropByParachute && FileExists( (STR)AIRCRAFT_PICTURE ) )
		return( AIRCRAFT_PICTURE );

	return( NULL );
}

UINT32 VRDropAircraftSound( void )
{
	if ( gfDropByParachute && FileExists( (STR)AIRCRAFT_SOUND ) )
		return( PlayJA2SampleFromFile( AIRCRAFT_SOUND, RATE_11025, 0, 10000, MIDDLEPAN ) );

	return( NO_SAMPLE );
}

void VRMercHired( SoldierID ubID )
{
	if ( ubID >= TOTAL_SOLDIERS )
		return;

	SOLDIERTYPE* pSoldier = MercPtrs[ ubID.i ];

	if ( !pSoldier || Item[ VR_ITEM_USED_PARACHUTE ].usItemClass == 0 )
		return;

	// as old V:R: a parachute that has seen its one use, 10 to 19 percent
	OBJECTTYPE parachute;
	if ( CreateItem( VR_ITEM_USED_PARACHUTE, (INT16)( Random( 10 ) + 10 ), &parachute ) )
		AutoPlaceObject( pSoldier, &parachute, FALSE );
}

void VRArrivalTestWrite( const char* szLabel, VRArrivalLog Log )
{
	Log( "ARRIVAL %s: by_parachute=%d pictures_there=%d parachutists=%d plane_picture=%s", szLabel ? szLabel : "",
		 (int)gfDropByParachute, (int)PicturesThere(), (int)gParachutists.size(), VRDropAircraftPicture() ? VRDropAircraftPicture() : "-" );

	for ( UINT16 id = gTacticalStatus.Team[ gbPlayerNum ].bFirstID; id <= gTacticalStatus.Team[ gbPlayerNum ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = MercPtrs[ id ];
		if ( !pSoldier || !pSoldier->bActive )
			continue;

		INT32 iParachutes = 0;
		const UINT32 uiSlots = pSoldier->inv.size();
		for ( UINT32 slot = 0; slot < uiSlots; ++slot )
		{
			if ( pSoldier->inv[ slot ].exists() && pSoldier->inv[ slot ].usItem == VR_ITEM_USED_PARACHUTE )
				iParachutes += pSoldier->inv[ slot ].ubNumberOfObjects;
		}

		const UINT16 usSurface = pSoldier->usAnimSurface;
		Log( "  merc %d profile %d: in_sector=%d animation %d%s, picture %d %s, parachutist=%d, used parachutes %d", (int)id, (int)pSoldier->ubProfile,
			 (int)pSoldier->bInSector, (int)pSoldier->usAnimState, pSoldier->usAnimState == HELIDROP ? " (the drop)" : "", (int)usSurface,
			 usSurface < NUMANIMATIONSURFACETYPES ? gAnimSurfaceDatabase[ usSurface ].Filename : "-",
			 (int)( gParachutists.count( id ) != 0 ), (int)iParachutes );
	}
}
