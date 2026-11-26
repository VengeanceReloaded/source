#include "VRForemen.h"
#include "VRGameOptions.h"
#include "VRText.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Campaign Types.h"
#include "Facilities.h"
#include "Assignments.h"
#include "Strategic Mines.h"
#include "Map Screen Interface.h"
#include "strategicmap.h"
#include "Game Clock.h"
#include "GameSettings.h"
#include "Interface.h"
#include "Overhead.h"
#include "Text.h"
#include "MessageBoxScreen.h"
#include <string.h>
#include <stdlib.h>
#include <wchar.h>

// ---------------------------------------------------------------------------------------
// What the data says

enum { MANAGES_NOTHING, MANAGES_MINE, MANAGES_OIL_RIG };

// per facility type: what its staff manages
static UINT8 gubManages[ MAX_NUM_FACILITY_TYPES ];

// per background: what it adds to a mine's and to a rig's income, in per cent
static INT16 gsMineIncome[ NUM_BACKGROUND ];
static INT16 gsOilRigIncome[ NUM_BACKGROUND ];

// the values of the background being read
static INT16 gsReadMineIncome = 0;
static INT16 gsReadOilRigIncome = 0;

BOOLEAN VRReadManagerJob( const CHAR8* szJobName, UINT32 uiFacilityType )
{
	UINT8 ubManages = MANAGES_NOTHING;

	if ( strcmp( szJobName, "MANAGE_MINE" ) == 0 )
		ubManages = MANAGES_MINE;
	else if ( strcmp( szJobName, "MANAGE_OIL_RIG" ) == 0 )
		ubManages = MANAGES_OIL_RIG;

	if ( ubManages == MANAGES_NOTHING || uiFacilityType >= MAX_NUM_FACILITY_TYPES )
		return( FALSE );

	gubManages[ uiFacilityType ] = ubManages;
	return( TRUE );
}

BOOLEAN VRIsBackgroundTag( const CHAR8* szName )
{
	return( strcmp( szName, "mine_income" ) == 0 || strcmp( szName, "oil_rig_income" ) == 0 );
}

static INT16 Percentage( const CHAR8* szValue )
{
	return( (INT16)__min( 100, __max( -100, atol( szValue ) ) ) );
}

BOOLEAN VRReadBackgroundTag( const CHAR8* szName, const CHAR8* szValue )
{
	if ( strcmp( szName, "mine_income" ) == 0 )
		gsReadMineIncome = Percentage( szValue );
	else if ( strcmp( szName, "oil_rig_income" ) == 0 )
		gsReadOilRigIncome = Percentage( szValue );
	else
		return( FALSE );

	return( TRUE );
}

void VRBackgroundRead( UINT32 uiBackground, BOOLEAN fTextOnly )
{
	// a file that only translates the names leaves the values alone
	if ( !fTextOnly && uiBackground < NUM_BACKGROUND )
	{
		gsMineIncome[ uiBackground ] = gsReadMineIncome;
		gsOilRigIncome[ uiBackground ] = gsReadOilRigIncome;
	}

	gsReadMineIncome = 0;
	gsReadOilRigIncome = 0;
}

void VRBackgroundManagerValues( UINT16 usBackground, INT16* psMine, INT16* psOilRig )
{
	*psMine = ( usBackground < NUM_BACKGROUND ) ? gsMineIncome[ usBackground ] : 0;
	*psOilRig = ( usBackground < NUM_BACKGROUND ) ? gsOilRigIncome[ usBackground ] : 0;
}

static UINT8 WhatStaffManages( INT32 iFacilityType )
{
	if ( iFacilityType < 0 || iFacilityType >= MAX_NUM_FACILITY_TYPES )
		return( MANAGES_NOTHING );

	return( gubManages[ iFacilityType ] );
}

BOOLEAN VRIsManagerJob( UINT8 ubFacilityType, UINT8 ubAssignmentType )
{
	return( ubAssignmentType == FAC_STAFF && WhatStaffManages( ubFacilityType ) != MANAGES_NOTHING );
}

BOOLEAN VRSectorHasOilRig( UINT8 ubSector )
{
	for ( UINT32 uiType = 0; uiType < NUM_FACILITY_TYPES && uiType < MAX_NUM_FACILITY_TYPES; ++uiType )
	{
		if ( gubManages[ uiType ] == MANAGES_OIL_RIG && gFacilityLocations[ ubSector ][ uiType ].fFacilityHere )
			return( TRUE );
	}
	return( FALSE );
}

