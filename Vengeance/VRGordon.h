#ifndef VR_GORDON_H
#define VR_GORDON_H

// "Calm Down Gordon" (quest 133): only the loyalty loss is code. If Gordon is dead (fact 517), records
// 8 and 9 of the nurse Larissa carry out action 11, which 1.13 has switched off. It costs her town 10
// points, as 1.13 takes for the killed runaway boy.

#include "types.h"

// NPC_ACTION_PENALIZE_TOWN_LOYALTY
void VRGordonPenalizeTownLoyalty( ProfileID ubTargetNPC );

#endif
