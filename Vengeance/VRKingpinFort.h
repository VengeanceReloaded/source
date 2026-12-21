#ifndef VR_KINGPIN_FORT_H
#define VR_KINGPIN_FORT_H

// Kingpin's fort in O9, with a civilian group of its own. Every room (any tile with a room number) is
// off limits, by the rules of 1.13's brothel: a merc seen inside, unless disguised, or seen forcing a
// door there, disguised or not, or a wall brought down, turns them hostile. So does a stray shot that
// hits one of them.

#include "types.h"

class SOLDIERTYPE;

// pSeen has just come into sight.
void VRFortManSeesPlayer( SOLDIERTYPE* pViewer, SOLDIERTYPE* pSeen );

// Forcing, picking or blowing a lock.
void VRFortDoorForced( SOLDIERTYPE* pSoldier );

void VRFortWallDestroyed( INT32 sGridNo );

// TRUE if a stray shot counts as an attack, however friendly the group.
BOOLEAN VRIsTouchyCivGroup( UINT8 ubCivilianGroup );

#endif
