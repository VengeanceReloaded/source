#include "VRPortedTest.h"
#include "VRKeepsOn.h"
#include "Soldier Profile.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "Item Types.h"
#include "Items.h"
#include <string>
#include <vector>
#include <sstream>
#include <stdlib.h>
#include <string.h>

static std::vector<std::string> Words( const char* szLine )
{
	std::vector<std::string> words;
	std::istringstream in( szLine ? szLine : "" );
	std::string word;
	while ( in >> word )
		words.push_back( word );
	return( words );
}

static int Number( const std::vector<std::string>& words, size_t i, int iDefault = 0 )
{
	return( i < words.size() ? atoi( words[ i ].c_str() ) : iDefault );
}

// keepson <profile> [<slot> <replacement item>]: the table's row, and whether the soldier with that profile in
// the sector refuses to have the item in the slot taken off (replacement 0) or swapped
static void KeepsOn( const std::vector<std::string>& words, VRPortedLog Log )
{
	const int iProfile = Number( words, 1, -1 );
	if ( iProfile < 0 || iProfile >= NUM_PROFILES )
	{
		Log( "PORTED keepson: no such profile" );
		return;
	}

	char szRow[ 256 ];
	VRKeepsOnDescribe( (UINT32)iProfile, szRow, sizeof( szRow ) );
	Log( "PORTED keepson %d: %s", iProfile, szRow );

	if ( words.size() < 4 )
		return;

	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)iProfile, FALSE );

	// keepson <profile> put <slot> <item>: for the test, the item is created in the slot
	if ( words[2] == "put" )
	{
		const int iPutSlot = Number( words, 3, -1 );
		const int iItem = Number( words, 4 );
		if ( pSoldier && iPutSlot >= 0 && iPutSlot < NUM_INV_SLOTS && iItem > 0 && iItem < MAXITEMS )
		{
			CreateItem( (UINT16)iItem, 100, &pSoldier->inv[ iPutSlot ] );
			Log( "PORTED keepson %d: put %d into slot %d", iProfile, iItem, iPutSlot );
		}
		else
			Log( "PORTED keepson %d: cannot put", iProfile );
		return;
	}
	const int iSlot = Number( words, 2 );
	const int iReplace = Number( words, 3 );
	if ( !pSoldier || iSlot < 0 || iSlot >= NUM_INV_SLOTS )
	{
		Log( "PORTED keepson %d slot %d: no soldier or no such slot", iProfile, iSlot );
		return;
	}

	Log( "PORTED keepson %d slot %d holds %d, replaced by %d: refuses=%d", iProfile, iSlot, (int)pSoldier->inv[ iSlot ].usItem, iReplace,
		 (int)VRKeepsOnRefuses( pSoldier, (UINT32)iSlot, (UINT16)iReplace ) );
}

void VRPortedTest( const char* szLine, VRPortedLog Log )
{
	const std::vector<std::string> words = Words( szLine );
	if ( words.empty() )
	{
		Log( "PORTED: nothing to do" );
		return;
	}

	if ( words[0] == "keepson" )
		KeepsOn( words, Log );
	else
		Log( "PORTED: unknown word %s", words[0].c_str() );
}
