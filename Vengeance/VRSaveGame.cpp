#include "VRSaveGame.h"
#include "VRGameOptions.h"
#include "VRSightingLists.h"
#include "VRDrugs.h"
#include "VRMilitiaCommand.h"
#include "VRMilitiaCommander.h"
#include "VROldSave.h"
#include "VRText.h"
#include "SaveLoadScreen.h"
#include "MessageBoxScreen.h"
#include "screenids.h"
#include "Quests.h"
#include "SaveLoadGame.h"
#include <cstddef>

// V:R saves are read from this byte. If a merge from 1.13 adds header fields, keep the header at 1324
// bytes and V:R's byte at 1321.
static_assert( offsetof( SAVED_GAME_HEADER, ubVRSaveGameVersion ) == 1321, "V:R's save version moved inside the save header" );
static_assert( sizeof( SAVED_GAME_HEADER ) == 1324, "the save header changed size" );

UINT8 gubVRLoadingSaveGameVersion = VR_SAVE_GAME_VERSION;

BOOLEAN VRCanLoadSaveGameVersion( UINT8 ubVRSaveGameVersion )
{
	return( ubVRSaveGameVersion >= VR_SAVE_OLDEST_LOADABLE && ubVRSaveGameVersion <= VR_SAVE_GAME_VERSION );
}

VRSaveRefusal VRWhyCannotLoad( UINT32 uiSavedGameVersion, UINT8 ubVRSaveGameVersion )
{
	if ( ubVRSaveGameVersion > VR_SAVE_GAME_VERSION )
		return( VR_SAVE_REFUSED_NEWER );

	if ( ubVRSaveGameVersion == VR_SAVE_PLAIN_113 )
	{
		if ( uiSavedGameVersion != VR_OLD_VR_SAVE_GAME_VERSION )
			return( VR_SAVE_REFUSED_PLAIN_113 );

		return( VR_OLD_VR_SAVES_LOADABLE ? VR_SAVE_LOADABLE : VR_SAVE_REFUSED_OLD_VR_NOT_YET );
	}

	if ( !VRCanLoadSaveGameVersion( ubVRSaveGameVersion ) )
		return( VR_SAVE_REFUSED_PORT_VERSION );

	return( VR_SAVE_LOADABLE );
}

const CHAR16* VRSaveRefusalText( VRSaveRefusal eRefusal )
{
	switch ( eRefusal )
	{
		case VR_SAVE_REFUSED_OLD_VR_NOT_YET:	return( VRText( VR_TEXT_SAVE_OLD_VR_NOT_YET ) );
		case VR_SAVE_REFUSED_PLAIN_113:			return( VRText( VR_TEXT_SAVE_PLAIN_113 ) );
		case VR_SAVE_REFUSED_PORT_VERSION:		return( VRText( VR_TEXT_SAVE_PORT_VERSION ) );
		case VR_SAVE_REFUSED_NEWER:				return( VRText( VR_TEXT_SAVE_NEWER ) );
		default:								return( NULL );
	}
}

// Ja2/SaveLoadScreen.cpp
extern BOOLEAN LoadSavedGameHeader( INT32 bEntry, SAVED_GAME_HEADER *pSaveGameHeader );
extern void RedrawSaveLoadScreenAfterMessageBox( UINT8 bExitValue );

BOOLEAN VRRefuseLoadOnSaveLoadScreen( INT32 bSaveGameID )
{
	SAVED_GAME_HEADER header;
	if ( !LoadSavedGameHeader( bSaveGameID, &header ) )
		return( FALSE );

	const CHAR16* pText = VRSaveRefusalText( VRWhyCannotLoad( header.uiSavedGameVersion, header.ubVRSaveGameVersion ) );
	if ( !pText )
		return( FALSE );

	DoSaveLoadMessageBox( MSG_BOX_BASIC_STYLE, (STR16)pText, SAVE_LOAD_SCREEN, MSG_BOX_FLAG_OK, RedrawSaveLoadScreenAfterMessageBox );
	return( TRUE );
}

STR16 VRLoadErrorText( STR16 szGeneralError )
{
	// the load of an old save failed midway
	if ( VRLoadingOldSave() || VROldSaveWasUnreadable() )
	{
		VREndOldSaveLoad();
		return( (STR16)VRText( VR_TEXT_SAVE_OLD_VR_UNREADABLE ) );
	}
	return( szGeneralError );
}

BOOLEAN VRSaveOwnBlocks( HWFILE hFile )
{
	return( VRSaveGameOptions( hFile ) && VRSaveSightingLists( hFile ) && VRSaveDrugLists( hFile ) && VRSaveWaitingDrugEffects( hFile )
		&& VRSaveMilitiaCommand( hFile ) && VRSaveMilitiaCommanders( hFile ) );
}

BOOLEAN VRLoadOwnBlocks( CHAR8** ppBuffer )
{
	// old V:R saves have none of these blocks: the options came earlier, the rest starts empty
	if ( VRLoadingOldSave() && !VROldSaveReadToItsEnd( ppBuffer ) )
		return( FALSE );
	return( ( VRLoadingOldSave() || VRLoadGameOptions( ppBuffer ) ) && VRLoadSightingLists( ppBuffer ) && VRLoadDrugLists( ppBuffer ) && VRLoadWaitingDrugEffects( ppBuffer )
		&& VRLoadMilitiaCommand( ppBuffer ) && VRLoadMilitiaCommanders( ppBuffer ) );
}

UINT32 VRNumFactsInLoadingSaveGame( void )
{
	if ( VRLoadingOldSave() )	// old V:R had 700 facts
		return( NUM_FACTS );

	if ( gubVRLoadingSaveGameVersion < VR_SAVE_FACTS_700 )
		return( VR_NUM_FACTS_PLAIN_113 );

	return( NUM_FACTS );
}
