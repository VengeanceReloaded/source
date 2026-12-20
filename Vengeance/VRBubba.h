#ifndef VR_BUBBA_H
#define VR_BUBBA_H

// Bubba (profile 50), the invaders' prison boss in Tixa (J9), as Andrzej decided on
// 15 December 2026. The design, with his words, is docs/design-bubba.md, section 3.6;
// the decision log has his answers.
//
// Thorton "Bubba" Jones came to Arulco with M.E.R.C., stayed behind with the Agency's
// men in Salinas and went over to the invaders, who gave him the keys of Tixa's cells
// and a big plate. M.E.R.C. lists him as missing in action from the first day: his face
// shaded, "Missing in Action" over it, not for hire.
//
// In Tixa he grants one talk, as Iggy does (VRIggy.h; the shared parts are VRMeeting.h).
// The player addresses him; there is no walk-up.
//   - Two kinds of merc can stand him down: one whose Recruit score passes a high bar
//     (the game's own Recruit check, the bar set by his script), and Bull or Buzz, the
//     mercs he likes, at any score ("either by mercs with high leadership, or by mercs he
//     likes (Bull, Buzz)").
//   - Stood down, he offers to work for the player for his M.E.R.C. price of $300 a day
//     ("maybe 300, to entice you to actually hire him? Pragmatism vs morality."). A box
//     with four buttons: hire him, let him go, fight him, not now. Hired, he joins on the
//     spot as a M.E.R.C. merc, billed by M.E.R.C.; let go, he walks out of Tixa and is on
//     M.E.R.C.'s list again a day or two later; fight, and he turns on the squad; not
//     now, and he waits and can be asked again (also when the team is full).
//   - Without such a merc the talk cannot win him. When it is closed without his having
//     stood down, his script has a last word and he turns on the squad; so does Threaten.
//     A talk that somebody else's fight breaks off does not count ("Doesn't count", 20
//     December 2026): he stays neutral and can be talked to again.
//   - Attacked before any talk, 1.13's rules apply: he turns hostile and fights.
//   - "If spared or recruited, he should behave like a normal MERC merc": from then on
//     his profile is a M.E.R.C. merc's, with 1.13's stats and three points more on each
//     skill that training raises ("Once hired or spared, he should return to his original
//     stats, maybe with some minor bonuses to trainable skills simulating progress of
//     time."). Fired or let go later, he goes back to M.E.R.C. as any of its mercs does.
//   - Sparing or hiring him costs the towns' trust ("should cause a huge loyalty hit in
//     the region"): a fifth of the loyalty bar in Salinas, the garrison his Agency file
//     names, and a twentieth in every other town that has loyalty (his answer "1b").
//     Killing him costs nothing.
//   - Hired, those on the team who hate him and are near say so, with the line 1.13
//     gives the place he has on their lists, as Miguel and Carlos do at Iggy's hire.
//     After that 1.13's own rule for a hated merc in the same sector applies: complaints,
//     morale, and in the end a M.E.R.C. merc or a hired local leaves (his answer "2a").
//   - Killed while he is still the jailer, Speck disowns him at the next opening of the
//     M.E.R.C. site, in place of 1.13's condolence (his line 40), and the death does not
//     count as one of M.E.R.C.'s losses. Back with M.E.R.C. (hired or let go), Speck says
//     once that he has returned and makes amends; a death after that is an ordinary
//     M.E.R.C. merc's.
//   - V:R's bosses' combat bonuses while he is the enemy, none once he has come over
//     (VRSpecialEnemies.h, his answer "5a").
//
// What is script, data and code:
//
//   NPCData/050.npc, 050.EDT   every line he says in Tixa, the stand-down bar, the offer
//                              (action 835); records 0 to 3 below are started by the code
//   MercProfiles.xml           his enemy stats (V:R's), $300, Bull and Buzz, the haters
//   RPCFacesSmall.xml          the eyes and mouth of his small face (1.13's), so that the
//                              profile's own stay those of his big face
//   MercAvailability.xml       his M.E.R.C. entry, listed from the start
//   NPCData/159.EDT            Speck's two new lines (88, 89)
//   this file                  the talk's state, the offer box, the three actions, the
//                              change to a M.E.R.C. merc, the loyalty, Speck's lines
//
// Facts: 631 Bull near, 632 Bull or Buzz near (VRFacts); 633 he has stood down (set by
// his script); 634 where the talk stands (0 not held, 1 talking, 2 told to end it, 3 he
// waits: stood down without an answer yet, 4 over); 635 0 still the jailer, 1 hired, 2 let
// go; 636 Speck has said that he is back.

#include "types.h"

class SOLDIERTYPE;

// Records of his script that the code starts (the conversion's NPCData/050.npc).
#define VR_BUBBA_RECORD_LET_GO		0	// "let him go": his line, then action 837
#define VR_BUBBA_RECORD_HIRED		1	// "hire him": his line, then action 836
#define VR_BUBBA_RECORD_FIGHTS		2	// "fight him": his line, then he attacks
#define VR_BUBBA_RECORD_TALK_FAILED	3	// the talk closed without his standing down: his line, then he attacks

// Speck's lines about him, in Speck's line file NPCData/159.EDT after 1.13's last (87).
#define VR_SPECK_QUOTE_BUBBA_DISOWNED	88	// killed as the jailer: M.E.R.C. disowns him
#define VR_SPECK_QUOTE_BUBBA_IS_BACK	89	// hired or let go: back with M.E.R.C., making amends

// Every tactical tick, beside Iggy's (through VRStory.h).
void VRBubbaCheckMeeting( void );

// The player addresses a neutral character (SOLDIERTYPE::PlayerSoldierStartTalking,
// through VRSpecialEnemies.h): if it is Bubba, his talk has begun.
void VRBubbaTalksWhenAddressed( SOLDIERTYPE* pSoldier );

// The player closes a talk panel (through VRStory.h). TRUE: the panel stays open, he has
// a last word to say and closes it himself.
BOOLEAN VRBubbaTalkEndsWithAWord( SOLDIERTYPE* pNPC );

// V:R's NPC actions 835 to 838 (through VRStory.h).
BOOLEAN VRBubbaDoAction( ProfileID ubTargetNPC, UINT16 usActionCode );

// The M.E.R.C. site (VRMissing.h, Laptop/mercs.cpp):
// TRUE while he is the invaders' jailer and alive: M.E.R.C. shows him missing.
BOOLEAN VRBubbaHeldMissing( ProfileID ubProfile );
// FALSE for Bubba killed as the jailer: not one of M.E.R.C.'s dead (Speck's counts of
// them and his lines about losing mercs). TRUE for anyone else.
BOOLEAN VRDeathCountsForMerc( ProfileID ubProfile );
// At the opening of the site, before 1.13's lines about dead mercs: a line of Speck's
// about Bubba that is due, if any (*pusQuote). Each is said once; fMark FALSE only asks.
BOOLEAN VRSpeckLineAboutBubba( UINT16* pusQuote, BOOLEAN fMark );

// The test step "bubba ..." (VRTest.h): szLine is what follows the word.
typedef void ( *VRBubbaLog )( const char* format, ... );
void VRBubbaTest( const char* szLine, VRBubbaLog Log );

#endif
