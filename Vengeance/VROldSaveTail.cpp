// Old V:R saves (VROldSave.h): the blocks after the vehicles. Layouts:
// docs/old-saves/layout-3-bullets-to-end-and-sector-files.md, sections 3 to 32.

#include "VROldSave.h"
#include "VRLoadNotes.h"
#include "VROldSaveStructs.h"
#include "BufferMan.h"
#include "TeamTurns.h"
#include "Interface Items.h"
#include "Meanwhile.h"
#include "Merc Contract.h"
#include "mercs.h"
#include <cstring>

BOOLEAN VRSkipOldBlock( CHAR8** ppBuffer, UINT32 uiBytes, const CHAR8* szLabel )
{
	if ( ( *ppBuffer - gpLoadBufferStart ) + (INT32)uiBytes > giLoadBufferSize )
	{
		VRLoadFails( szLabel );
		DebugMsg( TOPIC_JA2, DBG_LEVEL_3, String( "Old save corrupted: not enough data to skip %s", szLabel ) );
		return( FALSE );
	}
	*ppBuffer += uiBytes;
	return( TRUE );
}

// Bullets, thrown things and explosions (sections 1, 2 and 5) are read by 1.13's readers as long
// as there are none: a count of 0, at uiCountAt from where the block begins. Their records named
// soldiers in one byte. None of the saves at hand has any, and no way was found to save a game with
// something in the air; a save that has it is not read, and the load fails saying so.
BOOLEAN VRNothingInFlight( CHAR8** ppBuffer, UINT32 uiCountAt )
{
	if ( !VRLoadingOldSave() )
		return( TRUE );

	UINT32 uiCount = 1;
	CHAR8* pCount = *ppBuffer + uiCountAt;
	if ( LoadDataFromBuffer( &uiCount, pCount, sizeof( uiCount ), "old count of things in flight" ) && uiCount == 0 )
		return( TRUE );
	VRLoadFails( "something was in the air when the game was saved" );
	return( FALSE );
}

// ---------------------------------------------------------------------------------------------
// Team turns (section 4): who interrupts whom, by old soldier slot. Nobody is in the middle of an
// interrupt in a game saved at a safe moment; the state starts afresh.

extern UINT16 gubOutOfTurnOrder[ MAXMERCS ];	// Tactical/TeamTurns.cpp
extern SoldierID InterruptOnlyGuynum;
extern BOOLEAN InterruptsAllowed;
extern SoldierID gubLastInterruptedGuy;
extern SoldierID gsWhoThrewRock;

BOOLEAN VRLoadOldTeamTurns( CHAR8** ppBuffer )
{
	VRNoteOldBlock( "Team turn", ppBuffer );
	if ( !VRSkipOldBlock( ppBuffer, 246 + 26, "old team turns" ) )
		return( FALSE );

	gubOutOfTurnOrder[ 0 ] = 255;	// END_OF_INTERRUPTS
	gubOutOfTurnPersons = 0;
	InterruptOnlyGuynum = NOBODY;
	gsWhoThrewRock = NOBODY;
	InterruptsAllowed = TRUE;
	gfHiddenInterrupt = FALSE;
	gubLastInterruptedGuy = NOBODY;
	return( TRUE );
}

// Watched places (section 10): per old soldier slot; emptied with the sight lists
// (VRLoadOldOppList calls InitOpponentKnowledgeSystem).
BOOLEAN VRLoadOldWatchedLocs( CHAR8** ppBuffer )
{
	VRNoteOldBlock( "Watched places", ppBuffer );
	return( VRSkipOldBlock( ppBuffer, 254 * 3 * 5, "old watched locations" ) );
}

// The item on the cursor (section 11): three one-byte fields then, and the item. Never active in
// a saved game; read past and left inactive.
BOOLEAN VRLoadOldItemCursor( CHAR8** ppBuffer, ITEM_CURSOR_SAVE_INFO* pInfo )
{
	VRNoteOldBlock( "Item cursor", ppBuffer );
	if ( !VRSkipOldBlock( ppBuffer, 3, "old item cursor" ) )
		return( FALSE );
	OBJECTTYPE object;
	if ( !VRLoadOldObject( ppBuffer, &object, FALSE ) )
		return( FALSE );
	pInfo->fCursorActive = FALSE;
	pInfo->ubSoldierID = NOBODY;
	pInfo->ubInvSlot = 0;
	return( TRUE );
}

// Meanwhile scenes (section 14): 17 records of 8 bytes then, the character one byte.
BOOLEAN VRLoadOldMeanwhileDefs( CHAR8** ppBuffer )
{
	VRNoteOldBlock( "Meanwhiles", ppBuffer );
	for ( UINT32 i = 0; i < NUM_MEANWHILES; ++i )
	{
		VROldMEANWHILE_DEFINITION old;
		if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( old ), "old MEANWHILE_DEFINITION" ) )
			return( FALSE );
		VRCopyOldMEANWHILE_DEFINITION( old, gMeanwhileDef[ i ] );
	}
	return( TRUE );
}

