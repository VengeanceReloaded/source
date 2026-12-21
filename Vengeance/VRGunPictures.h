#ifndef VR_GUN_PICTURES_H
#define VR_GUN_PICTURES_H

// Gun pictures that show attachments, in the item description box and the zoomed sector inventory
// (EXTENDED_ITEM_IMAGES).
//
// A gun with ExtImages\<gun>_base.sti (item numbers) is drawn in layers, all centred on one point: the
// base, then a picture for each kind of part attached. Base, the first that exists:
// _base_<stock>_<adapter>, _base_stock_<stock>, _base_<adapter>_adapter, _base_stock_adapter,
// _base_<stock>, _base_stock, _base_<adapter>, _base_adapter, _base.
// Then sling, ironsight, scope, sight, grip, laser; one of muzzle part (<gun>_<part>, else _silencer if
// it cuts noise by more than 20 %, else _sup if it hides the flash, drawn 50 pixels to the left, else
// _muzzle), extender or rgl; then bayonet, ub, bipod, internal, external, feeder.
// Of two parts of one kind the later one counts.

#include "types.h"
#include <string>
#include <vector>

class OBJECTTYPE;

// TRUE: drawn from layers, so no plain picture and no shadow.
BOOLEAN VRHasGunPicture( OBJECTTYPE* pObject );
// FALSE, and nothing drawn, if the item has no such picture.
BOOLEAN VRDrawGunPicture( UINT32 uiBuffer, OBJECTTYPE* pObject, INT16 sCenterX, INT16 sCenterY );

// For tests: the files that would be drawn, base first.
void VRGunPictureLayers( OBJECTTYPE* pObject, std::vector<std::string>& files );

// Test step "gunpicture".
typedef void ( *VRGunPictureLog )( const char* format, ... );
void VRGunPictureTest( const char* szLine, VRGunPictureLog Log );

#endif
