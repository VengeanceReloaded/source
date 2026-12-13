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
// - An item's description is cut to the lines its box has, the last one ending in "...",
//   as in old V:R (0438aff): V:R's descriptions are longer than the boxes of some of
//   1.13's layouts. The lines per layout are old V:R's: on the map screen 9 with the
//   enhanced description box and 6 without; in the tactical screen 9 with the new
//   inventory, and with the old one 3 for a gun (its pros and cons come below) and 5
//   for anything else. A description that fits is drawn as 1.13 draws it.
// - The laptop's frame: V:R's is LAPTOP\LAPTOP3.png (1920x1080, in Data-UI), drawn in the
//   middle of the screen and cut to it, as in old V:R (df35856). Without it, 1.13's
//   laptop3.sti at its place.

#include "types.h"

class OBJECTTYPE;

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

// RenderItemDescriptionBox (Tactical/Interface Items.cpp): draws the description as
// 1.13's DisplayWrappedString does, cut to the lines of the layout.
UINT16 VRDisplayItemDescription( UINT16 usPosX, UINT16 usPosY, UINT16 usWidth, UINT8 ubGap, INT32 iFont, UINT8 ubColor, STR16 pString, UINT8 ubBackGroundColor, BOOLEAN fDirty, UINT32 uiFlags, OBJECTTYPE* pObject );
// The lines a description has in this layout, and the lines it would need at this
// width, for a test.
UINT16 VRItemDescriptionLines( OBJECTTYPE* pObject );
UINT16 VRWrappedLineCount( UINT16 usWidth, INT32 iFont, STR16 pString );

// EnterLaptop (Laptop/laptop.cpp): the file of the laptop's frame.
STR VRLaptopFrameFile( void );
// RenderLapTopImage: draws a frame of V:R's in the middle of the screen and says TRUE,
// or FALSE for 1.13's picture, which 1.13 draws at its place.
BOOLEAN VRDrawLaptopFrame( UINT32 uiLaptopObject );

#endif
