#ifndef VR_SAVE_GAME_H
#define VR_SAVE_GAME_H

// Vengeance: Reloaded save game versioning.
//
// 1.13 owns SAVE_GAME_VERSION (Ja2/GameVersion.h) and raises it whenever it changes
// the save layout. V:R must not touch that number, or every merge from 1.13 would
// collide with it. V:R therefore keeps a counter of its own, stored in the last byte
// of the save header's filler (SAVED_GAME_HEADER::ubVRSaveGameVersion). 1.13 zeroes
// the filler, so a save written by a plain 1.13 executable reads as version 0.
//
// To change the save layout for V:R:
//   1. add an entry to the list below, above VR_SAVE_VERSION_COUNT;
//   2. where the data is loaded, branch on gubVRLoadingSaveGameVersion so that saves
//      from before the change still load.
// Saving always writes the newest layout.
//
// Sector temp files are always written in the newest layout, like 1.13's own. The
// loader therefore switches gubVRLoadingSaveGameVersion to the newest version while
// it reads them, exactly as it does with guiCurrentSaveGameVersion.

#include "types.h"

enum VRSaveGameVersion : UINT8
{
	VR_SAVE_PLAIN_113 = 0,	// written by 1.13 without V:R code
	VR_SAVE_FACTS_700,		// 1: NUM_FACTS raised from 500 to 700 (Strategic/Quests.h)
	VR_SAVE_PROFILEID_16BIT,	// 2: profile numbers are two bytes (Vengeance/VRProfileID.h); changes most saved structures
	VR_SAVE_1000_PROFILES,		// 3: NUM_PROFILES raised from 255 to 1000, which resizes every per-profile table in the save;
								//    opinion tables are saved without their empty rows (Vengeance/VRProfileOpinions.h)
	VR_SAVE_WIDE_BUDDY_LISTS,	// 4: buddy and hated lists of a profile hold ProfileID, not bytes (Vengeance/VRProfileLists.h)
	VR_SAVE_PROFILES_EVERYWHERE,	// 5: rebel command mission events give the agent's profile 11 bits (Strategic/Rebel Command.cpp);
								//    more saved values that carry a profile number became ProfileID
	VR_SAVE_GAME_OPTIONS,			// 6: V:R's own game options (Die Hard mode) are saved as a block at the end (Vengeance/VRGameOptions.h)
	VR_SAVE_WIDE_PROFILE_TABLES,	// 7: a profile has an opinion of every profile (NUMBER_OF_OPINIONS), one hidden name per profile,
									//    and a two-byte face number
	VR_SAVE_OWN_SIDE_SIGHTING_LISTS,	// 8: the sighting lists of civilian groups with a side of their own follow V:R's game
									//    options at the end (Vengeance/VRSightingLists.h)
	VR_SAVE_DRUG_DISABILITY_LISTS,		// 9: the disabilities from drugs that a soldier has beside 1.13's one follow the sighting
										//    lists (Vengeance/VRDrugs.h)
	VR_SAVE_WAITING_DRUG_EFFECTS,		// 10: the drug effects that have not started yet follow those (Vengeance/VRDrugs.h)
	VR_SAVE_MILITIA_COMMAND,			// 11: the orders militia groups are under and the refusals that still hold follow those
										//     (Vengeance/VRMilitiaCommand.h)
	VR_SAVE_MILITIA_COMMANDERS,			// 12: the mercs who command the militia, and how, follow those (Vengeance/VRMilitiaCommander.h)
	VR_SAVE_VEHICLE_GROUPS,				// 13: the table of the vehicles' travel groups is saved with its length, and the player may own
										//     more vehicles, which moves every soldier slot behind the player's team
										//     (Vengeance/VRVehicleList.h)
	VR_SAVE_PLAYER_VEHICLES_32,			// 14: nothing new in the file, but the player may own 32 vehicles instead of the 20 of version 13,
										//     and the soldier slots behind the player's team moved again

	VR_SAVE_VERSION_COUNT
};

#define VR_SAVE_GAME_VERSION	((UINT8)(VR_SAVE_VERSION_COUNT - 1))

