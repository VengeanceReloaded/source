#ifndef VR_GUN_PICTURES_H
#define VR_GUN_PICTURES_H

// Gun pictures that show their attachments, as in old V:R (its EXTENDED_ITEM_IMAGES, sevenfm's
// "extended item images" in old V:R's own Tactical/Interface Items.cpp; Andrzej, 20 December 2026,
// "All as recommended": bring it back).
//
// Where: the two places old V:R drew them, the big item picture in the item description box and the
// zoomed sector inventory on the map screen. Everywhere else (inventory slots, shops, the cursor, the
// laptop) the game draws 1.13's plain picture, as old V:R did; the pictures are big-item size.
//
// What: a gun with a picture ExtImages\<gun>_base.sti is drawn from layers instead of its plain
// picture: first the base, then one picture for each kind of part attached, each centred on the same
// point. Old V:R's names and order, item numbers as they are in the game's Items.xml:
//
//   base       <gun>_base_<stock>_<adapter>, _base_stock_<stock>, _base_<adapter>_adapter,
//              _base_stock_adapter (stock and magazine adapter both on); _base_<stock>, _base_stock
//              (a stock); _base_<adapter>, _base_adapter (an adapter); _base. The first file that
//              exists is the base. No base: the plain picture, nothing else.
//   then, each when a part of that kind is on (the item number first, then the kind's name):
//              sling, ironsight, scope, sight, grip (foregrip), laser;
//              a muzzle part: <gun>_<part>, else _silencer (noise cut by more than 20 %), else _sup
//              (hides the muzzle flash; drawn 50 pixels to the left), else _muzzle;
//              or else an extender (_extender), or else a rifle grenade device (_rgl);
//              bayonet, ub (underbarrel), bipod, internal, external, feeder.
//
// A part's kind is its attachment class; a part of several classes counts as the first of: scope,
// sight, ironsight, underbarrel, bipod, foregrip, laser, muzzle, extender, rifle grenade, bayonet, stock,
// magazine adapter, sling, internal, external, feeder. Of two parts of one kind the later one counts.
//
// V:R's pictures are in Data-AIMv53\ExtImages (72 files for nine guns). The key EXTENDED_ITEM_IMAGES in
// [Extended Options] of Ja2_Options.ini switches it off (V:R: TRUE, also when the key is missing).
//
// Differences from old V:R: the pictures are loaded once and kept, not read from disk at every
// redraw; a missing file is looked for once. Items without such a picture keep 1.13's drop shadow (old
// V:R left the shadow off for every item while the key was on; a gun drawn from layers still has none).
// Old V:R's name for the rifle grenade layer was misspelt ("%_rgl") and never found; here it is
// <gun>_rgl.sti (V:R has no such picture).

#include "types.h"
#include <string>
#include <vector>

class OBJECTTYPE;

// MAPINVRenderItem and RenderItemDescriptionBox (Tactical/Interface Items.cpp).
// TRUE: the gun is drawn from layers here (so no plain picture and no shadow).
BOOLEAN VRHasGunPicture( OBJECTTYPE* pObject );
// Draws the layers centred on (sCenterX, sCenterY) into uiBuffer and says TRUE, or draws nothing and
// says FALSE when the item has no such picture.
BOOLEAN VRDrawGunPicture( UINT32 uiBuffer, OBJECTTYPE* pObject, INT16 sCenterX, INT16 sCenterY );

// The files that would be drawn for this object, base first; empty when none. For the test step.
void VRGunPictureLayers( OBJECTTYPE* pObject, std::vector<std::string>& files );

// The test step "gunpicture" (VRTest.h).
typedef void ( *VRGunPictureLog )( const char* format, ... );
void VRGunPictureTest( const char* szLine, VRGunPictureLog Log );

#endif
