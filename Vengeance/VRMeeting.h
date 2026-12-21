#ifndef VR_MEETING_H
#define VR_MEETING_H

// Shared by the one-talk meetings of Iggy (VRIggy.h) and Bubba (VRBubba.h); each keeps its own state
// and rules.

#include "types.h"

class SOLDIERTYPE;

// The character while his meeting can still happen: here, on his feet, neutral and not on 1.13's
// hostile-or-say-quote list. Else NULL.
SOLDIERTYPE* VRMeetingNeutral( ProfileID profile );

// Something is being said, a panel or message box is open, or a talk waits for someone to finish
// speaking (not to be taken for the talk's end).
BOOLEAN VRMeetingMustWait( void );

// As CheckHostileOrSayQuoteList for one with nothing left to say: his group joins if it was about to
// turn, and the fight begins.
void VRMeetingTurnHostile( SOLDIERTYPE* pSoldier );

// If ubMate is on the team and near (as fact 510): 1.13's line for the hated one's place on his list, or
// "learned to hate". A line without text is not said.
void VRMateSpeaksOfHated( ProfileID ubMate, ProfileID ubHated );

#endif
