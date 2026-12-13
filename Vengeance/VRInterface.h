#ifndef VR_INTERFACE_H
#define VR_INTERFACE_H

// V:R's own pictures and texts in places where 1.13's code expects its own.
//
// - The pre-battle panel: V:R ships its own PREBATTLEPANEL.STI, on which 1.13's beige
//   and yellow texts are hard to read. Its buttons, headers and lists are white and its
//   three counts red, as in old V:R (48adfc4).

#include "types.h"

// InitPreBattleInterface, RenderPBHeader and RenderPreBattleInterface (Strategic/PreBattle
// Interface.cpp): the colour of a text 1.13 draws in ubUsual (FONT_BEIGE, FONT_YELLOW).
UINT8 VRPreBattleColour( UINT8 ubUsual );
// The colour of the panel's three counts (enemies, mercs, militia).
UINT8 VRPreBattleCountColour( void );

#endif
