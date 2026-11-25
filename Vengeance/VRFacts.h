#ifndef VR_FACTS_H
#define VR_FACTS_H

// Facts of V:R's own that are worked out when a script asks for them and belong to
// no single quest: who is talking to a character, who stands near him, and one
// about Gordon.
//
//   510  the one talking to the character is Ivan, or Ivan is near him
//   511  the merc in the conversation is on the character's list of buddies
//   512  ... and a buddy of the character's stands within ten tiles of him
//   513  ... and that buddy is the first on his list
//   514  ... the second on his list
//   515  as 510, for V:R's Iggy
//   517  Gordon is dead
//
// Iggy's script uses 510: with Ivan talking to him he can be talked round and
// hired, without Ivan he turns on the squad. Larissa's script uses 517. No script
// of V:R's uses the others today.
//
// Copied from the old executable as they were. One thing in it looks unintended:
// "near" in 510 and 515 asks for Ivan (or Iggy) within ten tiles of the one talking
// and on his list of sighted opponents. That list never holds a member of one's
// own team, so for a hired Ivan "near" does not count: he has to do the talking.

#include "types.h"

// CheckFact (through VRStory.h); ubProfileID is the character the fact is asked for.
void VRFactsUpdateComputedFact( UINT16 usFact, ProfileID ubProfileID );

#endif
