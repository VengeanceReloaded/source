#ifndef VR_INTERFACE_H
#define VR_INTERFACE_H

// V:R's own pictures and texts in places where 1.13's code expects its own.
//
// - The pre-battle panel: V:R ships its own PREBATTLEPANEL.STI, on which 1.13's beige
//   and yellow texts are hard to read. Its buttons, headers and lists are white and its
//   three counts red, as in old V:R (48adfc4).
// - A vehicle's picture in the old inventory: V:R has its own for the Humvee and the
//   ice cream truck (Interface\INVENTORY_FIGURE_Vehicle_HUMVEE.STI and _H, and
//   _ICECREAMTRUCK); the El Dorado's and the jeep's are looked for under _ELDORADO and
//   _JEEP. A vehicle without its own picture shows 1.13's one for all vehicles, as do
//   all of them in 1.13. Old V:R meant to do this (1b7b36e), but a stray semicolon
//   made it load the common picture every time.

#include "types.h"

class SOLDIERTYPE;

// InitPreBattleInterface, RenderPBHeader and RenderPreBattleInterface (Strategic/PreBattle
// Interface.cpp): the colour of a text 1.13 draws in ubUsual (FONT_BEIGE, FONT_YELLOW).
UINT8 VRPreBattleColour( UINT8 ubUsual );
// The colour of the panel's three counts (enemies, mercs, militia).
UINT8 VRPreBattleCountColour( void );

// InitInvSlotInterface and ShutdownInvSlotInterface (Tactical/Interface Items.cpp), where
// 1.13 loads and frees the common vehicle picture.
void VRLoadVehicleInventoryPictures( void );
void VRDeleteVehicleInventoryPictures( void );
// RenderInvBodyPanel: draws the vehicle's own picture (bSubImageIndex as 1.13's) and
// says TRUE, or FALSE if it has none.
BOOLEAN VRDrawVehicleInventoryPicture( SOLDIERTYPE* pSoldier, INT8 bSubImageIndex, INT16 sX, INT16 sY );

#endif