// Schedules (section 15) belong to the sector that was loaded; an old save opens on the strategic
// map and that sector is loaded from today's map, with its own schedules.
BOOLEAN VRLoadOldSchedules( CHAR8** ppBuffer )
{
	VRNoteOldBlock( "Schedules", ppBuffer );
	UINT8 ubCount = 0;
	if ( !LoadDataFromBuffer( &ubCount, *ppBuffer, sizeof( ubCount ), "old schedule count" ) )
		return( FALSE );
	return( VRSkipOldBlock( ppBuffer, 52 * ubCount, "old schedules" ) );
}

// Contract renewals waiting (section 17): 38 player slots then, one-byte profiles.
BOOLEAN VRLoadOldContractRenewals( CHAR8** ppBuffer, CONTRACT_NEWAL_LIST_NODE* pList, UINT32 uiSlots, UINT8* pubCount )
{
	VRNoteOldBlock( "Contract renewals", ppBuffer );
	struct VROldRenewal { UINT8 ubProfileID; UINT8 ubFiller[ 3 ]; };
	static_assert( sizeof( VROldRenewal ) == 4, "old contract renewal" );

	for ( UINT32 i = 0; i < uiSlots; ++i )
	{
		pList[ i ].ubProfileID = 0;
		memset( pList[ i ].ubFiller, 0, sizeof( pList[ i ].ubFiller ) );
	}
	for ( UINT32 i = 0; i < VR_OLD_PLAYER_SLOTS; ++i )
	{
		VROldRenewal old;
		if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( old ), "old contract renewal" ) )
			return( FALSE );
		if ( i < uiSlots )
			pList[ i ].ubProfileID = VROldProfileNumber( old.ubProfileID );
	}
	return( LoadDataFromBuffer( pubCount, *ppBuffer, sizeof( UINT8 ), "old contract renewal count" ) );
}

// M.E.R.C.'s availability of mercs (section 22): 255 records of 12 bytes then, one-byte profiles.
BOOLEAN VRLoadOldMercAvailability( CHAR8** ppBuffer, CONTITION_FOR_MERC_AVAILABLE* pList, UINT32 uiEntries )
{
	VRNoteOldBlock( "Merc profile extras", ppBuffer );
	struct VROldMercAvailable
	{
		UINT16	usMoneyPaid;
		UINT16	usDay;
		UINT8	ubMercArrayID;
		UINT8	uiIndex;
		UINT8	ProfilId;
		BOOLEAN	NewMercsAvailable;
		BOOLEAN	StartMercsAvailable;
		UINT8	MercBio;
		BOOLEAN	Drunk;
		UINT8	uiAlternateIndex;
	};
	static_assert( sizeof( VROldMercAvailable ) == 12, "old merc availability" );

	memset( pList, 0, sizeof( CONTITION_FOR_MERC_AVAILABLE ) * uiEntries );
	for ( UINT32 i = 0; i < 255; ++i )
	{
		VROldMercAvailable old;
		if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( old ), "old merc availability" ) )
			return( FALSE );
		if ( i >= uiEntries )
			continue;
		pList[ i ].usMoneyPaid = old.usMoneyPaid;
		pList[ i ].usDay = old.usDay;
		pList[ i ].ubMercArrayID = old.ubMercArrayID;
		pList[ i ].uiIndex = old.uiIndex;
		pList[ i ].ProfilId = old.ProfilId ? VROldProfileNumber( old.ProfilId ) : 0;
		pList[ i ].NewMercsAvailable = old.NewMercsAvailable;
		pList[ i ].StartMercsAvailable = old.StartMercsAvailable;
		pList[ i ].MercBio = old.MercBio;
		pList[ i ].Drunk = old.Drunk;
		pList[ i ].uiAlternateIndex = old.uiAlternateIndex;
	}
	return( TRUE );
}

// The leave list's owners (section 18) are profiles; the list had 38 slots then.
extern UINT32 guiLeaveListOwnerProfileId[ CODE_MAXIMUM_NUMBER_OF_PLAYER_SLOTS ];	// Strategic/Map Screen Interface.cpp

UINT32 VRLeaveListSlotsInSave( UINT32 uiSlots )
{
	return( VRLoadingOldSave() ? VR_OLD_PLAYER_SLOTS : uiSlots );
}

void VRFixOldLeaveListOwners( void )
{
	for ( UINT32 i = 0; i < CODE_MAXIMUM_NUMBER_OF_PLAYER_SLOTS; ++i )
	{
		if ( i >= VR_OLD_PLAYER_SLOTS )
			guiLeaveListOwnerProfileId[ i ] = NO_PROFILE;
		else if ( guiLeaveListOwnerProfileId[ i ] != NO_PROFILE )
			guiLeaveListOwnerProfileId[ i ] = VROldProfileNumber( guiLeaveListOwnerProfileId[ i ] );
	}
}
