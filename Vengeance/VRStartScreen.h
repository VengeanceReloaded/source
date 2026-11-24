#ifndef VR_START_SCREEN_H
#define VR_START_SCREEN_H

// V:R's controls on the "Initial Game Settings" screen (Ja2/GameInitOptionsScreen.cpp).
// So far there is one: Die Hard mode, an Off / On selector in the free slot under
// "Available Arsenal". The screen calls these functions at the matching points of
// its own life cycle; everything else about the control lives here.

#include "types.h"

// Once, when the screen is initialised: the default comes from ja2_sp.ini like the
// screen's own defaults (key DIE_HARD in "JA2 Singleplayer Initial Settings").
void VRStartScreenInit( void );

// When the screen is entered and left (also when the player visits the 1.13
// Features screen and comes back). sX, sY: where a selector of that screen goes.
void VRStartScreenEnter( INT16 sX, INT16 sY );
void VRStartScreenExit( void );

// While the screen draws itself.
void VRStartScreenRestoreBackground( void );
void VRStartScreenRender( void );

// When the player starts the game: copies the choices into gVRGameOptions.
void VRStartScreenApply( void );

#endif
