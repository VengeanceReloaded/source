#ifndef VR_ARTILLERY_H
#define VR_ARTILLERY_H

// Allied artillery in V:R's endgame: MLRS on N15 and N16 (fact 601, Tyra's authorisation), SCUDs on H14
// and I14 (fact 602, merging items 3037 and 3041). While the player fights there, every team's turn
// orders a strike: timed shells at the north entry point, which then hit fixed target tiles.
// From 1.13's radio operator strike, without caller, radio and signal shell.

#include "types.h"

// TRUE if the action is 800 (history line 200, unused) or 801 (sets fact 601).
BOOLEAN VRArtilleryDoAction( ProfileID ubTargetNPC, UINT16 usActionCode );

// Items.cpp: a merge has made this item.
void VRArtilleryItemMerged( UINT16 usResultingItem );

void VRArtilleryTeamTurnBegins( UINT8 ubTeam );

// Explosion Control.cpp: timed shells went off here. TRUE if they were the allied artillery's (no owner)
// and have been fired; 1.13 must not fire them again.
BOOLEAN VRAlliedArtilleryFires( UINT16 usShellItem, BOOLEAN fHasOwner, INT32 sFromGridNo );

// For tests: totals since the game was started.
void VRArtilleryCounts( UINT32* puiStrikesOrdered, UINT32* puiShellsFired );

#endif
