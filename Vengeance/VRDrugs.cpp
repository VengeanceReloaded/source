#include "VRDrugs.h"
#include "VRSaveGame.h"
#include "Soldier Control.h"
#include "Soldier Profile Type.h"
#include "Overhead Types.h"
#include "SaveLoadGame.h"
#include "BufferMan.h"
#include "Dialogue Control.h"
#include "Interface.h"
#include <string.h>
#include <vector>

// V:R's kinds of drug effect lie above 1.13's own and inside its table
static_assert( (int)VR_DRUG_EFFECT_FIRST > (int)DRUG_EFFECT_WIS, "1.13 has taken a kind of drug effect that V:R uses: move V:R's (Vengeance/VRDrugs.h)" );
static_assert( (int)VR_DRUG_EFFECT_SIGHT < (int)DRUG_EFFECT_MAX, "1.13's table of drug effects has become smaller than V:R's kinds need" );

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

static BOOLEAN DisabilitiesWearOff( SOLDIERTYPE* pSoldier )
{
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

// ---------------------------------------------------------------------------------------
// Effects that start later

#pragma pack( push, 1 )
struct WaitingEffect
{
	UINT16	usSoldierID;
	UINT8	fDisability;	// a disability; else one of 1.13's DRUG_EFFECT kinds
	UINT8	ubWhich;
	UINT16	usTurnsToGo;
	UINT16	usDuration;
	INT16	sSize;			// of a DRUG_EFFECT
};
#pragma pack( pop )

static std::vector<WaitingEffect> gWaiting;

BOOLEAN VRDrugEffectStartsLater( SOLDIERTYPE* pSoldier, UINT16 usDelay, UINT8 ubEffect, UINT16 usDuration, INT16 sSize, FLOAT dShare )
{
	if ( usDelay == 0 || pSoldier == NULL || pSoldier->ubID >= TOTAL_SOLDIERS || ubEffect >= DRUG_EFFECT_MAX )
		return( FALSE );

	// 1.13 scales the size of an effect by how much of the item was used, and leaves its length alone
	const WaitingEffect waiting = { (UINT16)pSoldier->ubID, FALSE, ubEffect, usDelay, usDuration, (INT16)( sSize * dShare ) };
	gWaiting.push_back( waiting );
	pSoldier->usSoldierFlagMask |= SOLDIER_DRUGGED;
	return( TRUE );
}

BOOLEAN VRDrugDisabilityStartsLater( SOLDIERTYPE* pSoldier, UINT16 usDelay, UINT8 ubDisability, UINT16 usDuration, FLOAT dShare )
{
	if ( usDelay == 0 || !ValidPlace( pSoldier, ubDisability ) )
		return( FALSE );

	// 1.13 scales the length of a disability by how much of the item was used
	const FLOAT dTurns = usDuration * dShare;
	const WaitingEffect waiting = { (UINT16)pSoldier->ubID, TRUE, ubDisability, usDelay, (UINT16)__min( (FLOAT)MAX_TURNS, __max( 0.0f, dTurns ) ), 0 };
	gWaiting.push_back( waiting );
	pSoldier->usSoldierFlagMask |= SOLDIER_DRUGGED;
	return( TRUE );
}

// An effect that is due starts, as ApplyDrugs_New would start it now. FALSE if it has to wait: an effect of the
// same kind with the opposite sign is still running (the crash comes when the boost is over).
static BOOLEAN Start( SOLDIERTYPE* pSoldier, const WaitingEffect& waiting )
{
	DRUGS& drugs = pSoldier->newdrugs;

	if ( waiting.fDisability )
	{
		// beside the one he has, or into 1.13's own place: a copy of what 1.13 does there
		if ( !VRDrugDisabilityTaken( pSoldier, waiting.ubWhich, (FLOAT)waiting.usDuration ) )
		{
			if ( drugs.drugdisability == waiting.ubWhich )
			{
				drugs.drugdisability_duration = (UINT16)__min( (UINT32)MAX_TURNS, (UINT32)drugs.drugdisability_duration + waiting.usDuration );
			}
			else
			{
				drugs.drugdisability = waiting.ubWhich;
				drugs.drugdisability_duration = waiting.usDuration;
			}
		}
		return( TRUE );
	}

	const UINT8 ubEffect = waiting.ubWhich;
	if ( waiting.usDuration == 0 )
		return( TRUE );

	if ( drugs.duration[ ubEffect ] )
	{
		if ( ( drugs.size[ ubEffect ] > 0 && waiting.sSize < 0 ) || ( drugs.size[ ubEffect ] < 0 && waiting.sSize > 0 ) )
			return( FALSE );

		// 1.13's rule for two effects of a kind: one effect of the same sum and the mean length
		const INT32 iSum = (INT32)drugs.duration[ ubEffect ] * drugs.size[ ubEffect ] + (INT32)waiting.usDuration * waiting.sSize;
		const UINT16 usDuration = (UINT16)( ( (UINT32)drugs.duration[ ubEffect ] + waiting.usDuration ) / 2 );
		if ( usDuration )
		{
			drugs.duration[ ubEffect ] = usDuration;
			drugs.size[ ubEffect ] = (INT16)( iSum / usDuration );
		}
	}
	else
	{
		drugs.duration[ ubEffect ] = waiting.usDuration;
		drugs.size[ ubEffect ] = waiting.sSize;
	}
	return( TRUE );
}

static BOOLEAN WaitingEffectsComeNearer( SOLDIERTYPE* pSoldier )
{
	BOOLEAN fSomethingWaitsOrStarted = FALSE;

	// (an effect that starts adds nothing to the list, so the count does not move under the loop)
	for ( size_t i = 0; i < gWaiting.size(); )
	{
		WaitingEffect& waiting = gWaiting[ i ];
		if ( waiting.usSoldierID != (UINT16)pSoldier->ubID )
		{
			++i;
			continue;
		}

		fSomethingWaitsOrStarted = TRUE;
		if ( waiting.usTurnsToGo > 0 )
			--waiting.usTurnsToGo;

		if ( waiting.usTurnsToGo == 0 && Start( pSoldier, waiting ) )
			gWaiting.erase( gWaiting.begin() + i );
		else
			++i;
	}
	return( fSomethingWaitsOrStarted );
}

// ---------------------------------------------------------------------------------------
// Sight, tunnel vision, blindness, interrupts, stealth

// The size of one of V:R's kinds of effect while it runs.
static INT16 Running( const SOLDIERTYPE* pSoldier, UINT8 ubEffect )
{
	if ( pSoldier == NULL || pSoldier->newdrugs.duration[ ubEffect ] == 0 )
		return( 0 );
	return( pSoldier->newdrugs.size[ ubEffect ] );
}

INT16 VRDrugSightRangeBonus( const SOLDIERTYPE* pSoldier )
{
	return( Running( pSoldier, VR_DRUG_EFFECT_SIGHT ) );
}

UINT8 VRDrugTunnelVision( const SOLDIERTYPE* pSoldier, UINT8 ubUsual )
{
	const INT32 iTunnel = (INT32)ubUsual + Running( pSoldier, VR_DRUG_EFFECT_TUNNELVISION );
	return( (UINT8)__max( 0, __min( 100, iTunnel ) ) );
}

INT16 VRDrugInterruptModifier( const SOLDIERTYPE* pSoldier )
{
	return( Running( pSoldier, VR_DRUG_EFFECT_INTERRUPT ) );
}

INT32 VRDrugStealthModifier( const SOLDIERTYPE* pSoldier )
{
	return( Running( pSoldier, VR_DRUG_EFFECT_STEALTH ) );
}

// Blind while the effect runs: the game's own blindness (after a flash) is kept at least as long as the effect
// has turns left. The game takes one off after this in the same end of turn.
static void DrugBlinds( SOLDIERTYPE* pSoldier )
{
	const UINT16 usTurns = pSoldier->newdrugs.duration[ VR_DRUG_EFFECT_BLIND ];
	if ( usTurns == 0 )
		return;

	const INT8 bTurns = (INT8)__min( 127, usTurns );
	if ( pSoldier->bBlindedCounter >= bTurns )
		return;

	// he has just lost his sight
	if ( pSoldier->bBlindedCounter == 0 && ( pSoldier->flags.uiStatusFlags & SOLDIER_PC ) )
		TacticalCharacterDialogue( pSoldier, QUOTE_BLINDED );

	pSoldier->bBlindedCounter = bTurns;
	fInterfacePanelDirty = DIRTYLEVEL2;
}

BOOLEAN VRDrugsEndTurn( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier == NULL || pSoldier->ubID >= TOTAL_SOLDIERS )
		return( FALSE );

	const BOOLEAN fDisabilities = DisabilitiesWearOff( pSoldier );
	const BOOLEAN fWaiting = WaitingEffectsComeNearer( pSoldier );
	DrugBlinds( pSoldier );
	return( fDisabilities || fWaiting );
}

