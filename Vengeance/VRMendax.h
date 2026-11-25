#ifndef VR_MENDAX_H
#define VR_MENDAX_H

// Mendax and Weekly Leaks.
//
// "Paul" in H2 (profile 612) is Mendax, the man behind the news site Weekly Leaks.
// The player can find him out in two ways: by threatening him in conversation, or by
// attacking him. Either way he drops the false name, pleads, and the game asks:
// "Spare Mendax?"
//
//   Yes: he thanks the player, walks off and leaves the country for good. From then
//        on Weekly Leaks mails the player its issues, ten in all, as the campaign
//        progresses, and tips about where the conman Dwight was seen (VRConman.cpp).
//   No:  he fights. His head is worth a bounty, like a terrorist's
//        (VRSpecialEnemies.h).
//
// How it runs, with the numbers from VRStoryNumbers.h:
//   - his script: record 4 (threatened by someone he respects) or the attack below
//     start record 6, which reveals his name and plays record 7: three lines, fact
//     608 "recognised", action 807;
//   - action 807 asks the question; "yes" plays record 8 (fact 609, he walks to his
//     exit, action 808), "no" record 10 (combat);
//   - action 808 sets fact 590 "spared" and takes him out of the game;
//   - once an hour, at the hour WEEKLY_LEAKS_CHECK_HOUR, on every
//     WEEKLY_LEAKS_FREQUENCY-th day, the next issue goes out if the player's
//     progress has reached its share of WEEKLY_LEAKS_MAXIMUM_PROGRESS: a tenth for
//     the first issue, all of it for the tenth. A frequency of 0 sends every issue
//     that is due at once. Facts 591 to 600 remember which issues went out.
//
// Changed from the old executable: with a frequency of 0 its loop over the issues
// never ended, and the game hung at the next full hour.

#include "types.h"

class SOLDIERTYPE;

// Actions 807 and 808. TRUE if the action was one of them.
BOOLEAN VRMendaxDoAction( ProfileID ubTargetNPC, UINT16 usActionCode );

// The player's merc has attacked this character. TRUE if it was Mendax before he was
// found out: he pleads instead of turning hostile.
BOOLEAN VRMendaxAttacked( SOLDIERTYPE* pTarget );

// IsMercADealer (Tactical/Arms Dealer Init.cpp). In 1.13 Manny only takes over the bar
// when the barman before him is dead: the terrorist whose slot Mendax had in the old
// V:R. Mendax never tended the bar there, and the old executable let Manny sell from
// the start. TRUE for Manny.
BOOLEAN VRIsDealerFromStart( ProfileID profile );

// Once an hour: the next issue of Weekly Leaks, if one is due.
void VRMendaxHourlyUpdate( void );

#endif
