#include "VRSaveGame.h"
#include "VRGameOptions.h"
#include "VRSightingLists.h"
#include "VRDrugs.h"
#include "VRMilitiaCommand.h"
#include "VRMilitiaCommander.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include <cstddef>

// Existing V:R saves are read from this exact byte. If a merge from 1.13 changes
// the header (it adds new fields in front of the filler and shrinks the filler),
// make sure ubVRSaveGameVersion is still the last byte of what used to be the
// filler: the header must stay 1324 bytes with V:R's byte at offset 1321.
static_assert( offsetof( SAVED_GAME_HEADER, ubVRSaveGameVersion ) == 1321, "V:R's save version moved inside the save header" );
static_assert( sizeof( SAVED_GAME_HEADER ) == 1324, "the save header changed size" );

UINT8 gubVRLoadingSaveGameVersion = VR_SAVE_GAME_VERSION;

BOOLEAN VRCanLoadSaveGameVersion( UINT8 ubVRSaveGameVersion )
{
	return( ubVRSaveGameVersion >= VR_SAVE_OLDEST_LOADABLE && ubVRSaveGameVersion <= VR_SAVE_GAME_VERSION );
}

BOOLEAN VRSaveOwnBlocks( HWFILE hFile )
{
	return( VRSaveGameOptions( hFile ) && VRSaveSightingLists( hFile ) && VRSaveDrugLists( hFile ) && VRSaveWaitingDrugEffects( hFile )
		&& VRSaveMilitiaCommand( hFile ) && VRSaveMilitiaCommanders( hFile ) );
}

BOOLEAN VRLoadOwnBlocks( CHAR8** ppBuffer )
{
	return( VRLoadGameOptions( ppBuffer ) && VRLoadSightingLists( ppBuffer ) && VRLoadDrugLists( ppBuffer ) && VRLoadWaitingDrugEffects( ppBuffer )
		&& VRLoadMilitiaCommand( ppBuffer ) && VRLoadMilitiaCommanders( ppBuffer ) );
}

UINT32 VRNumFactsInLoadingSaveGame( void )
{
	if ( gubVRLoadingSaveGameVersion < VR_SAVE_FACTS_700 )
		return( VR_NUM_FACTS_PLAIN_113 );

	return( NUM_FACTS );
}
