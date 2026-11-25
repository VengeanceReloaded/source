#include "VRSightingLists.h"
#include "VRCivSides.h"
#include "VRSaveGame.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "opplist.h"
#include "Isometric Utils.h"
#include "FileMan.h"
#include "BufferMan.h"
#include <string.h>

// the highest list number must fit the UINT8 that names a list
static_assert( VR_SIGHTING_LISTS <= 256, "a sighting list is named by one byte" );

// who radioed last, per side of its own; the teams keep theirs in gTacticalStatus
static SoldierID gVRLastMercToRadio[ VR_OWN_SIDE_LISTS ];

UINT8 VRSightingList( const SOLDIERTYPE* pSoldier )
{
	// only civilian groups get a side of their own
	if ( pSoldier->bTeam == CIV_TEAM && VRIsOwnSide( pSoldier->bSide ) )
		return( (UINT8)( MAXTEAMS + ( pSoldier->bSide - VR_FIRST_OWN_SIDE ) ) );

	return( (UINT8)pSoldier->bTeam );
}

UINT8 VRSightingListTeam( UINT8 ubList )
{
	return( ubList < MAXTEAMS ? ubList : (UINT8)CIV_TEAM );
}

BOOLEAN VRUsesSightingList( const SOLDIERTYPE* pSoldier, UINT8 ubList )
{
	return( VRSightingList( pSoldier ) == ubList );
}

SoldierID& VRLastMercToRadio( const SOLDIERTYPE* pSoldier )
{
	UINT8 ubList = VRSightingList( pSoldier );

	if ( ubList >= MAXTEAMS )
		return( gVRLastMercToRadio[ ubList - MAXTEAMS ] );

	return( gTacticalStatus.Team[ ubList ].ubLastMercToRadio );
}

static void ResetList( UINT8 ubList )
{
	memset( gbPublicOpplist[ ubList ], NOT_HEARD_OR_SEEN, sizeof( gbPublicOpplist[ ubList ] ) );
	memset( gbPublicLastKnownOppLevel[ ubList ], 0, sizeof( gbPublicLastKnownOppLevel[ ubList ] ) );
	for ( UINT32 uiSoldier = 0; uiSoldier < TOTAL_SOLDIERS; ++uiSoldier )
		gsPublicLastKnownOppLoc[ ubList ][ uiSoldier ] = NOWHERE;

	gubPublicNoiseVolume[ ubList ] = 0;
	gsPublicNoiseGridNo[ ubList ] = NOWHERE;
	gbPublicNoiseLevel[ ubList ] = 0;

	gVRLastMercToRadio[ ubList - MAXTEAMS ] = NOBODY;
}

void VRResetOwnSideLists( void )
{
	for ( UINT32 uiList = MAXTEAMS; uiList < VR_SIGHTING_LISTS; ++uiList )
		ResetList( (UINT8)uiList );
}

// What DecayPublicOpplist does for a team's list, for the list of one side: a copy of
// that function without the parts that belong to the team as a whole (the team's own
// "last to radio", and the watched locations of its members, which DecayPublicOpplist
// has just aged for the whole team).
static void DecayOwnSideList( UINT8 ubList )
{
	BOOLEAN fNobodyKnown = TRUE;

	// the loudest noise fades; it is forgotten once it is gone
	if ( gubPublicNoiseVolume[ ubList ] > 0 )
	{
		if ( gTacticalStatus.uiFlags & INCOMBAT )
			gubPublicNoiseVolume[ ubList ] = (UINT8)( ( (UINT32)gubPublicNoiseVolume[ ubList ] * 7 ) / 10 );
		else
			gubPublicNoiseVolume[ ubList ] = gubPublicNoiseVolume[ ubList ] / 2;

		if ( gubPublicNoiseVolume[ ubList ] == 0 )
			gsPublicNoiseGridNo[ ubList ] = NOWHERE;
	}

	for ( UINT32 uiLoop = 0; uiLoop < guiNumMercSlots; ++uiLoop )
	{
		SOLDIERTYPE* pSoldier = MercSlots[ uiLoop ];

		// every living soldier who is not one of the list's own
		if ( !pSoldier || !pSoldier->stats.bLife || VRUsesSightingList( pSoldier, ubList ) )
			continue;

		INT8* pbPublOL = &gbPublicOpplist[ ubList ][ pSoldier->ubID ];
		if ( *pbPublOL == NOT_HEARD_OR_SEEN )
			continue;

		fNobodyKnown = FALSE;

		// seen or heard a while ago: one step older
		if ( *pbPublOL >= SEEN_THIS_TURN )
			( *pbPublOL )++;
		else if ( *pbPublOL <= HEARD_THIS_TURN )
			( *pbPublOL )--;

		// too long ago to remember: forget him, and where he was
		if ( *pbPublOL > OLDEST_SEEN_VALUE || *pbPublOL < OLDEST_HEARD_VALUE )
			UpdatePublic( ubList, pSoldier->ubID, NOT_HEARD_OR_SEEN, NOWHERE, 0 );
	}

	// nobody left that the side knows about: forget who made the last radio call
	if ( fNobodyKnown )
		gVRLastMercToRadio[ ubList - MAXTEAMS ] = NOBODY;
}

