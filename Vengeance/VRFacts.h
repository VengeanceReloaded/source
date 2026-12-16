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
//   624  as 510, for Igor or Ilya
//   625  510 or 624: Ivan, Igor or Ilya
//   631  as 510, for Bull
//   632  as 510, for Bull or Buzz
//
// Iggy's script uses 510: with Ivan talking to him he can be talked round and
// hired, without Ivan he turns on the squad. Larissa's script uses 517. No script
// of V:R's uses the others today. 624 and 625 are new with Iggy's meeting of
// 28 November 2026 (VRIggy.h): Igor and Ilya, the other two Dolviches, count like
// Ivan there, and Iggy has a line for meeting one of them without Ivan. 631 and
// 632 are Bubba's (VRBubba.h, 16 December 2026): Bull, his buddy in 1.13, and Buzz,
// whom he learns to like, can talk him down at any score, and he greets each of
// them with a line of his own.
//
// Copied from the old executable, with one correction. "Near" in 510 and 515 asks
// for Ivan (or Iggy) within ten tiles of the one talking and in his sight. The old
// executable took "in his sight" from the list of sighted opponents, which never
// holds a member of one's own team, so a hired Ivan standing next to the merc who
// did the talking did not count. Within one team it is now a clear line of sight.

#include "types.h"

// CheckFact (through VRStory.h); ubProfileID is the character the fact is asked for.
void VRFactsUpdateComputedFact( UINT16 usFact, ProfileID ubProfileID );

// The rule behind 510 and 515: the one who started the conversation is this
// character, or has him near and in sight. Here for the test driver, which asks it
// of other characters than Ivan and Iggy.
BOOLEAN VRTalkerIsOrHasNear( ProfileID profile );

#endif
