#ifndef VR_ITEMS_H
#define VR_ITEMS_H

// V:R's item rules.
//
// <PhosphorusGrenade>1</PhosphorusGrenade> in Items.xml: the blast wounds a person for twice the amount
// and armour takes nothing off; whoever it kills standing or crouching dies burning. Tanks and robots
// are hit as by any other blast. Old V:R's bit in <ItemFlag> means something else in 1.13.

#include "types.h"

class SOLDIERTYPE;

// Reading Items.xml

BOOLEAN VRIsItemTag( const CHAR8* szName );

// FALSE if the tag is not V:R's.
BOOLEAN VRReadItemTag( const CHAR8* szName, const CHAR8* szValue );

// Files V:R's values under the item's number. fKeepValues: a translation file, or not an item.
void VRItemRead( UINT32 uiItem, BOOLEAN fKeepValues );

// The rule

BOOLEAN VRIsPhosphorus( UINT16 usItem );

// for tests
void VRSetPhosphorus( UINT16 usItem, BOOLEAN fPhosphorus );

// The wound from a blast of sWoundAmt; sUsual is 1.13's, after armour.
INT16 VRBlastWound( SOLDIERTYPE* pSoldier, UINT16 usItem, INT16 sWoundAmt, INT16 sUsual );

// TRUE if phosphorus killed him; asked with "blood and gore" on.
BOOLEAN VRDiesBurning( SOLDIERTYPE* pSoldier, UINT16 usItem );

// A gun's last round
//
// Plays the shot sound's file with " LAST" before the extension, if it exists, instead of the shot.
// Single shots of the classic weapon sounds only; with NWSS on, its empty.ogg per calibre applies.

// TRUE if played; FALSE: 1.13's shot sound. uiShotSound is an index into the sound table.
BOOLEAN VRPlayLastShotSound( SOLDIERTYPE* pSoldier, UINT32 uiShotSound, INT8 bVolume, UINT16 usShotsLeft );
// For tests; "" if the sound has no extension.
void VRLastShotSoundFile( UINT32 uiShotSound, CHAR8* szOut, size_t uiSize );

#endif
