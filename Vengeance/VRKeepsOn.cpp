#include "VRKeepsOn.h"
#include "Soldier Profile.h"
#include "Soldier Control.h"
#include "Dialogue Control.h"
#include "Item Types.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <map>

#define VR_KEEPS_ON_MAX	4

struct VRKeepsOnRow
{
	UINT16	usItem[ VR_KEEPS_ON_MAX ];
	UINT16	usAccepts[ VR_KEEPS_ON_MAX ];
	UINT8	ubSlot[ VR_KEEPS_ON_MAX ];
	UINT8	ubItems, ubAccepts, ubSlots;
	UINT16	usQuote;

	VRKeepsOnRow() { memset( this, 0, sizeof( *this ) ); }
};

// The rows MercProfiles.xml states, by profile.
static std::map<UINT32, VRKeepsOnRow> gVRKeepsOn;

// The profile whose tags are being read.
static VRKeepsOnRow gPending;
static BOOLEAN gfPending = FALSE;

BOOLEAN VRIsKeepsOnTag( const char* szName )
{
	return( strcmp( szName, "VRKeepsOnSlot" ) == 0 || strcmp( szName, "VRKeepsOnItem" ) == 0 ||
			strcmp( szName, "VRKeepsOnAccepts" ) == 0 || strcmp( szName, "VRKeepsOnQuote" ) == 0 );
}

BOOLEAN VRReadKeepsOnTag( const char* szName, const char* szText )
{
	if ( !VRIsKeepsOnTag( szName ) )
		return( FALSE );

	const unsigned long ulValue = strtoul( szText, NULL, 10 );

	if ( strcmp( szName, "VRKeepsOnSlot" ) == 0 )
	{
		if ( ulValue < NUM_INV_SLOTS && gPending.ubSlots < VR_KEEPS_ON_MAX )
			gPending.ubSlot[ gPending.ubSlots++ ] = (UINT8)ulValue;
		gfPending = TRUE;
	}
	else if ( strcmp( szName, "VRKeepsOnItem" ) == 0 )
	{
		if ( ulValue > 0 && ulValue < 65535 && gPending.ubItems < VR_KEEPS_ON_MAX )
			gPending.usItem[ gPending.ubItems++ ] = (UINT16)ulValue;
		gfPending = TRUE;
	}
	else if ( strcmp( szName, "VRKeepsOnAccepts" ) == 0 )
	{
		if ( ulValue > 0 && ulValue < 65535 && gPending.ubAccepts < VR_KEEPS_ON_MAX )
			gPending.usAccepts[ gPending.ubAccepts++ ] = (UINT16)ulValue;
	}
	else
	{
		gPending.usQuote = (UINT16)ulValue;
	}
	return( TRUE );
}

void VRKeepsOnEndOfProfile( UINT32 uiProfile, BOOLEAN fTextOnly )
{
	// a pass that only reads a language's names leaves the table alone
	if ( !fTextOnly && uiProfile < NUM_PROFILES )
	{
		if ( gfPending )
			gVRKeepsOn[ uiProfile ] = gPending;
		else
			gVRKeepsOn.erase( uiProfile );
	}

	gPending = VRKeepsOnRow();
	gfPending = FALSE;
}

void VRWriteKeepsOn( HWFILE hFile, UINT32 uiProfile )
{
	std::map<UINT32, VRKeepsOnRow>::const_iterator it = gVRKeepsOn.find( uiProfile );
	if ( it == gVRKeepsOn.end() )
		return;

	const VRKeepsOnRow& row = it->second;
	for ( UINT8 i = 0; i < row.ubSlots; ++i )
		FilePrintf( hFile, "\t\t<VRKeepsOnSlot>%d</VRKeepsOnSlot>\r\n", (INT32)row.ubSlot[ i ] );
	for ( UINT8 i = 0; i < row.ubItems; ++i )
		FilePrintf( hFile, "\t\t<VRKeepsOnItem>%d</VRKeepsOnItem>\r\n", (INT32)row.usItem[ i ] );
	for ( UINT8 i = 0; i < row.ubAccepts; ++i )
		FilePrintf( hFile, "\t\t<VRKeepsOnAccepts>%d</VRKeepsOnAccepts>\r\n", (INT32)row.usAccepts[ i ] );
	FilePrintf( hFile, "\t\t<VRKeepsOnQuote>%d</VRKeepsOnQuote>\r\n", (INT32)row.usQuote );
}

