#ifndef VR_IGGY_H
#define VR_IGGY_H

// The meeting with Iggy (profile 68), as Andrzej designed it on 28 November 2026.
//
// Iggy hunts the player (VRSpecialEnemies.h): he walks up to the squad. Before, he
// then declared himself an enemy through 1.13's list for that (a silent talk panel,
// one line, the fight), and only Ivan could talk him round. Now he grants one
// conversation, with any merc. (For two days in November 2026 he also counted as one
// of Kingpin's hitmen; since the 29th he does not.)
//
//   - He opens the talk himself with the merc nearest him, as 1.13's Mike does: an
//     ordinary first conversation, so his script's opening lines are its records
//     for a first talk. A player who talks to him first gets the same conversation.
//     A hunter who has walked up would go on 1.13's hostile-or-say-quote list as
//     its hitmen do; he is kept off it for as long as the meeting can still
//     happen. The panel that shows his answer to an item handed to him is not the
//     meeting.
//   - Recruit leads to 1.13's hire prompt. Yes: he joins for free, and Miguel and
//     Carlos, if near as Ivan must be for fact 510, say their line about him. If the team is full he
//     waits, and can be asked again.
//   - With Ivan, Igor or Ilya there he never ends the talk in a fight himself: a No
//     on the prompt, or the talk closed without a hire, leaves him waiting, and he can
//     be asked again (Andrzej, 28 November 2026, on seeing him shoot Igor after "I
//     happy not to fight you": "No, he waits", and "Dolviches defuse him."). Threaten
//     still ends as his script has it.
//   - When the talk is closed without a hire (Done, or No on the prompt), his script
//     record 0 is triggered: his apology, and with it he turns hostile. Closing with
//     Done keeps the panel open for that line. Nothing is said twice: he is never on
//     1.13's list during the meeting.
//   - A talk that somebody else's fight breaks off does not count (Andrzej, 20 December
//     2026: "same as Bubba"): he is as he was before it, can be addressed, and walks up
//     again once the fight is over. His opening line is not said a second time.
//   - Threaten ends it at once through his script (two lines, then the action below).
//
// What is script and what is code:
//
//   Overhead.lua (the hitmen's rule)   sets fact 626 when he has walked up to a merc
//   068.npc                            every line, the Recruit bar, the hire prompt
//                                      (1.13's action 120), record 0 (refused: apology,
//                                      action 834), record 1 (hired: action 833)
//   this file                          opening the talk, noticing its end, the two
//                                      actions
//
// Facts: 626 he has walked up and wants to talk (set by the script); 627 where the
// meeting stands (0 not held, 1 talking, 2 told to end it, 3 he waits: for room on the
// team, or because a Dolvich was there when the talk ended without a hire; 4 over). 624 and 625 are in VRFacts: Igor or Ilya near, for whom he
// has the line "Dolvich? You are blood of Ivan Dolvich!", and any of the three
// Dolviches near, with whom Recruit hires whatever the talker's score.
//
// Hired, he leaves his civilian group, the Traconian Army (Andrzej, 28 November 2026:
// "Iggy should be removed from civilian faction"). 1.13 lets a hired character keep
// his group, and turns the whole group on the player when a merc attacks him.
//
// If he is attacked before or instead of talking, 1.13's own rules apply: he goes on
// its list, says the line of his "declaration of hostility" record and fights.

// 1.13 has rules of its own for profile 68: at 70% progress it is moved to the sector
// of the settings, and one who leaves the team unpaid goes over to the army. In V:R
// that part is Ilya's (VRRoles). The move would take V:R's Iggy out of Burton, so it
// is switched off (VRPlaysAnotherPart; Andrzej: "In V:R we should remove 70 progress
// gating."); the other cannot happen to a man who works for free. 1.13 also disguises
// a hired profile 68 as a soldier, which suits him and stays.

#include "types.h"

class SOLDIERTYPE;

// Every tactical tick, beside 1.13's check of its hostile-or-say-quote list.
void VRIggyCheckMeeting( void );

// A hunter has walked up to a merc (DecideActionNamedNPC): TRUE if it is Iggy and he
// talks, so that he must not go on 1.13's list. The player addresses a neutral
// character (SOLDIERTYPE::PlayerSoldierStartTalking): if it is Iggy, his meeting has
// begun. (Both through VRSpecialEnemies.h.)
BOOLEAN VRIggyWalksUpToTalk( SOLDIERTYPE* pSoldier );
BOOLEAN VRIggyTalksWhenAddressed( SOLDIERTYPE* pSoldier );

// The player closes a talk panel. TRUE: the panel stays open, the character has a
// last word to say and closes it himself.
BOOLEAN VRIggyTalkEndsWithAWord( SOLDIERTYPE* pNPC );

// No on the hire prompt. TRUE: it is Iggy with a Dolvich there, and he waits.
BOOLEAN VRIggyDeclinedHireWaits( ProfileID ubProfile );

// V:R's NPC actions 833 and 834 (through VRStory.h).
BOOLEAN VRIggyDoAction( ProfileID ubTargetNPC, UINT16 usActionCode );

#endif
