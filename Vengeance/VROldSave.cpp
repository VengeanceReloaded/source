#include "VROldSave.h"
#include "VRSaveGame.h"
#include <cstddef>
#include <cstring>

// The header as old V:R wrote it (source/SaveLoadGame.h:39-77 of the 2014 build). The
// game options inside it are the same 515 bytes as today's GAME_OPTIONS, with a few
// bytes meaning something else (VRFixOldGameOptions).
typedef struct
{
	UINT32			uiSavedGameVersion;
	CHAR8			zGameVersionNumber[ GAME_VERSION_LENGTH ];
	CHAR16			sSavedGameDesc[ SIZE_OF_SAVE_GAME_DESC ];
	UINT32			uiFlags;
	UINT32			uiDay;
	UINT8			ubHour;
	UINT8			ubMin;
	INT16			sSectorX;
	INT16			sSectorY;
	INT8			bSectorZ;
	UINT8			ubNumOfMercsOnPlayersTeam;	// one byte here, two in today's header
	INT32			iCurrentBalance;
	UINT32			uiCurrentScreen;
	BOOLEAN			fAlternateSector;
	BOOLEAN			fWorldLoaded;
	UINT8			ubLoadScreenID;
	GAME_OPTIONS	sInitialGameOptions;
	UINT32			uiRandom;
	UINT8			ubFiller[500];
} VROldSavedGameHeader;

// Checked against the 13 real old saves (docs/old-saves/layout-1-header-to-soldiers.md, section 1).
static_assert( sizeof( GAME_OPTIONS ) == 515, "GAME_OPTIONS changed size; the old header no longer matches" );
static_assert( offsetof( VROldSavedGameHeader, ubNumOfMercsOnPlayersTeam ) == 291, "old save header layout" );
static_assert( offsetof( VROldSavedGameHeader, iCurrentBalance ) == 292, "old save header layout" );
static_assert( offsetof( VROldSavedGameHeader, sInitialGameOptions ) == 303, "old save header layout" );
static_assert( offsetof( VROldSavedGameHeader, uiRandom ) == 820, "old save header layout" );
static_assert( sizeof( VROldSavedGameHeader ) == sizeof( SAVED_GAME_HEADER ), "old and new save headers differ in size" );

// Old V:R's GAME_OPTIONS: byte 20 was its Die Hard setting, where 1.13 keeps its iron man
// level today, and bytes 11, 13 and 15 to 19 held settings 1.13 has since moved out of the
// game options (docs/old-saves/layout-1-header-to-soldiers.md, section 2). Returns the old
// Die Hard setting.
static BOOLEAN VRFixOldGameOptions( GAME_OPTIONS* pOptions )
{
	BOOLEAN fDieHard = ( pOptions->ubIronManMode != 0 );

	pOptions->ubIronManMode = 0;
	pOptions->ubFiller1 = 0;
	pOptions->ubFiller2 = 0;
	pOptions->ubFiller3 = 0;
	pOptions->ubFiller4 = 0;
	pOptions->ubFiller5 = 0;
	pOptions->ubFiller6 = 0;
	pOptions->ubFiller7 = 0;

	return( fDieHard );
}

BOOLEAN VRIsOldVRSaveHeader( const SAVED_GAME_HEADER* pHeader )
{
	return( pHeader->uiSavedGameVersion == VR_OLD_VR_SAVE_GAME_VERSION && pHeader->ubVRSaveGameVersion == VR_SAVE_PLAIN_113 );
}

void VRReadOldSaveHeader( SAVED_GAME_HEADER* pHeader )
{
	if ( !VRIsOldVRSaveHeader( pHeader ) )
		return;

	VROldSavedGameHeader old;
	memcpy( &old, pHeader, sizeof( old ) );

	memset( pHeader, 0, sizeof( *pHeader ) );
	pHeader->uiSavedGameVersion = old.uiSavedGameVersion;
	memcpy( pHeader->zGameVersionNumber, old.zGameVersionNumber, sizeof( pHeader->zGameVersionNumber ) );
	memcpy( pHeader->sSavedGameDesc, old.sSavedGameDesc, sizeof( pHeader->sSavedGameDesc ) );
	pHeader->uiFlags = old.uiFlags;
	pHeader->uiDay = old.uiDay;
	pHeader->ubHour = old.ubHour;
	pHeader->ubMin = old.ubMin;
	pHeader->sSectorX = old.sSectorX;
	pHeader->sSectorY = old.sSectorY;
	pHeader->bSectorZ = old.bSectorZ;
	pHeader->ubNumOfMercsOnPlayersTeam = old.ubNumOfMercsOnPlayersTeam;
	pHeader->iCurrentBalance = old.iCurrentBalance;
	pHeader->uiCurrentScreen = old.uiCurrentScreen;
	pHeader->fAlternateSector = old.fAlternateSector;
	pHeader->fWorldLoaded = old.fWorldLoaded;
	pHeader->ubLoadScreenID = old.ubLoadScreenID;
	pHeader->sInitialGameOptions = old.sInitialGameOptions;
	VRFixOldGameOptions( &pHeader->sInitialGameOptions );
	pHeader->uiRandom = old.uiRandom;
	pHeader->ubVRSaveGameVersion = VR_SAVE_PLAIN_113;
}
