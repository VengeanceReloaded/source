#include "VRGameOptions.h"
#include "VRText.h"
#include "VRTraits.h"
#include "VRExtendedPanels.h"
#include "BufferMan.h"
#include "GameSettings.h"
#include "email.h"
#include "message.h"
#include "Font Control.h"
#include <string.h>
#include "INIReader.h"

VR_GAME_OPTIONS gVRGameOptions;

static_assert( sizeof( VR_GAME_OPTIONS ) == 32, "the saved block of V:R game options changed size; that needs a V:R save version" );

void VRResetGameOptions( void )
{
	memset( &gVRGameOptions, 0, sizeof( gVRGameOptions ) );
}

BOOLEAN VRSaveGameOptions( HWFILE hFile )
{
	UINT32 uiNumBytesWritten = 0;

	if ( !FileWrite( hFile, &gVRGameOptions, sizeof( gVRGameOptions ), &uiNumBytesWritten ) )
		return( FALSE );

	return( uiNumBytesWritten == sizeof( gVRGameOptions ) );
}

BOOLEAN VRLoadGameOptions( CHAR8** ppBuffer )
{
	return( LoadDataFromBuffer( &gVRGameOptions, *ppBuffer, sizeof( gVRGameOptions ), "V:R game options" ) );
}

INT32 VRStartingCash( INT32 iStartingCashOfDifficulty )
{
	if ( gVRGameOptions.fDieHardMode )
		return( gGameExternalOptions.iIMPProfileCost );

	return( iStartingCashOfDifficulty );
}

BOOLEAN VRBookmarkAIMAtStart( void )
{
	return( !gVRGameOptions.fDieHardMode );
}

BOOLEAN VRBlocksEmail( INT32 iMessageOffset )
{
	return( gVRGameOptions.fDieHardMode && iMessageOffset == MERC_INTRO );
}

void VRDisplayGameSettings( void )
{
	if ( gVRGameOptions.fDieHardMode )
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, L"%s", VRText( VR_TEXT_DIE_HARD_TITLE ) );
}

VR_EXTERNAL_OPTIONS gVRExternalOptions = { 0 };

void VRLoadExternalOptions( void )
{
	CIniReader iniReader( "Ja2_Options.ini" );

	gVRExternalOptions.ubWeeklyLeaksCheckHour = (UINT8)iniReader.ReadInteger( "Strategic Progress Settings", "WEEKLY_LEAKS_CHECK_HOUR", 0, 0, 23 );
	gVRExternalOptions.ubWeeklyLeaksFrequency = (UINT8)iniReader.ReadInteger( "Strategic Progress Settings", "WEEKLY_LEAKS_FREQUENCY", 3, 0, 100 );
	gVRExternalOptions.ubWeeklyLeaksMaximumProgress = (UINT8)iniReader.ReadInteger( "Strategic Progress Settings", "WEEKLY_LEAKS_MAXIMUM_PROGRESS", 85, 0, 100 );
	gVRExternalOptions.ubMineNoForemanPenalty = (UINT8)iniReader.ReadInteger( "Financial Settings", "MINE_NO_FOREMAN_PENALTY", 50, 0, 100 );
	gVRExternalOptions.fSandbagFillingNeedsShovel = iniReader.ReadBoolean( "Tactical Fortification Settings", "SANDBAG_FILLING_NEEDS_SHOVEL", TRUE );

	// the sections of V:R's traits in Skills_Settings.ini
	VRLoadSkillSettings();

	// Extended_Panels.INI
	VRLoadExtendedPanels();
}
