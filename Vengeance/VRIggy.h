#ifndef VR_IGGY_H
#define VR_IGGY_H

// The meeting with Iggy (profile 68). He walks up and grants one conversation.
//
// - He is kept off 1.13's hostile-or-say-quote list while the meeting can still happen.
// - Recruit leads to 1.13's hire prompt; he joins for free. If the team is full he waits.
// - Closed without a hire, his record 0 (apology) turns him hostile; with Ivan, Igor or Ilya there he
//   waits instead. Threaten ends it at once.
// - A talk broken off by a fight does not count.
//
// Overhead.lua sets fact 626 when he has walked up; 068.npc has the lines.
// Fact 627, the meeting: 0 not held, 1 talking, 2 told to end it, 3 he waits, 4 over.

// 1.13's own rules for profile 68 (moved at 70% progress, joins the army if unpaid) are Ilya's in V:R
// (VRRoles). The disguise as a soldier stays Iggy's.

#include "types.h"

class SOLDIERTYPE;

// Every tactical tick.
void VRIggyCheckMeeting( void );

// A hunter has walked up to a merc: TRUE if it is Iggy and he talks, so keep him off 1.13's list.
// Second: the player addresses a neutral character.
BOOLEAN VRIggyWalksUpToTalk( SOLDIERTYPE* pSoldier );
BOOLEAN VRIggyTalksWhenAddressed( SOLDIERTYPE* pSoldier );

// The player closes a talk panel. TRUE: keep it open, he has a last word and closes it himself.
BOOLEAN VRIggyTalkEndsWithAWord( SOLDIERTYPE* pNPC );

// No on the hire prompt. TRUE: it is Iggy with a Dolvich there, and he waits.
BOOLEAN VRIggyDeclinedHireWaits( ProfileID ubProfile );

// NPC actions 833 and 834
BOOLEAN VRIggyDoAction( ProfileID ubTargetNPC, UINT16 usActionCode );

#endif