// Oldest save this executable still loads. Two-byte profile numbers changed the layout of
// some thirty saved structures, and the higher profile limit resized every per-profile
// table. Converting all of that was not worth it: no V:R game had been released on this
// code base yet. So plain 1.13 saves and V:R saves older than this are refused. Raise
// this only when a change again cannot be converted.
//
// Raised again with VR_SAVE_VEHICLE_GROUPS: more vehicles for the player are more soldier
// slots at the end of the player's team, so every soldier of the enemy, the creatures, the
// militia and the civilians got another number, and everything saved that names a soldier
// by number would point at the wrong one. And once more with VR_SAVE_PLAYER_VEHICLES_32,
// when the number of the player's vehicles went from a provisional 20 to 32.
#define VR_SAVE_OLDEST_LOADABLE	VR_SAVE_PLAYER_VEHICLES_32

// How many quest facts a plain 1.13 save holds.
#define VR_NUM_FACTS_PLAIN_113	500

// V:R version of the save game that is being loaded. Equals VR_SAVE_GAME_VERSION
// whenever no load is in progress.
extern UINT8 gubVRLoadingSaveGameVersion;

// FALSE if the save was written by a newer V:R than this executable, or is older than
// VR_SAVE_OLDEST_LOADABLE (which includes every save written by plain 1.13).
BOOLEAN VRCanLoadSaveGameVersion( UINT8 ubVRSaveGameVersion );

// Whether a save can be loaded, and if not, why not. Asked by LoadSavedGame, and by the
// load screen before it starts a load, so that the player is told why instead of
// getting the general load error. The header must have been read through
// VRReadOldSaveHeader (VROldSave.h).
enum VRSaveRefusal
{
	VR_SAVE_LOADABLE,
	VR_SAVE_REFUSED_OLD_VR_NOT_YET,		// old V:R (2014), while VR_OLD_VR_SAVES_LOADABLE is FALSE
	VR_SAVE_REFUSED_PLAIN_113,			// V:R save version 0 but not old V:R's 1.13 version
	VR_SAVE_REFUSED_PORT_VERSION,		// a V:R save version of the port older than VR_SAVE_OLDEST_LOADABLE
	VR_SAVE_REFUSED_NEWER				// a V:R save version newer than this executable's
};

// TRUE since the old save resolver reads everything an old V:R save holds (docs/old-saves.md,
// stage 2); FALSE refuses them again, with the message that they cannot be loaded yet.
#define VR_OLD_VR_SAVES_LOADABLE	TRUE

VRSaveRefusal VRWhyCannotLoad( UINT32 uiSavedGameVersion, UINT8 ubVRSaveGameVersion );

// The message the load screen shows for a refusal; NULL for VR_SAVE_LOADABLE.
const CHAR16* VRSaveRefusalText( VRSaveRefusal eRefusal );

// The load screen, before it starts loading slot bSaveGameID: if the save cannot be
// loaded, shows why and returns TRUE (SaveLoadGameNumber, Ja2/SaveLoadScreen.cpp).
BOOLEAN VRRefuseLoadOnSaveLoadScreen( INT32 bSaveGameID );

// The load screen, when a load failed: its general error text, or V:R's when the save was an old
// V:R save that could not be read to its end.
STR16 VRLoadErrorText( STR16 szGeneralError );

// Number of quest facts stored in the save game that is being loaded.
UINT32 VRNumFactsInLoadingSaveGame( void );

// V:R's own data, written after everything 1.13 saves (Ja2/SaveLoadGame.cpp): the game
// options (VRGameOptions.h), then the sighting lists of the civilian sides
// (VRSightingLists.h), then the lists of drug disabilities and the drug effects
// that have not started yet (VRDrugs.h), then the militia's orders and refusals
// (VRMilitiaCommand.h), then the mercs who command the militia (VRMilitiaCommander.h).
// A new block goes at the end, with a new save version.
BOOLEAN VRSaveOwnBlocks( HWFILE hFile );
BOOLEAN VRLoadOwnBlocks( CHAR8** ppBuffer );

#endif
