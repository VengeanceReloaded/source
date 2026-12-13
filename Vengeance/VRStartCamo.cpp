#include "VRStartCamo.h"
#include "Soldier Profile.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "GameSettings.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

enum { VR_CAMO_JUNGLE, VR_CAMO_URBAN, VR_CAMO_DESERT, VR_CAMO_SNOW, VR_CAMO_KINDS };

static const char* gszTags[ VR_CAMO_KINDS ] = { "VRStartCamoJungle", "VRStartCamoUrban", "VRStartCamoDesert", "VRStartCamoSnow" };

// What MercProfiles.xml states, per profile; 0 for none.
static UINT8 gubStartCamo[ NUM_PROFILES ][ VR_CAMO_KINDS ];

// The profile whose tags are being read.
static UINT8 gubPending[ VR_CAMO_KINDS ] = { 0 };

static int TagKind( const char* szName )
{
	for ( int i = 0; i < VR_CAMO_KINDS; ++i )
		if ( strcmp( szName, gszTags[ i ] ) == 0 )
			return( i );
	return( -1 );
}

BOOLEAN VRIsStartCamoTag( const char* szName )
{
	return( TagKind( szName ) >= 0 );
}

BOOLEAN VRReadStartCamoTag( const char* szName, const char* szText )
{
	const int iKind = TagKind( szName );
	if ( iKind < 0 )
		return( FALSE );

	const unsigned long ulValue = strtoul( szText, NULL, 10 );
	gubPending[ iKind ] = (UINT8)__min( ulValue, 100UL );
	return( TRUE );
}

void VRStartCamoEndOfProfile( UINT32 uiProfile, BOOLEAN fTextOnly )
{
	// a pass that only reads a language's names leaves the numbers alone
	if ( !fTextOnly && uiProfile < NUM_PROFILES )
		memcpy( gubStartCamo[ uiProfile ], gubPending, sizeof( gubPending ) );

	memset( gubPending, 0, sizeof( gubPending ) );
}

void VRWriteStartCamo( HWFILE hFile, UINT32 uiProfile )
{
	if ( uiProfile >= NUM_PROFILES )
		return;
	for ( int i = 0; i < VR_CAMO_KINDS; ++i )
		if ( gubStartCamo[ uiProfile ][ i ] )
			FilePrintf( hFile, "\t\t<%s>%d</%s>\r\n", gszTags[ i ], (INT32)gubStartCamo[ uiProfile ][ i ], gszTags[ i ] );
}

void VRStartCamouflage( SOLDIERTYPE* pSoldier )
{
	if ( !pSoldier || !gGameOptions.fNewTraitSystem || pSoldier->bTeam != gbPlayerNum || pSoldier->ubProfile >= NUM_PROFILES )
		return;

	const UINT8* pubCamo = gubStartCamo[ pSoldier->ubProfile ];
	INT32 iLeft = gGameExternalOptions.bCamoKitArea;	// all kinds together, as a kit holds them
	INT8* pbCamo[ VR_CAMO_KINDS ] = { &pSoldier->bCamo, &pSoldier->urbanCamo, &pSoldier->desertCamo, &pSoldier->snowCamo };

	BOOLEAN fAny = FALSE;
	for ( int i = 0; i < VR_CAMO_KINDS; ++i )
		if ( pubCamo[ i ] )
			fAny = TRUE;
	if ( !fAny )
		return;

	for ( int i = 0; i < VR_CAMO_KINDS; ++i )
	{
		const INT32 iCamo = __min( (INT32)pubCamo[ i ], iLeft );
		*pbCamo[ i ] = (INT8)__max( 0, iCamo );
		iLeft -= *pbCamo[ i ];
	}
}

void VRStartCamoDescribe( UINT32 uiProfile, char* szOut, size_t uiSize )
{
	if ( uiProfile >= NUM_PROFILES )
	{
		_snprintf_s( szOut, uiSize, _TRUNCATE, "-" );
		return;
	}
	const UINT8* p = gubStartCamo[ uiProfile ];
	_snprintf_s( szOut, uiSize, _TRUNCATE, "%d %d %d %d", p[0], p[1], p[2], p[3] );
}
