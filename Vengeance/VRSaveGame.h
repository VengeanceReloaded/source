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

	VR_SAVE_VERSION_COUNT
};

#define VR_SAVE_GAME_VERSION	((UINT8)(VR_SAVE_VERSION_COUNT - 1))

// How many quest facts a plain 1.13 save holds.
#define VR_NUM_FACTS_PLAIN_113	500

// V:R version of the save game that is being loaded. Equals VR_SAVE_GAME_VERSION
// whenever no load is in progress.
extern UINT8 gubVRLoadingSaveGameVersion;

// FALSE if the save was written by a newer V:R than this executable.
BOOLEAN VRCanLoadSaveGameVersion( UINT8 ubVRSaveGameVersion );

// Number of quest facts stored in the save game that is being loaded.
UINT32 VRNumFactsInLoadingSaveGame( void );

#endif