// What a character's background adds to the income of the kind of place he runs. A merc's
// background counts only while the game uses backgrounds, as all of a merc's background does;
// a head miner's always counts, or switching backgrounds off would halve every mine.
static INT32 WorthAsManager( ProfileID profile, UINT8 ubManages, BOOLEAN fOnlyWithBackgrounds )
{
	if ( profile == NO_PROFILE || profile >= NUM_PROFILES )
		return( 0 );
	if ( fOnlyWithBackgrounds && !UsingBackGroundSystem() )
		return( 0 );

	const UINT16 usBackground = gMercProfiles[ profile ].usBackground;
	if ( usBackground >= NUM_BACKGROUND )
		return( 0 );

	switch ( ubManages )
	{
		case MANAGES_MINE:		return( gsMineIncome[ usBackground ] );
		case MANAGES_OIL_RIG:	return( gsOilRigIncome[ usBackground ] );
	}
	return( 0 );
}

// ---------------------------------------------------------------------------------------
// The head miner

// TRUE if the head miner 1.13 knows for this mine is at work: alive, in the mine's sector on the
// surface, and not one of the player's.
static BOOLEAN HeadMinerRunsMine( INT8 bMine, ProfileID* pusProfile )
{
	if ( bMine < 0 || bMine >= MAX_NUMBER_OF_MINES )
		return( FALSE );

	// "none" comes back as the largest number
	const UINT8 ubIndex = GetHeadMinerIndexForMine( bMine );
	if ( ubIndex >= gHeadMinerData.size() )
		return( FALSE );

	const ProfileID profile = (ProfileID)gHeadMinerData[ ubIndex ].usProfileId;
	if ( profile == NO_PROFILE || profile >= NUM_PROFILES )
		return( FALSE );

	const MERCPROFILESTRUCT& miner = gMercProfiles[ profile ];
	if ( miner.bLife <= 0 || miner.bMercStatus == MERC_IS_DEAD )
		return( FALSE );
	if ( miner.bSectorZ != 0 || GetMineIndexForSector( miner.sSectorX, miner.sSectorY ) != bMine )
		return( FALSE );
	if ( FindSoldierByProfileID( profile, TRUE ) )
		return( FALSE );

	*pusProfile = profile;
	return( TRUE );
}

// ---------------------------------------------------------------------------------------
// Income

INT32 VRMineManagerModifier( UINT8 ubMine )
{
	INT32 iModifier = -(INT32)gVRExternalOptions.ubMineNoForemanPenalty;
	BOOLEAN fMercManages = FALSE;

	// the mercs, as 1.13 goes through them for its facility bonuses
	for ( UINT32 uiCounter = 0; uiCounter < CODE_MAXIMUM_NUMBER_OF_PLAYER_SLOTS && gCharactersList[ uiCounter ].fValid; ++uiCounter )
	{
		SOLDIERTYPE* pSoldier = gCharactersList[ uiCounter ].usSolID;

		if ( ( pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) || pSoldier->bSectorZ != 0 ||
			 pSoldier->stats.bLife < OKLIFE || pSoldier->flags.fMercAsleep )
			continue;

		const INT8 bJob = GetSoldierFacilityAssignmentIndex( pSoldier );
		if ( bJob < 0 )
			continue;

		const UINT8 ubFacilityType = (UINT8)pSoldier->sFacilityTypeOperated;
		if ( !VRIsManagerJob( ubFacilityType, (UINT8)bJob ) )
			continue;
		if ( GetMineIndexForSector( pSoldier->sSectorX, pSoldier->sSectorY ) != (INT8)ubMine )
			continue;
		if ( !CanCharacterFacility( pSoldier, ubFacilityType, (UINT8)bJob ) )
			continue;
		if ( GetWorldTotalMin() - pSoldier->uiLastAssignmentChangeMin < (UINT32)gGameExternalOptions.ubMinutesForAssignmentToCount )
			continue;

		iModifier += WorthAsManager( pSoldier->ubProfile, WhatStaffManages( ubFacilityType ), TRUE );
		fMercManages = TRUE;
	}

	// nobody of the player's: the head miner, if he is at work
	ProfileID headMiner = NO_PROFILE;
	if ( !fMercManages && HeadMinerRunsMine( (INT8)ubMine, &headMiner ) )
	{
		const MERCPROFILESTRUCT& miner = gMercProfiles[ headMiner ];
		const BOOLEAN fOilRig = VRSectorHasOilRig( (UINT8)SECTOR( miner.sSectorX, miner.sSectorY ) );
		iModifier += WorthAsManager( headMiner, fOilRig ? MANAGES_OIL_RIG : MANAGES_MINE, FALSE );
	}

	return( iModifier );
}