void VRDecayOwnSideLists( INT8 bTeam )
{
	if ( bTeam != CIV_TEAM )
		return;

	// the sides that have someone here
	BOOLEAN fInUse[ VR_OWN_SIDE_LISTS ] = { FALSE };
	BOOLEAN fAny = FALSE;

	for ( SoldierID id = gTacticalStatus.Team[ bTeam ].bFirstID; id <= gTacticalStatus.Team[ bTeam ].bLastID; ++id )
	{
		const SOLDIERTYPE* pSoldier = id;
		if ( !pSoldier->bActive || !pSoldier->bInSector || !pSoldier->stats.bLife )
			continue;

		UINT8 ubList = VRSightingList( pSoldier );
		if ( ubList >= MAXTEAMS )
		{
			fInUse[ ubList - MAXTEAMS ] = TRUE;
			fAny = TRUE;
		}
	}

	if ( !fAny )
		return;

	for ( UINT32 uiSide = 0; uiSide < VR_OWN_SIDE_LISTS; ++uiSide )
	{
		if ( fInUse[ uiSide ] )
			DecayOwnSideList( (UINT8)( MAXTEAMS + uiSide ) );
	}
}

// ---------------------------------------------------------------------------
// Saved games
// ---------------------------------------------------------------------------

// What is written for one list, after the byte that says which side it belongs to.
struct VR_SAVED_SIGHTING_LIST
{
	INT8	bOpplist[ TOTAL_SOLDIERS ];
	INT32	sLastKnownLoc[ TOTAL_SOLDIERS ];
	INT8	bLastKnownLevel[ TOTAL_SOLDIERS ];
	INT32	sNoiseGridNo;
	UINT16	usLastMercToRadio;
	UINT8	ubNoiseVolume;
	INT8	bNoiseLevel;
};

static BOOLEAN ListHoldsSomething( UINT8 ubList )
{
	if ( gubPublicNoiseVolume[ ubList ] > 0 || gVRLastMercToRadio[ ubList - MAXTEAMS ] != NOBODY )
		return( TRUE );

	for ( UINT32 uiSoldier = 0; uiSoldier < TOTAL_SOLDIERS; ++uiSoldier )
	{
		if ( gbPublicOpplist[ ubList ][ uiSoldier ] != NOT_HEARD_OR_SEEN )
			return( TRUE );
	}
	return( FALSE );
}

static BOOLEAN WriteBlock( HWFILE hFile, const void* pData, UINT32 uiSize )
{
	UINT32 uiNumBytesWritten = 0;

	if ( !FileWrite( hFile, (PTR)pData, uiSize, &uiNumBytesWritten ) )
		return( FALSE );

	return( uiNumBytesWritten == uiSize );
}

