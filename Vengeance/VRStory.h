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
class OBJECTTYPE;

#include "Overhead Types.h"	// SoldierID; after the line above, which is how V:R's files name the class

// CheckFact (Strategic/Quests.cpp): some facts are worked out when they are asked for.
// Updates gubFact[] if the fact is one of V:R's computed ones.
void VRUpdateComputedFact( UINT16 usFact, ProfileID ubProfileID );

// HandleNPCDoAction (Tactical/Interface Dialogue.cpp), for an action code 1.13 does not
// know. TRUE if one of V:R's quests carried it out.
BOOLEAN VRHandleNPCDoAction( ProfileID ubTargetNPC, UINT16 usActionCode, UINT8 ubQuoteNum );

// HandleNPCItemGiven (Tactical/Interface Dialogue.cpp): a script record gives the player an
// item, and the character is about to walk up with it. TRUE: V:R's quest has handed it over.
BOOLEAN VRHandsOverItem( ProfileID ubNPC, OBJECTTYPE* pObject );

// Every tactical tick, beside 1.13's check of its hostile-or-say-quote list
// (ExecuteOverhead, Tactical/Overhead.cpp): characters who open a talk of their own,
// and scenes that run by the clock.
void VRCheckMeetings( void );

// A character other than the player's is about to decide what to do (RTHandleAI,
// TacticalAI/Realtime.cpp, and TurnBasedHandleNPCAI, TacticalAI/AIMain.cpp). TRUE: a
// scene of V:R's has decided for him, and 1.13's AI is not asked.
BOOLEAN VRAIActsOnOrders( SOLDIERTYPE* pSoldier );

// MakeNoise (Tactical/opplist.cpp). TRUE: nobody hears this noise.
BOOLEAN VRNoiseIsMuted( SoldierID ubNoiseMaker, UINT8 ubNoiseType );

// EnterCombatMode (Tactical/Overhead.cpp). TRUE: a scene of V:R's is running that the
// squad watches before anyone reacts, and no turn-based fight starts now.
BOOLEAN VRFightIsHeld( void );

// EndTurn (Tactical/TeamTurns.cpp), as a team's turn ends and no interrupt is being
// ended. TRUE: a scene of V:R's is played first, and has taken the fight out of its
// turns to do so; the next team gets its turn when the scene is over.
BOOLEAN VRTurnEndIsHeld( UINT8 ubNextTeam );

// SOLDIERTYPE::SoldierTakeDamage (Tactical/Soldier Control.cpp): the life a wound is
// about to take. Comes back unchanged unless a scene of V:R's has its own idea.
INT16 VRLifeLoss( SOLDIERTYPE* pVictim, INT16 sLifeDeduct, UINT8 ubReason, SoldierID ubAttacker );

// Entering a sector (Strategic/strategicmap.cpp), where the game fills the militia
// places of the map itself: how many of them it may fill.
UINT8 VRMapMilitia( UINT8 ubMaxNum );

// PossiblyStartEnemyTaunt (Tactical/Civ Quotes.cpp). TRUE: the character has lines
// of his own for such moments, and 1.13's taunts are not looked at.
BOOLEAN VRCharacterTaunts( SOLDIERTYPE* pSoldier, INT32 iTauntType, SoldierID ubTarget );

// The player closes the talk panel (HandleTalkingMenuEscape, Tactical/Interface
// Dialogue.cpp). TRUE: it stays open, the character has a last word to say.
BOOLEAN VRTalkEndsWithAWord( SOLDIERTYPE* pNPC );

// The player has answered No to 1.13's hire prompt (DialogueMessageBoxCallBack,
// Tactical/Interface Dialogue.cpp), which then triggers record 0 of the character's
// script. TRUE: not this time, he simply waits.
BOOLEAN VRDeclinedHireWaits( ProfileID ubProfile );

// The player has agreed to escort this character; called just before it joins the
// squad (Tactical/Interface Dialogue.cpp).
void VRBeforeEscortStarts( ProfileID ubProfile );

// The character is now escorted (HandleStuffForNPCEscorted, Tactical/Interface Dialogue.cpp).
void VRNPCNowEscorted( ProfileID ubProfile );

// A soldier has caught sight of a soldier of the player's team that he did not see a
// moment ago (ManSeesMan, Tactical/opplist.cpp).
void VRSoldierFirstSeesPlayerSide( SOLDIERTYPE* pViewer, SOLDIERTYPE* pSeen );