static BOOLEAN Listed( const UINT16* pList, UINT8 ubCount, UINT16 usItem )
{
	for ( UINT8 i = 0; i < ubCount; ++i )
		if ( pList[ i ] == usItem )
			return( TRUE );
	return( FALSE );
}

BOOLEAN VRKeepsOnRefuses( SOLDIERTYPE* pSoldier, UINT32 uiHandPos, UINT16 usReplaceItem )
{
	if ( !pSoldier || uiHandPos >= NUM_INV_SLOTS )
		return( FALSE );

	std::map<UINT32, VRKeepsOnRow>::const_iterator it = gVRKeepsOn.find( pSoldier->ubProfile );
	if ( it == gVRKeepsOn.end() )
		return( FALSE );

	const VRKeepsOnRow& row = it->second;

	if ( row.ubSlots )
	{
		BOOLEAN fHisSlot = FALSE;
		for ( UINT8 i = 0; i < row.ubSlots; ++i )
			if ( row.ubSlot[ i ] == uiHandPos )
				fHisSlot = TRUE;
		if ( !fHisSlot )
			return( FALSE );
	}

	const UINT16 usWorn = pSoldier->inv[ uiHandPos ].usItem;
	if ( usWorn == NOTHING )
		return( FALSE );
	if ( row.ubItems && !Listed( row.usItem, row.ubItems, usWorn ) )
		return( FALSE );

	if ( usReplaceItem != NOTHING &&
		 ( Listed( row.usAccepts, row.ubAccepts, usReplaceItem ) || Listed( row.usItem, row.ubItems, usReplaceItem ) ) )
		return( FALSE );

	return( TRUE );
}

BOOLEAN VRKeepsOn( SOLDIERTYPE* pSoldier, UINT32 uiHandPos, UINT16 usReplaceItem )
{
	if ( !VRKeepsOnRefuses( pSoldier, uiHandPos, usReplaceItem ) )
		return( FALSE );

	TacticalCharacterDialogue( pSoldier, gVRKeepsOn[ pSoldier->ubProfile ].usQuote );
	return( TRUE );
}

void VRKeepsOnDescribe( UINT32 uiProfile, char* szOut, size_t uiSize )
{
	std::map<UINT32, VRKeepsOnRow>::const_iterator it = gVRKeepsOn.find( uiProfile );
	if ( it == gVRKeepsOn.end() )
	{
		_snprintf_s( szOut, uiSize, _TRUNCATE, "-" );
		return;
	}

	const VRKeepsOnRow& row = it->second;
	_snprintf_s( szOut, uiSize, _TRUNCATE, "slots=%d,%d,%d,%d items=%d,%d,%d,%d accepts=%d,%d,%d,%d quote=%d",
		row.ubSlots > 0 ? row.ubSlot[ 0 ] : -1, row.ubSlots > 1 ? row.ubSlot[ 1 ] : -1, row.ubSlots > 2 ? row.ubSlot[ 2 ] : -1, row.ubSlots > 3 ? row.ubSlot[ 3 ] : -1,
		row.ubItems > 0 ? row.usItem[ 0 ] : -1, row.ubItems > 1 ? row.usItem[ 1 ] : -1, row.ubItems > 2 ? row.usItem[ 2 ] : -1, row.ubItems > 3 ? row.usItem[ 3 ] : -1,
		row.ubAccepts > 0 ? row.usAccepts[ 0 ] : -1, row.ubAccepts > 1 ? row.usAccepts[ 1 ] : -1, row.ubAccepts > 2 ? row.usAccepts[ 2 ] : -1, row.ubAccepts > 3 ? row.usAccepts[ 3 ] : -1,
		(int)row.usQuote );
}
