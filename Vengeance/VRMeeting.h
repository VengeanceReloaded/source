#ifndef VR_MEETING_H
#define VR_MEETING_H

// What V:R's one-talk meetings have in common: Iggy's in Burton (VRIggy.h) and
// Bubba's in Tixa (VRBubba.h). Each of them keeps its own state and its own rules;
// these are the pieces that were the same in both (16 December 2026: the design of
// Bubba's meeting asked to share Iggy's code rather than copy it, where that is clean).

#include "types.h"

class SOLDIERTYPE;

// The character while his meeting can still happen: in the sector, on his feet, a
// civilian who has not turned on the player and is not about to (attacked, he is on
// 1.13's hostile-or-say-quote list, which then has the word). NULL otherwise.
SOLDIERTYPE* VRMeetingNeutral( ProfileID profile );

// Something is being said or about to be, a talk panel or a message box is open, or a
// talk waits for someone to finish speaking before it opens: a meeting waits for all of
// that to be over before it acts (1.13's own hostile-or-say-quote list waits for the
// same). Seen on 28 November 2026: the player addressed Iggy while a merc was speaking,
// and the wait was taken for the talk's end.
BOOLEAN VRMeetingMustWait( void );

// V:R's copy of what 1.13 does with a character on its hostile-or-say-quote list who
// has nothing left to say (CheckHostileOrSayQuoteList, Tactical/opplist.cpp): he turns
// hostile, takes his civilian group with him if it was about to turn, and the fight
// begins.
void VRMeetingTurnHostile( SOLDIERTYPE* pSoldier );

// One who cannot stand the character says so, if he is on the team and near: he did the
// talking, or the one who did has him within ten tiles and in sight (the rule of fact
// 510, VRFacts). The line is the one 1.13 gives the place the character has on his list
// of the hated (1.13's own rule for a hated merc in the same sector), or his "learned to
// hate" line. A line without text is not said (Tactical/Dialogue Control.cpp GetDialogue).
void VRMateSpeaksOfHated( ProfileID ubMate, ProfileID ubHated );

#endif
