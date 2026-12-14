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

// --- a gun's last round ---------------------------------------------------------------------
//
// A gun's last round has a sound of its own where the data has one: the gun's shot sound
// (sSound, or silencedSound when it is silenced) with " LAST" before the extension, e.g.
// Sounds\Weapons\Extra\30-06 GARAND LAST.ogg for the Garand's clip flying out. The file is
// played instead of the shot when it exists; a gun without one sounds as before. Old V:R's
// rule (4163f03, 0a22e6e, abe40bb); Andrzej, 14 December 2026: "Can we introduce the
// " last" suffix concept outside of NWSS? I think it would be easier to handle this via sfx
// existing or not, then adding hardcoded hooks for specific items. In fact, most weapon
// might sound different on the last shot." Single shots of 1.13's classic weapon sounds;
// with NWSS on, 1.13's own empty.ogg per calibre applies instead.

// PlayWeaponSound (Tactical/Weapons.cpp): plays the last-round file of this shot sound
// (an index into the sound table) if usShotsLeft is 1 and the file exists, and says TRUE;
// FALSE for 1.13's shot sound.
BOOLEAN VRPlayLastShotSound( SOLDIERTYPE* pSoldier, UINT32 uiShotSound, INT8 bVolume, UINT16 usShotsLeft );
// The last-round file of a shot sound, "" if the sound has no extension (for a test).
void VRLastShotSoundFile( UINT32 uiShotSound, CHAR8* szOut, size_t uiSize );

#endif