// A team's turn begins in turn-based combat (BeginTeamTurn, Tactical/TeamTurns.cpp): the team
// 1.13 was asked to start, which may have nobody in the sector.
void VRTeamTurnBegins( UINT8 ubTeam );

// A team that has men in the sector starts its turn, in the loop of BeginTeamTurn. Unlike the
// hook above, this also runs for a team that is reached by skipping teams with nobody in the
// sector: in a sector without the army the civilians' turn comes that way every round after
// the first.
void VRTeamTurnStarts( UINT8 ubTeam );

// TRUE if this member of the player's team may not be moved on the strategic map now
// (Strategic/Map Screen Interface.cpp).
BOOLEAN VRCannotMoveStrategically( const SOLDIERTYPE* pSoldier );

// TRUE if this character takes items from the player even while hostile, and while
// the sector is not safe (TacticalAI/NPC.cpp). 1.13 allows that for Joe only.
BOOLEAN VRTakesItemsWhileHostile( ProfileID ubNPC );

// A soldier has died: a member of the player's team (HandlePlayerTeamMemberDeath) or anyone else
// (HandleNPCTeamMemberDeath), both in Tactical/Overhead.cpp.
void VRSoldierDied( const SOLDIERTYPE* pSoldier );

// A member of the player's team leaves it for good (HandleUniqueEventWhenPlayerLeavesTeam,
// Strategic/Merc Contract.cpp).
void VRPlayerLeavesTeam( SOLDIERTYPE* pSoldier );

// A civilian has died (HandleNPCTeamMemberDeath, Tactical/Overhead.cpp): called where 1.13
// has the cases of its own characters, after his profile has been marked dead.
void VRCivilianDied( SOLDIERTYPE* pSoldier );

// An event the NPC system set earlier has come due (HandleNPCSystemEvent,
// Strategic/Strategic Event Handler.cpp): a fact to set, or an action to carry out, a
// day or more after a script asked for it. TRUE if it was one of V:R's.
BOOLEAN VRNPCSystemEvent( UINT32 uiEvent );

// A merc of the player's has attacked this character (ProcessImplicationsOfPCAttack,
// Tactical/Overhead.cpp). TRUE if the character answers the attack himself, as 1.13's
// Slay does: he then does not turn hostile over it.
BOOLEAN VRAttackedNPCReacts( SOLDIERTYPE* pTarget );

// Early every morning, before 1.13's script for it runs (HandleEarlyMorningEvents,
// Strategic/Strategic Event Handler.cpp).
void VREarlyMorning( void );

// The player has won a fight in this sector (HandleVictoryInNPCSector, TacticalAI/NPC.cpp).
void VRVictoryInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ );

// NPC_ACTION_PENALIZE_TOWN_LOYALTY (HandleNPCDoAction, Tactical/Interface Dialogue.cpp): 1.13 has
// this action switched off. For V:R's characters whose scripts use it, it lowers their town's loyalty.
void VRPenalizeTownLoyalty( ProfileID ubTargetNPC );

// The laptop's history page has a line whose code 1.13 has no case for
// (ProcessHistoryTransactionString, Laptop/history.cpp). TRUE if it is one of V:R's;
// pString is then its text from History.xml. V:R's lines take no name or number.
BOOLEAN VRHistoryText( UINT8 ubCode, STR16 pString );

// Once an hour of game time (HandleHourlyUpdate, Strategic/Hourly Update.cpp).
void VRHourlyUpdate( void );

// The I.M.P. home page checks the activation code the player typed
// (ProcessPlayerInputActivationString, Laptop/IMP HomePage.cpp). V:R's emails give
// NO0815; 1.13's XEP624 is not accepted, as in the old executable.
BOOLEAN VRIsImpActivationCode( const CHAR16* pCode );

// InternalStartQuest (Strategic/Quests.cpp), before the quest's state changes: what
// V:R adds when a quest starts for the first time.
void VRQuestIsStarting( UINT8 ubQuest );

// AddPlacementToWorld (Tactical/Soldier Init List.cpp): the loaded map is the palace
// whose civilians are set up for the end (the Queen's people while she lives, the free
// crowd once she is dead): the victory sector of Mod_Settings.ini ([End Game]
// VICTORY_SECTOR_X/Y), as in old V:R (d726cb6). 1.13 takes the sector the Queen's
// profile stands in, which in V:R is not the palace of the victory.
BOOLEAN VRIsVictoryPalaceSector( void );

#endif
