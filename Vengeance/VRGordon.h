#ifndef VR_GORDON_H
#define VR_GORDON_H

// Gordon's quest ("Calm Down Gordon", quest 133): what little of it is code.
//
// The quest is in two scripts. The nurse Larissa asks the player to calm Gordon
// down (her record 6 starts the quest). Gordon can be hired; his script then sets
// fact 518, and the nurse's record 7 ends the quest and thanks the player. If
// Gordon dies instead (fact 517, worked out in VRFacts), her records 8 and 9 say
// so, and record 9 ends the quest.
//
// The end changes the loyalty of the nurse's town, which the scripts always asked
// for and which nothing did before 26 November 2026:
//
//   Gordon hired: her record 7 carries out action 10, 1.13's "raise the town's
//     loyalty". That goes to the loyalty script, and V:R's copy of it has her
//     branch: 15 points, what 1.13 gives for the runaway boy brought home.
//
//   Gordon dead: her records 8 and 9 carry out action 11, "lower the town's
//     loyalty", which 1.13 has switched off. It is switched on for V:R's
//     characters, and for her it takes 10 points, what 1.13 takes when the runaway
//     boy is killed.

#include "types.h"

// NPC_ACTION_PENALIZE_TOWN_LOYALTY (through VRStory.h).
void VRGordonPenalizeTownLoyalty( ProfileID ubTargetNPC );

#endif
