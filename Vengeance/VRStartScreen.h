#ifndef VR_START_SCREEN_H
#define VR_START_SCREEN_H

// V:R's controls on the "Initial Game Settings" screen (Ja2/GameInitOptionsScreen.cpp).
// There are three, in the free slots at the bottom of the second and third columns:
// Die Hard mode, an Off / On selector under "Available Arsenal", with a question
// before such a game starts; and "Max IMP Characters", a number from 1 to the
// I.M.P. slots of the profile data, under the Bobby Ray selectors, with "I.M.P.
// Price", Constant / Incremental, in the row below it. The screen calls
// these functions at the matching points of its own life cycle; everything else
// about the controls lives here.

#include "types.h"

// Once, when the screen is initialised: the defaults come from ja2_sp.ini like the
// screen's own defaults (keys DIE_HARD, MAX_IMP_CHARACTERS and
// DYNAMIC_IMP_PROFILE_COST in "JA2 Singleplayer Initial Settings"; without the keys
// Die Hard is off, the cap is every I.M.P. slot and the price is constant).
void VRStartScreenInit( void );

// When the screen is entered and left (also when the player visits the 1.13
// Features screen and comes back). sX, sY: where a selector of that screen goes,
// for Die Hard; sMaxIMPX: the column of the I.M.P. selectors, the cap in the same
// row and the price one row down.
void VRStartScreenEnter( INT16 sX, INT16 sY, INT16 sMaxIMPX );
void VRStartScreenExit( void );

// While the screen draws itself.
void VRStartScreenRestoreBackground( void );
void VRStartScreenRender( void );

// The player has pressed the screen's start button. TRUE if V:R asks something first
// (Die Hard mode is confirmed, like 1.13's Iron Man modes); the screen then waits, and
// VRStartScreenHandle carries on with the screen's own questions after a "yes".
// The ENTER key starts the game without any question, as it does in 1.13.
BOOLEAN VRStartScreenAsksBeforeStart( void );

// Every frame of the screen.
void VRStartScreenHandle( void );

// When the player starts the game: copies the choices into gVRGameOptions.
void VRStartScreenApply( void );

#endif
