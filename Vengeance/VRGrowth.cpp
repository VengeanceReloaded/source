#include "VRGrowth.h"
#include "Soldier Profile.h"
#include "GameSettings.h"
#include <string.h>
#include <stdlib.h>

// What MercProfiles.xml states, per profile; 0 for none.
static UINT8 gubLevelGrowth[ NUM_PROFILES ];

// The profile whose tags are being read.
static UINT8 gubPendingLevelGrowth = 0;

BOOLEAN VRIsGrowthTag( const char* szName )
{
	return( strcmp( szName, "VRLevelGrowth" ) == 0 );
}

BOOLEAN VRReadGrowthTag( const char* szName, const char* szText )
{
	if ( !VRIsGrowthTag( szName ) )
		return( FALSE );

	const unsigned long ulValue = strtoul( szText, NULL, 10 );

	// 1 to 100: slower than usual or the usual; anything else counts as not stated
	gubPendingLevelGrowth = ( ulValue >= 1 && ulValue <= 100 ) ? (UINT8)ulValue : 0;
	return( TRUE );
}

void VRGrowthEndOfProfile( UINT32 uiProfile, BOOLEAN fTextOnly )
{
	// a pass that only reads a language's names leaves the numbers alone
	if ( !fTextOnly && uiProfile < NUM_PROFILES )
		gubLevelGrowth[ uiProfile ] = gubPendingLevelGrowth;

	gubPendingLevelGrowth = 0;
}

void VRWriteGrowth( HWFILE hFile, UINT32 uiProfile )
{
	if ( uiProfile < NUM_PROFILES && gubLevelGrowth[ uiProfile ] )
		FilePrintf( hFile, "\t\t<VRLevelGrowth>%d</VRLevelGrowth>\r\n", (INT32)gubLevelGrowth[ uiProfile ] );
}

UINT8 VRLevelGrowthPercent( UINT32 uiProfile )
{
	if ( uiProfile >= NUM_PROFILES || !gubLevelGrowth[ uiProfile ] )
		return( 100 );

	return( gubLevelGrowth[ uiProfile ] );
}

UINT16 VRLevelSubpointsPerPoint( const MERCPROFILESTRUCT* pProfile, UINT16 usUsual )
{
	if ( !gGameExternalOptions.fMercGrowthModifiersEnabled || !pProfile )
		return( usUsual );

	// only the game's own profiles have a number
	if ( pProfile < &gMercProfiles[ 0 ] || pProfile >= &gMercProfiles[ NUM_PROFILES ] )
		return( usUsual );

	const UINT8 ubPercent = VRLevelGrowthPercent( (UINT32)( pProfile - &gMercProfiles[ 0 ] ) );
	if ( ubPercent >= 100 )
		return( usUsual );

	// the level's subpoints are counted in an INT16 (sExpLevelGain): stay below its top
	const UINT32 uiNeeded = ( (UINT32)usUsual * 100 + ubPercent / 2 ) / ubPercent;
	return( (UINT16)__max( (UINT32)usUsual, __min( uiNeeded, 32000u ) ) );
}
