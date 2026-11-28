#include "VRTalkValues.h"
#include "Soldier Profile.h"
#include <string.h>
#include <stdlib.h>

#define VR_TALK_VALS	4		// friendly, direct, threaten, recruit
#define VR_TALK_MODS	12		// three first approaches by four values

#define VR_HAS_VALS		0x01
#define VR_HAS_MODS		0x02

// What MercProfiles.xml states, per profile, until a new game applies it.
static UINT8 gubStated[ NUM_PROFILES ];
static UINT8 gubVals[ NUM_PROFILES ][ VR_TALK_VALS ];
static UINT8 gubMods[ NUM_PROFILES ][ VR_TALK_MODS ];

// The profile whose tags are being read.
static UINT8 gubPendingStated = 0;
static UINT8 gubPendingVals[ VR_TALK_VALS ];
static UINT8 gubPendingMods[ VR_TALK_MODS ];

BOOLEAN VRIsTalkValuesTag( const char* szName )
{
	return( strcmp( szName, "ubApproachVal" ) == 0 || strcmp( szName, "ubApproachMod" ) == 0 );
}

// Numbers separated by blanks; TRUE if there were exactly as many as asked for.
static BOOLEAN ReadNumbers( const char* szText, UINT8* pubNumbers, UINT32 uiCount )
{
	const char* szAt = szText;

	for ( UINT32 uiLoop = 0; uiLoop < uiCount; ++uiLoop )
	{
		char* szEnd = NULL;
		const unsigned long ulValue = strtoul( szAt, &szEnd, 10 );

		if ( szEnd == szAt )
			return( FALSE );
		pubNumbers[ uiLoop ] = (UINT8)( ulValue > 255 ? 255 : ulValue );
		szAt = szEnd;
	}

	while ( *szAt == ' ' || *szAt == '\t' || *szAt == '\r' || *szAt == '\n' )
		++szAt;

	return( *szAt == '\0' );
}

BOOLEAN VRReadTalkValuesTag( const char* szName, const char* szText )
{
	if ( strcmp( szName, "ubApproachVal" ) == 0 )
	{
		if ( ReadNumbers( szText, gubPendingVals, VR_TALK_VALS ) )
			gubPendingStated |= VR_HAS_VALS;
		return( TRUE );
	}
	if ( strcmp( szName, "ubApproachMod" ) == 0 )
	{
		if ( ReadNumbers( szText, gubPendingMods, VR_TALK_MODS ) )
			gubPendingStated |= VR_HAS_MODS;
		return( TRUE );
	}

	return( FALSE );
}

void VRTalkValuesEndOfProfile( UINT32 uiProfile, BOOLEAN fTextOnly )
{
	// a pass that only reads a language's names leaves the numbers alone
	if ( !fTextOnly && uiProfile < NUM_PROFILES )
	{
		gubStated[ uiProfile ] = gubPendingStated;
		memcpy( gubVals[ uiProfile ], gubPendingVals, sizeof( gubPendingVals ) );
		memcpy( gubMods[ uiProfile ], gubPendingMods, sizeof( gubPendingMods ) );
	}

	gubPendingStated = 0;
}

void VRApplyTalkValues( UINT32 uiProfile )
{
	if ( uiProfile >= NUM_PROFILES )
		return;

	MERCPROFILESTRUCT* pProfile = &gMercProfiles[ uiProfile ];

	if ( gubStated[ uiProfile ] & VR_HAS_VALS )
	{
		for ( UINT32 uiVal = 0; uiVal < VR_TALK_VALS; ++uiVal )
			pProfile->ubApproachVal[ uiVal ] = gubVals[ uiProfile ][ uiVal ];
	}
	if ( gubStated[ uiProfile ] & VR_HAS_MODS )
	{
		for ( UINT32 uiFirst = 0; uiFirst < 3; ++uiFirst )
		{
			for ( UINT32 uiVal = 0; uiVal < VR_TALK_VALS; ++uiVal )
				pProfile->ubApproachMod[ uiFirst ][ uiVal ] = gubMods[ uiProfile ][ uiFirst * VR_TALK_VALS + uiVal ];
		}
	}
}

void VRWriteTalkValues( HWFILE hFile, UINT32 uiProfile )
{
	if ( uiProfile >= NUM_PROFILES )
		return;

	const MERCPROFILESTRUCT* pProfile = &gMercProfiles[ uiProfile ];

	FilePrintf( hFile, "\t\t<ubApproachVal>%d %d %d %d</ubApproachVal>\r\n",
		pProfile->ubApproachVal[0], pProfile->ubApproachVal[1], pProfile->ubApproachVal[2], pProfile->ubApproachVal[3] );
	FilePrintf( hFile, "\t\t<ubApproachMod>%d %d %d %d  %d %d %d %d  %d %d %d %d</ubApproachMod>\r\n",
		pProfile->ubApproachMod[0][0], pProfile->ubApproachMod[0][1], pProfile->ubApproachMod[0][2], pProfile->ubApproachMod[0][3],
		pProfile->ubApproachMod[1][0], pProfile->ubApproachMod[1][1], pProfile->ubApproachMod[1][2], pProfile->ubApproachMod[1][3],
		pProfile->ubApproachMod[2][0], pProfile->ubApproachMod[2][1], pProfile->ubApproachMod[2][2], pProfile->ubApproachMod[2][3] );
}
