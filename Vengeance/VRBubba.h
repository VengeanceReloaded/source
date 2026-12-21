#ifndef VR_BUBBA_H
#define VR_BUBBA_H

// Bubba (profile 50), the invaders' prison boss in Tixa (J9); M.E.R.C. lists him as missing.
// One talk (shared parts: VRMeeting.h). A merc with a high Recruit score, or Bull or Buzz, can stand him
// down: hire him (M.E.R.C., $300 a day), let him go, fight, or not now. Otherwise he attacks afterwards.
// Hired or let go he is an ordinary M.E.R.C. merc again, at a cost in town loyalty.
//
// Facts: 631 Bull near, 632 Bull or Buzz near; 633 stood down (set by his script); 634 the talk
// (0 not held, 1 talking, 2 told to end it, 3 waits, 4 over); 635 0 jailer, 1 hired, 2 let go;
// 636 Speck has said that he is back.

#include "types.h"

class SOLDIERTYPE;

// Records of his script (NPCData/050.npc) started by the code.
#define VR_BUBBA_RECORD_LET_GO		0	// his line, then action 837
#define VR_BUBBA_RECORD_HIRED		1	// his line, then action 836
#define VR_BUBBA_RECORD_FIGHTS		2	// his line, then he attacks
#define VR_BUBBA_RECORD_TALK_FAILED	3	// closed without his standing down: his line, then he attacks

// Speck's lines in NPCData/159.EDT, after 1.13's last (87).
#define VR_SPECK_QUOTE_BUBBA_DISOWNED	88
#define VR_SPECK_QUOTE_BUBBA_IS_BACK	89

// Every tactical tick.
void VRBubbaCheckMeeting( void );

// PlayerSoldierStartTalking: if it is Bubba, his talk has begun.
void VRBubbaTalksWhenAddressed( SOLDIERTYPE* pSoldier );

// The player closes a talk panel. TRUE: it stays open for his last word, which closes it.
BOOLEAN VRBubbaTalkEndsWithAWord( SOLDIERTYPE* pNPC );

// NPC actions 835 to 838.
BOOLEAN VRBubbaDoAction( ProfileID ubTargetNPC, UINT16 usActionCode );

// TRUE while he is the jailer and alive: M.E.R.C. shows him missing.
BOOLEAN VRBubbaHeldMissing( ProfileID ubProfile );
// FALSE for Bubba killed as the jailer: not one of M.E.R.C.'s losses.
BOOLEAN VRDeathCountsForMerc( ProfileID ubProfile );
// A line of Speck's about Bubba that is due, before 1.13's about dead mercs. Said once; fMark FALSE only asks.
BOOLEAN VRSpeckLineAboutBubba( UINT16* pusQuote, BOOLEAN fMark );

// Test step "bubba": szLine is what follows the word.
typedef void ( *VRBubbaLog )( const char* format, ... );
void VRBubbaTest( const char* szLine, VRBubbaLog Log );

#endif
