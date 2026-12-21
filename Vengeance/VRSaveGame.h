#ifndef VR_SAVE_GAME_H
#define VR_SAVE_GAME_H

// V:R's own save version, in the last byte of the save header's filler (0 in plain 1.13 saves), so
// 1.13's SAVE_GAME_VERSION stays untouched.
// To change the layout: add an entry above VR_SAVE_VERSION_COUNT and branch on
// gubVRLoadingSaveGameVersion when loading. Saves and sector temp files are always written in the newest
// layout; the loader switches to the newest version while it reads temp files.

#include "types.h"

enum VRSaveGameVersion : UINT8
{
	VR_SAVE_PLAIN_113 = 0,	// written by 1.13 without V:R code
	VR_SAVE_FACTS_700,		// 1: NUM_FACTS 500 to 700
	VR_SAVE_PROFILEID_16BIT,	// 2: profile numbers two bytes (VRProfileID.h)
	VR_SAVE_1000_PROFILES,		// 3: NUM_PROFILES 255 to 1000; opinion tables without empty rows (VRProfileOpinions.h)
	VR_SAVE_WIDE_BUDDY_LISTS,	// 4: buddy and hated lists hold ProfileID (VRProfileLists.h)
	VR_SAVE_PROFILES_EVERYWHERE,	// 5: rebel command events give the agent's profile 11 bits; more values became ProfileID
	VR_SAVE_GAME_OPTIONS,			// 6: V:R's game options, a block at the end (VRGameOptions.h)
	VR_SAVE_WIDE_PROFILE_TABLES,	// 7: opinions and hidden names for every profile, two-byte face number
	VR_SAVE_OWN_SIDE_SIGHTING_LISTS,	// 8: sighting lists of civilian sides (VRSightingLists.h)
	VR_SAVE_DRUG_DISABILITY_LISTS,		// 9: extra disabilities from drugs (VRDrugs.h)
	VR_SAVE_WAITING_DRUG_EFFECTS,		// 10: drug effects not started yet (VRDrugs.h)
	VR_SAVE_MILITIA_COMMAND,			// 11: militia orders and refusals (VRMilitiaCommand.h)
	VR_SAVE_MILITIA_COMMANDERS,			// 12: mercs who command the militia (VRMilitiaCommander.h)
	VR_SAVE_VEHICLE_GROUPS,				// 13: vehicle group table with its length; 20 player vehicles, which moves later soldier slots (VRVehicleList.h)
	VR_SAVE_PLAYER_VEHICLES_32,			// 14: 32 player vehicles; same layout, soldier slots moved again

	VR_SAVE_VERSION_COUNT
};

#define VR_SAVE_GAME_VERSION	((UINT8)(VR_SAVE_VERSION_COUNT - 1))

// Older V:R saves and plain 1.13 saves are refused: profile numbers changed most structures, and more
// player vehicles moved every other team's soldier slots. Raise only when a change cannot be converted.
#define VR_SAVE_OLDEST_LOADABLE	VR_SAVE_PLAYER_VEHICLES_32

#define VR_NUM_FACTS_PLAIN_113	500

// V:R version of the save being loaded; VR_SAVE_GAME_VERSION when none is.
extern UINT8 gubVRLoadingSaveGameVersion;

// FALSE if newer than this executable or older than VR_SAVE_OLDEST_LOADABLE.
BOOLEAN VRCanLoadSaveGameVersion( UINT8 ubVRSaveGameVersion );

// Why a save cannot be loaded. The header must have come through VRReadOldSaveHeader (VROldSave.h).
enum VRSaveRefusal
{
	VR_SAVE_LOADABLE,
	VR_SAVE_REFUSED_OLD_VR_NOT_YET,		// old V:R, while VR_OLD_VR_SAVES_LOADABLE is FALSE
	VR_SAVE_REFUSED_PLAIN_113,			// V:R version 0 and not old V:R's 1.13 version
	VR_SAVE_REFUSED_PORT_VERSION,
	VR_SAVE_REFUSED_NEWER
};

// FALSE refuses old V:R's saves with a message.
#define VR_OLD_VR_SAVES_LOADABLE	TRUE

VRSaveRefusal VRWhyCannotLoad( UINT32 uiSavedGameVersion, UINT8 ubVRSaveGameVersion );

const CHAR16* VRSaveRefusalText( VRSaveRefusal eRefusal );

// TRUE if slot bSaveGameID cannot be loaded; shows why.
BOOLEAN VRRefuseLoadOnSaveLoadScreen( INT32 bSaveGameID );

// V:R's text if an old V:R save could not be read to its end, else the general error.
STR16 VRLoadErrorText( STR16 szGeneralError );

UINT32 VRNumFactsInLoadingSaveGame( void );

// V:R's blocks, after everything 1.13 saves. A new one goes at the end, with a new save version.
BOOLEAN VRSaveOwnBlocks( HWFILE hFile );
BOOLEAN VRLoadOwnBlocks( CHAR8** ppBuffer );

#endif
