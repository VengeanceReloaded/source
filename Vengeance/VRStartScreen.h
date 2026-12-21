#ifndef VR_START_SCREEN_H
#define VR_START_SCREEN_H

// V:R's controls on the "Initial Game Settings" screen (Ja2/GameInitOptionsScreen.cpp):
// Die Hard mode, "Max IMP Characters" and "I.M.P. Price". The screen calls these functions.

#include "types.h"

// Defaults from ja2_sp.ini: DIE_HARD (off), MAX_IMP_CHARACTERS (all slots),
// DYNAMIC_IMP_PROFILE_COST (constant).
void VRStartScreenInit( void );

// Also run around a visit to the Features screen. sX, sY: place of the Die Hard selector;
// sMaxIMPX: column of the I.M.P. selectors.
void VRStartScreenEnter( INT16 sX, INT16 sY, INT16 sMaxIMPX );
void VRStartScreenExit( void );

void VRStartScreenRestoreBackground( void );
void VRStartScreenRender( void );

// TRUE: V:R asks to confirm Die Hard first; VRStartScreenHandle goes on after a "yes".
// ENTER starts without any question, as in 1.13.
BOOLEAN VRStartScreenAsksBeforeStart( void );

// every frame
void VRStartScreenHandle( void );

// copies the choices into gVRGameOptions
void VRStartScreenApply( void );

#endif