INT32 VRWaitingDrugEffects( const SOLDIERTYPE* pSoldier, INT32 iPlace, BOOLEAN* pfDisability, UINT8* pubWhich, UINT16* pusTurnsToGo, UINT16* pusDuration, INT16* psSize )
{
	INT32 iCount = 0;
	if ( pSoldier == NULL )
		return( 0 );

	for ( size_t i = 0; i < gWaiting.size(); ++i )
	{
		if ( gWaiting[ i ].usSoldierID != (UINT16)pSoldier->ubID )
			continue;

		if ( iCount == iPlace )
		{
			*pfDisability = gWaiting[ i ].fDisability;
			*pubWhich = gWaiting[ i ].ubWhich;
			*pusTurnsToGo = gWaiting[ i ].usTurnsToGo;
			*pusDuration = gWaiting[ i ].usDuration;
			*psSize = gWaiting[ i ].sSize;
		}
		++iCount;
	}
	return( iCount );
}

void VRSoldierTakesSlot( UINT16 usSoldierID )
{
	if ( usSoldierID >= TOTAL_SOLDIERS )
		return;

	memset( gusDisabilityTurns[ usSoldierID ], 0, sizeof( gusDisabilityTurns[ usSoldierID ] ) );

	for ( size_t i = 0; i < gWaiting.size(); )
	{
		if ( gWaiting[ i ].usSoldierID == usSoldierID )
			gWaiting.erase( gWaiting.begin() + i );
		else
			++i;
	}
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

// The waiting effects: a count, then the records as they are kept

BOOLEAN VRSaveWaitingDrugEffects( HWFILE hFile )
{
	UINT32 uiCount = (UINT32)gWaiting.size();
	if ( !WriteBlock( hFile, &uiCount, sizeof( uiCount ) ) )
		return( FALSE );

	for ( UINT32 uiRecord = 0; uiRecord < uiCount; ++uiRecord )
	{
		if ( !WriteBlock( hFile, &gWaiting[ uiRecord ], sizeof( WaitingEffect ) ) )
			return( FALSE );
	}
	return( TRUE );
}

BOOLEAN VRLoadWaitingDrugEffects( CHAR8** ppBuffer )
{
	gWaiting.clear();

	// saves from before effects could start later hold none
	if ( gubVRLoadingSaveGameVersion < VR_SAVE_WAITING_DRUG_EFFECTS )
		return( TRUE );

	UINT32 uiCount = 0;
	if ( !LoadDataFromBuffer( &uiCount, *ppBuffer, sizeof( uiCount ), "V:R waiting drug effect count" ) )
		return( FALSE );
	if ( uiCount > 100000 )
		return( FALSE );

	for ( UINT32 uiRecord = 0; uiRecord < uiCount; ++uiRecord )
	{
		WaitingEffect waiting;
		if ( !LoadDataFromBuffer( &waiting, *ppBuffer, sizeof( waiting ), "V:R waiting drug effect" ) )
			return( FALSE );

		// a record that fits no place is passed over
		if ( waiting.usSoldierID >= TOTAL_SOLDIERS )
			continue;
		if ( waiting.fDisability ? ( waiting.ubWhich == NO_DISABILITY || waiting.ubWhich >= NUM_DISABILITIES ) : ( waiting.ubWhich >= DRUG_EFFECT_MAX ) )
			continue;
		gWaiting.push_back( waiting );
	}
	return( TRUE );
}