BOOLEAN VRSaveSightingLists( HWFILE hFile )
{
	UINT8 ubCount = 0;

	for ( UINT32 uiList = MAXTEAMS; uiList < VR_SIGHTING_LISTS; ++uiList )
	{
		if ( ListHoldsSomething( (UINT8)uiList ) )
			++ubCount;
	}

	if ( !WriteBlock( hFile, &ubCount, sizeof( ubCount ) ) )
		return( FALSE );

	if ( ubCount == 0 )
		return( TRUE );

	VR_SAVED_SIGHTING_LIST* pSaved = new VR_SAVED_SIGHTING_LIST;
	BOOLEAN fOk = TRUE;

	for ( UINT32 uiList = MAXTEAMS; uiList < VR_SIGHTING_LISTS && fOk; ++uiList )
	{
		if ( !ListHoldsSomething( (UINT8)uiList ) )
			continue;

		UINT8 ubSide = (UINT8)( uiList - MAXTEAMS );

		memset( pSaved, 0, sizeof( *pSaved ) );
		memcpy( pSaved->bOpplist, gbPublicOpplist[ uiList ], sizeof( pSaved->bOpplist ) );
		memcpy( pSaved->sLastKnownLoc, gsPublicLastKnownOppLoc[ uiList ], sizeof( pSaved->sLastKnownLoc ) );
		memcpy( pSaved->bLastKnownLevel, gbPublicLastKnownOppLevel[ uiList ], sizeof( pSaved->bLastKnownLevel ) );
		pSaved->sNoiseGridNo = gsPublicNoiseGridNo[ uiList ];
		pSaved->usLastMercToRadio = (UINT16)gVRLastMercToRadio[ ubSide ];
		pSaved->ubNoiseVolume = gubPublicNoiseVolume[ uiList ];
		pSaved->bNoiseLevel = gbPublicNoiseLevel[ uiList ];

		fOk = WriteBlock( hFile, &ubSide, sizeof( ubSide ) ) && WriteBlock( hFile, pSaved, sizeof( *pSaved ) );
	}

	delete pSaved;
	return( fOk );
}

BOOLEAN VRLoadSightingLists( CHAR8** ppBuffer )
{
	VRResetOwnSideLists();

	// saves from before the sides had lists of their own hold nothing for them
	if ( gubVRLoadingSaveGameVersion < VR_SAVE_OWN_SIDE_SIGHTING_LISTS )
		return( TRUE );

	UINT8 ubCount = 0;
	if ( !LoadDataFromBuffer( &ubCount, *ppBuffer, sizeof( ubCount ), "V:R sighting list count" ) )
		return( FALSE );

	if ( ubCount == 0 )
		return( TRUE );

	if ( ubCount > VR_OWN_SIDE_LISTS )
		return( FALSE );

	VR_SAVED_SIGHTING_LIST* pSaved = new VR_SAVED_SIGHTING_LIST;
	BOOLEAN fOk = TRUE;

	for ( UINT8 ubLoop = 0; ubLoop < ubCount && fOk; ++ubLoop )
	{
		UINT8 ubSide = 0;

		fOk = LoadDataFromBuffer( &ubSide, *ppBuffer, sizeof( ubSide ), "V:R sighting list side" ) &&
			  LoadDataFromBuffer( pSaved, *ppBuffer, sizeof( *pSaved ), "V:R sighting list" ) &&
			  ubSide < VR_OWN_SIDE_LISTS;
		if ( !fOk )
			break;

		UINT32 uiList = MAXTEAMS + ubSide;

		memcpy( gbPublicOpplist[ uiList ], pSaved->bOpplist, sizeof( pSaved->bOpplist ) );
		memcpy( gsPublicLastKnownOppLoc[ uiList ], pSaved->sLastKnownLoc, sizeof( pSaved->sLastKnownLoc ) );
		memcpy( gbPublicLastKnownOppLevel[ uiList ], pSaved->bLastKnownLevel, sizeof( pSaved->bLastKnownLevel ) );
		gsPublicNoiseGridNo[ uiList ] = pSaved->sNoiseGridNo;
		gVRLastMercToRadio[ ubSide ] = SoldierID( pSaved->usLastMercToRadio );
		gubPublicNoiseVolume[ uiList ] = pSaved->ubNoiseVolume;
		gbPublicNoiseLevel[ uiList ] = pSaved->bNoiseLevel;
	}

	delete pSaved;
	return( fOk );
}
