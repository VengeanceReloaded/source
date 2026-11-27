#ifndef VR_ITEMS_H
#define VR_ITEMS_H

// Item rules of V:R's own.
//
// Phosphorus. An explosive marked <PhosphorusGrenade>1</PhosphorusGrenade> in
// Items.xml burns through armour: its blast wounds a person for twice the amount,
// and armour takes nothing off. Whoever it kills while standing or crouching dies
// burning (if "blood and gore" is on). Tanks and robots are hit like by any other
// blast. In V:R's item list these are the M34 grenade and the Molotov.
//
// The old executable marked such items with a bit of the numeric <ItemFlag>
// (0x20000000). 1.13 reads no numeric item flag any more and uses that bit for
// something else, so the mark is a tag of its own here, kept in V:R's table.
//
// Not carried over (Andrzej, 27 November 2026): the old executable's power pack,
// the battery a radio set needed to work (ItemFlag 0x08000000, V:R's "Radio
// battery"). That was 1.13's own rule of the time, and 1.13 has dropped it: a radio
// set works without one.
//
// Different from the old executable: a tank or robot destroyed by such a grenade
// does not get the burning death either; the old code spared them the damage rule
// only.

#include "types.h"

class SOLDIERTYPE;

// --- reading Items.xml (Utils/XML_Items.cpp) -------------------------------------------

// TRUE if this is one of V:R's own item tags.
BOOLEAN VRIsItemTag( const CHAR8* szName );

// The value of one of V:R's tags has been read for the item being read. FALSE if the
// tag is not V:R's.
BOOLEAN VRReadItemTag( const CHAR8* szName, const CHAR8* szValue );

// The item being read is complete: V:R's values are filed under its number. A file
// that only translates names, or an entry that is not an item, leaves them alone.
void VRItemRead( UINT32 uiItem, BOOLEAN fKeepValues );

// --- the rule -----------------------------------------------------------------------------

BOOLEAN VRIsPhosphorus( UINT16 usItem );

// For a test: mark an item, or take the mark off.
void VRSetPhosphorus( UINT16 usItem, BOOLEAN fPhosphorus );

// DamageSoldierFromBlast (TileEngine/Explosion Control.cpp): the wound a blast of
// sWoundAmt gives this soldier; sUsual is what 1.13 has worked out with his armour.
INT16 VRBlastWound( SOLDIERTYPE* pSoldier, UINT16 usItem, INT16 sWoundAmt, INT16 sUsual );

// SoldierGotHitExplosion (Tactical/Soldier Control.cpp), with "blood and gore" on:
// TRUE if the soldier has been killed by phosphorus and now dies burning.
BOOLEAN VRDiesBurning( SOLDIERTYPE* pSoldier, UINT16 usItem );

#endif
