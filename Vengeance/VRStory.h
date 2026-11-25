#ifndef VR_STORY_H
#define VR_STORY_H

// The places where V:R's quests hook into 1.13's story code.
//
// 1.13 keeps its quest logic spread over many files: computed facts in
// Strategic/Quests.cpp, NPC actions in Tactical/Interface Dialogue.cpp, "someone sees
// someone" in Tactical/opplist.cpp, the hourly update, and so on. Each of those places
// calls one function here, and this file hands the call on to V:R's quests. A quest
// lives in a file of its own (VRConman.cpp) and never touches 1.13's files.
//
// To add a quest: write its file, and add its functions to the dispatchers in
// VRStory.cpp. A new kind of hook is only needed when a quest has to act in a place
// no quest of V:R's has acted in before.

#include "types.h"

class SOLDIERTYPE;

// CheckFact (Strategic/Quests.cpp): some facts are worked out when they are asked for.
// Updates gubFact[] if the fact is one of V:R's computed ones.
void VRUpdateComputedFact( UINT16 usFact, ProfileID ubProfileID );

// HandleNPCDoAction (Tactical/Interface Dialogue.cpp), for an action code 1.13 does not
// know. TRUE if one of V:R's quests carried it out.
BOOLEAN VRHandleNPCDoAction( ProfileID ubTargetNPC, UINT16 usActionCode, UINT8 ubQuoteNum );

// The player has agreed to escort this character; called just before it joins the
// squad (Tactical/Interface Dialogue.cpp).
void VRBeforeEscortStarts( ProfileID ubProfile );

// The character is now escorted (HandleStuffForNPCEscorted, Tactical/Interface Dialogue.cpp).
void VRNPCNowEscorted( ProfileID ubProfile );

// A soldier has caught sight of a soldier of the player's team that he did not see a
// moment ago (ManSeesMan, Tactical/opplist.cpp).
void VRSoldierFirstSeesPlayerSide( SOLDIERTYPE* pViewer, SOLDIERTYPE* pSeen );

// A team's turn begins in turn-based combat (Tactical/TeamTurns.cpp).
void VRTeamTurnBegins( UINT8 ubTeam );

// TRUE if this member of the player's team may not be moved on the strategic map now
// (Strategic/Map Screen Interface.cpp).
BOOLEAN VRCannotMoveStrategically( const SOLDIERTYPE* pSoldier );

// TRUE if this character takes items from the player even while hostile, and while
// the sector is not safe (TacticalAI/NPC.cpp). 1.13 allows that for Joe only.
BOOLEAN VRTakesItemsWhileHostile( ProfileID ubNPC );

// A soldier has died: a member of the player's team (HandlePlayerTeamMemberDeath) or anyone else
// (HandleNPCTeamMemberDeath), both in Tactical/Overhead.cpp.
void VRSoldierDied( const SOLDIERTYPE* pSoldier );

// A merc of the player's has attacked this character (ProcessImplicationsOfPCAttack,
// Tactical/Overhead.cpp). TRUE if the character answers the attack himself, as 1.13's
// Slay does: he then does not turn hostile over it.
BOOLEAN VRAttackedNPCReacts( SOLDIERTYPE* pTarget );

// Early every morning, before 1.13's script for it runs (HandleEarlyMorningEvents,
// Strategic/Strategic Event Handler.cpp).
void VREarlyMorning( void );

// The player has won a fight in this sector (HandleVictoryInNPCSector, TacticalAI/NPC.cpp).
void VRVictoryInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ );

// Once an hour of game time (HandleHourlyUpdate, Strategic/Hourly Update.cpp).
void VRHourlyUpdate( void );

#endif
