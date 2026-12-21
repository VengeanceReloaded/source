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
#include "worlddef.h"
#include "worldman.h"
#include "Isometric Utils.h"
#include "Render Fun.h"
#include <set>
#include <vector>

#define VR_ITEM_USED_PARACHUTE		3001

// in tiles: how far from the drop point a parachutist may land, and the least distance between two landings
#define VR_DROP_SCATTER				( WORLD_COLS / 4 )
#define VR_DROP_APART				6

// jump groups; Merc Entering.cpp lets three go at a time
#define VR_DROP_GROUP				3

#define AIRCRAFT_PICTURE			"TILECACHE\\VR_PLANE.STI"
#define AIRCRAFT_SOUND				"SOUNDS\\VR_PLANE.WAV"

// those seated as parachutists, and what the last one seated was
static std::set<UINT16>	gParachutists;
static BOOLEAN			gfDropByParachute = FALSE;

// landings of the running drop, and its drop point
static std::vector<INT32>	gLandings;
static INT32				giDropPoint = -1;
static size_t				guiLandingsGiven = 0;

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

	// Skyrider's passengers and enemy troops use the rope
	const BOOLEAN fParachute = ( pSoldier && pSoldier->bTeam == gbPlayerNum &&
								 !( pSoldier->usSoldierFlagMask & SOLDIER_AIRDROP ) && PicturesThere() );

	if ( fParachute )
		gParachutists.insert( ubID.i );
	else
		gParachutists.erase( ubID.i );

	// a new drop is being set up: landings are picked when the first one jumps
	giDropPoint = -1;

	gfDropByParachute = fParachute;
}

// Tactical/PATHAI.cpp: marks every tile reachable on foot (MAPELEMENT_REACHABLE)
extern void GlobalReachableTest( INT32 sStartGridNo );

static BOOLEAN GoodLanding( SOLDIERTYPE* pSoldier, INT32 sGridNo )
{
	UINT16 usRoom = 0;

	if ( TileIsOutOfBounds( sGridNo ) || !GridNoOnVisibleWorldTile( sGridNo ) )
		return( FALSE );
	if ( !( gpWorldLevelData[ sGridNo ].uiFlags & MAPELEMENT_REACHABLE ) )
		return( FALSE );
	if ( Water( sGridNo, 0 ) || InARoom( sGridNo, &usRoom ) || FlatRoofAboveGridNo( sGridNo ) )
		return( FALSE );
	if ( !NewOKDestination( pSoldier, sGridNo, TRUE, 0 ) )
		return( FALSE );

	for ( size_t i = 0; i < gLandings.size(); ++i )
	{
		if ( PythSpacesAway( gLandings[ i ], sGridNo ) < VR_DROP_APART )
			return( FALSE );
	}

	return( TRUE );
}

// All landings in one go: the reachable marks are scratch space and do not last.
static void PickLandings( SOLDIERTYPE* pSoldier, INT32 sDropPoint )
{
	gLandings.clear();
	guiLandingsGiven = 0;
	giDropPoint = sDropPoint;

	if ( TileIsOutOfBounds( sDropPoint ) )
		return;

	GlobalReachableTest( sDropPoint );

	const INT32 iDropX = sDropPoint % WORLD_COLS;
	const INT32 iDropY = sDropPoint / WORLD_COLS;
	const size_t uiWanted = gParachutists.size();

	for ( INT32 iTry = 0; iTry < 2000 && gLandings.size() < uiWanted; ++iTry )
	{
		const INT32 iDX = (INT32)Random( 2 * VR_DROP_SCATTER + 1 ) - VR_DROP_SCATTER;
		const INT32 iDY = (INT32)Random( 2 * VR_DROP_SCATTER + 1 ) - VR_DROP_SCATTER;
		const INT32 iX = iDropX + iDX;
		const INT32 iY = iDropY + iDY;

		if ( iDX * iDX + iDY * iDY > VR_DROP_SCATTER * VR_DROP_SCATTER || iX < 0 || iX >= WORLD_COLS || iY < 0 || iY >= WORLD_ROWS )
			continue;

		const INT32 sGridNo = iX + iY * WORLD_COLS;
		if ( GoodLanding( pSoldier, sGridNo ) )
			gLandings.push_back( sGridNo );
	}
}

INT32 VRLandingTile( SoldierID ubID, INT32 sDropPoint )
{
	if ( ubID >= TOTAL_SOLDIERS || gParachutists.count( ubID.i ) == 0 )
		return( sDropPoint );

	if ( giDropPoint != sDropPoint || guiLandingsGiven >= gLandings.size() )
		PickLandings( MercPtrs[ ubID.i ], sDropPoint );

	if ( guiLandingsGiven < gLandings.size() )
	{
		const INT32 sLanding = gLandings[ guiLandingsGiven ];

		// most land out of sight of the drop point: show the first of every group
		if ( guiLandingsGiven % VR_DROP_GROUP == 0 )
			LocateGridNo( sLanding );

		++guiLandingsGiven;
		return( sLanding );
	}

	return( sDropPoint );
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

	// a used parachute, 10 to 19 percent
	OBJECTTYPE parachute;
	if ( CreateItem( VR_ITEM_USED_PARACHUTE, (INT16)( Random( 10 ) + 10 ), &parachute ) )
		AutoPlaceObject( pSoldier, &parachute, FALSE, NO_SLOT, FALSE, FALSE );	// no backpack buttons: hired from the laptop, the tactical panel's pictures are not loaded
}

void VRArrivalTestWrite( const char* szLabel, VRArrivalLog Log )
{
	Log( "ARRIVAL %s: by_parachute=%d pictures_there=%d parachutists=%d plane_picture=%s drop_point=%d landings_picked=%d scatter=%d apart=%d", szLabel ? szLabel : "",
		 (int)gfDropByParachute, (int)PicturesThere(), (int)gParachutists.size(), VRDropAircraftPicture() ? VRDropAircraftPicture() : "-",
		 (int)giDropPoint, (int)gLandings.size(), VR_DROP_SCATTER, VR_DROP_APART );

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
		Log( "  merc %d profile %d: in_sector=%d tile %d (%d from the drop point) animation %d%s, picture %d %s, parachutist=%d, used parachutes %d", (int)id, (int)pSoldier->ubProfile,
			 (int)pSoldier->bInSector, (int)pSoldier->sGridNo,
			 ( pSoldier->bInSector && giDropPoint >= 0 && !TileIsOutOfBounds( pSoldier->sGridNo ) ) ? (int)PythSpacesAway( giDropPoint, pSoldier->sGridNo ) : -1,
			 (int)pSoldier->usAnimState, pSoldier->usAnimState == HELIDROP ? " (the drop)" : "", (int)usSurface,
			 usSurface < NUMANIMATIONSURFACETYPES ? gAnimSurfaceDatabase[ usSurface ].Filename : "-",
			 (int)( gParachutists.count( id ) != 0 ), (int)iParachutes );
	}
}
