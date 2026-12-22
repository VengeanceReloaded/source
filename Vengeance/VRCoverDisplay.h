#ifndef VR_COVER_DISPLAY_H
#define VR_COVER_DISPLAY_H

// Old V:R's additions to 1.13's cover display (Delete: enemy view, End: merc view):
// - enemy view with the mouse over a seen, conscious enemy: only his view of the merc;
// - merc view with the mouse over a seen, conscious enemy: sight against him (his camouflage, stealth,
//   gear) on each tile; otherwise against the target's stance (COVER_SYSTEM_STANCE_EFFECTIVENESS;
//   0 in V:R's ini, so no change then);
// - merc view with Shift held: the merc's sight from the cursor tile, in every direction;
// - sight against a target never drops below 1 tile while the merc sees at all.
// Unlike old V:R, merc view counts only an enemy under the mouse, not a merc or civilian.

#include "types.h"

class SOLDIERTYPE;

// CalculateCoverFromEnemies: TRUE to leave this opponent out.
BOOLEAN VRCoverSkipOpponent( SOLDIERTYPE* pSoldier, SOLDIERTYPE* pOpponent );
// CalculateCoverFromSoldier (merc view). TRUE if done here.
BOOLEAN VRCoverFromSoldier( SOLDIERTYPE* pFromSoldier, INT32 sTargetGridNo, BOOLEAN fRoof, INT8& bOverlayType, SOLDIERTYPE* pToSoldier );

// For the test steps: a tile that counts as the cursor tile with Shift held; NOWHERE: off.
void VRCoverTestSpot( INT32 sGridNo );

#endif