// ---------------------------------------------------------------------------------------
// Taking the job

BOOLEAN VRManagerJobIsTaken( SOLDIERTYPE* pSoldier, UINT8 ubFacilityType, UINT8 ubAssignmentType, BOOLEAN fTellPlayer )
{
	if ( !VRIsManagerJob( ubFacilityType, ubAssignmentType ) )
		return( FALSE );

	ProfileID headMiner = NO_PROFILE;
	if ( !HeadMinerRunsMine( GetMineIndexForSector( pSoldier->sSectorX, pSoldier->sSectorY ), &headMiner ) )
		return( FALSE );

	if ( fTellPlayer )
	{
		CHAR16 sString[ 256 ];
		swprintf( sString, 256, VRText( VR_TEXT_ALREADY_HAS_FOREMAN ), pTownNames[ GetTownIdForSector( pSoldier->sSectorX, pSoldier->sSectorY ) ] );
		DoScreenIndependantMessageBox( sString, MSG_BOX_FLAG_OK, NULL );
	}
	return( TRUE );
}

BOOLEAN VRBornManager( SOLDIERTYPE* pSoldier, UINT8 ubFacilityType, UINT8 ubAssignmentType )
{
	return( VRIsManagerJob( ubFacilityType, ubAssignmentType ) &&
			WorthAsManager( pSoldier->ubProfile, WhatStaffManages( ubFacilityType ), TRUE ) != 0 );
}

// ---------------------------------------------------------------------------------------
// Names

static STR16 Name( VRTextId id )
{
	return( const_cast<STR16>( VRText( id ) ) );
}

STR16 VRFacilityJobName( UINT8 ubFacilityType, INT32 iAssignmentType, STR16 szDefault )
{
	if ( iAssignmentType != FAC_STAFF )
		return( szDefault );

	switch ( WhatStaffManages( ubFacilityType ) )
	{
		case MANAGES_MINE:		return( Name( VR_TEXT_MINING_FOREMAN ) );
		case MANAGES_OIL_RIG:	return( Name( VR_TEXT_DRILLING_FOREMAN ) );
	}
	return( szDefault );
}

STR16 VRAssignmentName( SOLDIERTYPE* pSoldier, STR16 szDefault, BOOLEAN fLong )
{
	if ( pSoldier->bAssignment != FACILITY_STAFF )
		return( szDefault );

	switch ( WhatStaffManages( pSoldier->sFacilityTypeOperated ) )
	{
		case MANAGES_MINE:		return( Name( fLong ? VR_TEXT_MINING_FOREMAN : VR_TEXT_FOREMAN ) );
		case MANAGES_OIL_RIG:	return( Name( fLong ? VR_TEXT_DRILLING_FOREMAN : VR_TEXT_FOREMAN ) );
	}
	return( szDefault );
}

void VRAppendBackgroundHelp( UINT16 usBackground, CHAR16* szHelp )
{
	CHAR16 szLine[ 260 ];

	if ( !gGameExternalOptions.fBackgroundTooltipDetails || usBackground >= NUM_BACKGROUND )
		return;

	if ( gsMineIncome[ usBackground ] )
	{
		swprintf( szLine, 260, VRText( VR_TEXT_BACKGROUND_MINE_INCOME ), gsMineIncome[ usBackground ] > 0 ? L"+" : L"", (INT32)gsMineIncome[ usBackground ] );
		wcscat( szHelp, szLine );
	}
	if ( gsOilRigIncome[ usBackground ] )
	{
		swprintf( szLine, 260, VRText( VR_TEXT_BACKGROUND_OIL_RIG_INCOME ), gsOilRigIncome[ usBackground ] > 0 ? L"+" : L"", (INT32)gsOilRigIncome[ usBackground ] );
		wcscat( szHelp, szLine );
	}
}
