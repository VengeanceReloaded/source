#ifndef VR_KINGPIN_FORT_H
#define VR_KINGPIN_FORT_H

// Kingpin's fort.
//
// In V:R Kingpin has a second set of men, in a fort in sector O9, with a civilian
// group of their own (VR_KINGPIN_FORT_GROUP). They leave a visitor alone in the
// open, but every room of the fort is off limits, as the guard room of the brothel
// is to Kingpin's men in 1.13. The rules are those of the brothel, for the fort:
//
//   - A man of the fort who catches sight of a merc inside a room turns hostile,
//     and the fight starts. A merc in disguise passes.
//   - A merc who forces or picks a door while standing in a room, with a man of
//     the fort looking at him, has the same effect, disguised or not.
//   - A wall of a room brought down turns the whole group hostile.
//   - A stray shot that hits one of them while they are still friendly counts as
//     an attack, as it does for Kingpin's other men and for the Hicks family.
//
// A room is any tile of the sector that has a room number.

#include "types.h"

class SOLDIERTYPE;

// A soldier has caught sight of a member of the player's team he did not see a
// moment ago (through VRSoldierFirstSeesPlayerSide, VRStory.h).
void VRFortManSeesPlayer( SOLDIERTYPE* pViewer, SOLDIERTYPE* pSeen );

// ProcessImplicationsOfPCMessingWithDoor (Tactical/Handle Doors.cpp): a merc is
// forcing, picking or blowing a lock.
void VRFortDoorForced( SOLDIERTYPE* pSoldier );

// ExplosiveDamageStructureAtGridNo (TileEngine/Explosion Control.cpp): a wall on
// this tile has been destroyed.
void VRFortWallDestroyed( INT32 sGridNo );

// Tactical/LOS.cpp: TRUE if a member of this group takes a stray shot from a merc
// as an attack, however friendly the group was.
BOOLEAN VRIsTouchyCivGroup( UINT8 ubCivilianGroup );

#endif
