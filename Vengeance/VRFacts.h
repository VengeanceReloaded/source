#ifndef VR_FACTS_H
#define VR_FACTS_H

// V:R's facts that are worked out when asked for and belong to no single quest.
//
// 510  the one talking to the character is Ivan, or Ivan is near him
// 511  the merc in the conversation is on the character's buddy list
// 512  ... and a buddy of the character's is within ten tiles of him
// 513  ... and that buddy is the first on his list
// 514  ... the second on his list
// 515  as 510, for V:R's Iggy
// 517  Gordon is dead
// 624  as 510, for Igor or Ilya
// 625  510 or 624: Ivan, Igor or Ilya
// 631  as 510, for Bull
// 632  as 510, for Bull or Buzz
//
// Unlike old V:R, 510 and 515 also count a teammate standing near.

#include "types.h"

// CheckFact; ubProfileID is the character the fact is asked for
void VRFactsUpdateComputedFact( UINT16 usFact, ProfileID ubProfileID );

BOOLEAN VRTalkerIsOrHasNear( ProfileID profile );

#endif
