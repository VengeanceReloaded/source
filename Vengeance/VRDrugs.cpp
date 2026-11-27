#include "VRDrugs.h"
#include "VRSaveGame.h"
#include "Soldier Control.h"
#include "Soldier Profile Type.h"
#include "Overhead Types.h"
#include "SaveLoadGame.h"
#include "BufferMan.h"
#include <string.h>

// ---------------------------------------------------------------------------------------
// Several disabilities from drugs at a time

// turns left, by place in the soldier table and by disability
static UINT16 gusDisabilityTurns[ TOTAL_SOLDIERS ][ NUM_DISABILITIES ];

#define MAX_TURNS	0xFFFF

static BOOLEAN ValidPlace( const SOLDIERTYPE* pSoldier, UINT8 ubDisability )
{
	return( pSoldier != NULL && pSoldier->ubID < TOTAL_SOLDIERS && ubDisability > NO_DISABILITY && ubDisability < NUM_DISABILITIES );
}

BOOLEAN VRDrugDisabilityTaken( SOLDIERTYPE* pSoldier, UINT8 ubDisability, FLOAT dTurns )
{
	if ( !ValidPlace( pSoldier, ubDisability ) )
		return( FALSE );

	UINT16& usTurns = gusDisabilityTurns[ pSoldier->ubID ][ ubDisability ];
	const UINT32 uiTurns = ( dTurns > 0.0f ) ? (UINT32)dTurns : 0;

	// in the list already: it lasts longer
	if ( usTurns > 0 )
	{
		usTurns = (UINT16)__min( (UINT32)MAX_TURNS, usTurns + uiTurns );
		return( TRUE );
	}

	// 1.13's own place is free, or holds this very one: that is where it goes
	if ( pSoldier->newdrugs.drugdisability == NO_DISABILITY || pSoldier->newdrugs.drugdisability == ubDisability )
		return( FALSE );

	// another one is there: this one comes beside it
	usTurns = (UINT16)__min( (UINT32)MAX_TURNS, uiTurns );
	return( TRUE );
}

BOOLEAN VRDrugDisabilitiesWearOff( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier == NULL || pSoldier->ubID >= TOTAL_SOLDIERS )
		return( FALSE );

	BOOLEAN fSomethingLasts = FALSE;
	for ( UINT32 uiDisability = NO_DISABILITY + 1; uiDisability < NUM_DISABILITIES; ++uiDisability )
	{
		UINT16& usTurns = gusDisabilityTurns[ pSoldier->ubID ][ uiDisability ];
		if ( usTurns > 0 && --usTurns > 0 )
			fSomethingLasts = TRUE;
	}
	return( fSomethingLasts );
}

UINT16 VRDrugDisabilityTurns( const SOLDIERTYPE* pSoldier, UINT8 ubDisability )
{
	return( ValidPlace( pSoldier, ubDisability ) ? gusDisabilityTurns[ pSoldier->ubID ][ ubDisability ] : 0 );
}

BOOLEAN VRHasDrugDisability( const SOLDIERTYPE* pSoldier, UINT8 ubDisability )
{
	return( VRDrugDisabilityTurns( pSoldier, ubDisability ) > 0 );
}

void VRSoldierTakesSlot( UINT16 usSoldierID )
{
	if ( usSoldierID < TOTAL_SOLDIERS )
		memset( gusDisabilityTurns[ usSoldierID ], 0, sizeof( gusDisabilityTurns[ usSoldierID ] ) );
}

// ---------------------------------------------------------------------------------------
// The save game: a count, then one record for each disability that still lasts

#pragma pack( push, 1 )
struct SavedDisability
{
	UINT16	usSoldierID;
	UINT8	ubDisability;
	UINT8	ubUnused;
	UINT16	usTurns;
};
#pragma pack( pop )

static BOOLEAN WriteBlock( HWFILE hFile, void* pData, UINT32 uiSize )
{
	UINT32 uiNumBytesWritten = 0;
	if ( !FileWrite( hFile, pData, uiSize, &uiNumBytesWritten ) )
		return( FALSE );
	return( uiNumBytesWritten == uiSize );
}

BOOLEAN VRSaveDrugLists( HWFILE hFile )
{
	UINT32 uiCount = 0;
	for ( UINT32 uiSoldier = 0; uiSoldier < TOTAL_SOLDIERS; ++uiSoldier )
	{
		for ( UINT32 uiDisability = 0; uiDisability < NUM_DISABILITIES; ++uiDisability )
		{
			if ( gusDisabilityTurns[ uiSoldier ][ uiDisability ] > 0 )
				++uiCount;
		}
	}

	if ( !WriteBlock( hFile, &uiCount, sizeof( uiCount ) ) )
		return( FALSE );

	for ( UINT32 uiSoldier = 0; uiSoldier < TOTAL_SOLDIERS; ++uiSoldier )
	{
		for ( UINT32 uiDisability = 0; uiDisability < NUM_DISABILITIES; ++uiDisability )
		{
			if ( gusDisabilityTurns[ uiSoldier ][ uiDisability ] == 0 )
				continue;

			SavedDisability saved = { (UINT16)uiSoldier, (UINT8)uiDisability, 0, gusDisabilityTurns[ uiSoldier ][ uiDisability ] };
			if ( !WriteBlock( hFile, &saved, sizeof( saved ) ) )
				return( FALSE );
		}
	}
	return( TRUE );
}

BOOLEAN VRLoadDrugLists( CHAR8** ppBuffer )
{
	memset( gusDisabilityTurns, 0, sizeof( gusDisabilityTurns ) );

	// saves from before the list hold nothing for it
	if ( gubVRLoadingSaveGameVersion < VR_SAVE_DRUG_DISABILITY_LISTS )
		return( TRUE );

	UINT32 uiCount = 0;
	if ( !LoadDataFromBuffer( &uiCount, *ppBuffer, sizeof( uiCount ), "V:R drug disability count" ) )
		return( FALSE );
	if ( uiCount > (UINT32)TOTAL_SOLDIERS * NUM_DISABILITIES )
		return( FALSE );

	for ( UINT32 uiRecord = 0; uiRecord < uiCount; ++uiRecord )
	{
		SavedDisability saved;
		if ( !LoadDataFromBuffer( &saved, *ppBuffer, sizeof( saved ), "V:R drug disability" ) )
			return( FALSE );

		// a record that fits no place is passed over: the tables may have been smaller or larger when it was written
		if ( saved.usSoldierID < TOTAL_SOLDIERS && saved.ubDisability > NO_DISABILITY && saved.ubDisability < NUM_DISABILITIES )
			gusDisabilityTurns[ saved.usSoldierID ][ saved.ubDisability ] = saved.usTurns;
	}
	return( TRUE );
}
