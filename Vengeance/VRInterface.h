#ifndef VR_INTERFACE_H
#define VR_INTERFACE_H

// V:R's own pictures and texts where 1.13 expects its own: pre-battle panel colours (1.13's are hard to
// read on V:R's panel), vehicle pictures in the old inventory, item descriptions cut to the lines of
// their box, and the laptop's frame (LAPTOP\LAPTOP3.png, centred; else 1.13's).

#include "types.h"

class OBJECTTYPE;

class SOLDIERTYPE;

// Replaces 1.13's FONT_BEIGE or FONT_YELLOW.
UINT8 VRPreBattleColour( UINT8 ubUsual );
// Enemies, mercs, militia.
UINT8 VRPreBattleCountColour( void );

// Where 1.13 loads and frees the common vehicle picture.
void VRLoadVehicleInventoryPictures( void );
void VRDeleteVehicleInventoryPictures( void );
// FALSE if the vehicle has no picture of its own; bSubImageIndex as 1.13's.
BOOLEAN VRDrawVehicleInventoryPicture( SOLDIERTYPE* pSoldier, INT8 bSubImageIndex, INT16 sX, INT16 sY );

// As DisplayWrappedString, cut to the lines of the layout.
UINT16 VRDisplayItemDescription( UINT16 usPosX, UINT16 usPosY, UINT16 usWidth, UINT8 ubGap, INT32 iFont, UINT8 ubColor, STR16 pString, UINT8 ubBackGroundColor, BOOLEAN fDirty, UINT32 uiFlags, OBJECTTYPE* pObject );
// For tests: the lines the layout has, and those needed at this width.
UINT16 VRItemDescriptionLines( OBJECTTYPE* pObject );
UINT16 VRWrappedLineCount( UINT16 usWidth, INT32 iFont, STR16 pString );

STR VRLaptopFrameFile( void );
// FALSE: 1.13 draws its own.
BOOLEAN VRDrawLaptopFrame( UINT32 uiLaptopObject );

#endif
