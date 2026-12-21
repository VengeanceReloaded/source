#ifndef VR_STORY_H
#define VR_STORY_H

// Where V:R's quests hook into 1.13's story code. 1.13 calls one function here per place, and
// VRStory.cpp hands it on to the quests. To add a quest: write its file and add it to those dispatchers.

#include "types.h"

class SOLDIERTYPE;
class OBJECTTYPE;

#include "Overhead Types.h"	// SoldierID; must come after the line above

// CheckFact: updates gubFact[] for V:R's computed facts.
void VRUpdateComputedFact( UINT16 usFact, ProfileID ubProfileID );

// For action codes 1.13 does not know. TRUE if carried out.
BOOLEAN VRHandleNPCDoAction( ProfileID ubTargetNPC, UINT16 usActionCode, UINT8 ubQuoteNum );

// A script gives the player an item. TRUE: already handed over, he need not walk up.
BOOLEAN VRHandsOverItem( ProfileID ubNPC, OBJECTTYPE* pObject );

// Every tactical tick: characters who open a talk of their own, scenes that run by the clock.
void VRCheckMeetings( void );

// TRUE: a scene has decided for him, 1.13's AI is not asked.
BOOLEAN VRAIActsOnOrders( SOLDIERTYPE* pSoldier );

// TRUE: nobody hears it.
BOOLEAN VRNoiseIsMuted( SoldierID ubNoiseMaker, UINT8 ubNoiseType );

// TRUE: a scene is running, no turn-based fight starts now.
BOOLEAN VRFightIsHeld( void );

// TRUE: a scene is played first, out of turns; the next team's turn comes after it.
BOOLEAN VRTurnEndIsHeld( UINT8 ubNextTeam );

// The life a wound takes, unless a scene changes it.
INT16 VRLifeLoss( SOLDIERTYPE* pVictim, INT16 sLifeDeduct, UINT8 ubReason, SoldierID ubAttacker );

// How many of the map's militia places the game may fill.
UINT8 VRMapMilitia( UINT8 ubMaxNum );

// TRUE: he has lines of his own, 1.13's taunts are skipped.
BOOLEAN VRCharacterTaunts( SOLDIERTYPE* pSoldier, INT32 iTauntType, SoldierID ubTarget );

// TRUE: the talk panel stays open for a last word.
BOOLEAN VRTalkEndsWithAWord( SOLDIERTYPE* pNPC );

// The player refused to hire him. TRUE: he waits, and 1.13 does not trigger record 0 of his script.
BOOLEAN VRDeclinedHireWaits( ProfileID ubProfile );

void VRBeforeEscortStarts( ProfileID ubProfile );

void VRNPCNowEscorted( ProfileID ubProfile );

void VRSoldierFirstSeesPlayerSide( SOLDIERTYPE* pViewer, SOLDIERTYPE* pSeen );

// the team 1.13 was asked to start; may have nobody in the sector
void VRTeamTurnBegins( UINT8 ubTeam );

// Only a team with men in the sector, also when reached by skipping empty ones.
void VRTeamTurnStarts( UINT8 ubTeam );

BOOLEAN VRCannotMoveStrategically( const SOLDIERTYPE* pSoldier );

// 1.13 allows that for Joe only.
BOOLEAN VRTakesItemsWhileHostile( ProfileID ubNPC );

void VRSoldierDied( const SOLDIERTYPE* pSoldier );

void VRPlayerLeavesTeam( SOLDIERTYPE* pSoldier );

// after his profile has been marked dead
void VRCivilianDied( SOLDIERTYPE* pSoldier );

// A fact or action a script asked for earlier has come due. TRUE if V:R's.
BOOLEAN VRNPCSystemEvent( UINT32 uiEvent );

// Attacked by the player's merc. TRUE: he answers himself, like 1.13's Slay, and does not turn hostile.
BOOLEAN VRAttackedNPCReacts( SOLDIERTYPE* pTarget );

// before 1.13's script for it
void VREarlyMorning( void );

void VRVictoryInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ );

// 1.13 has this action switched off; works for V:R's characters only.
void VRPenalizeTownLoyalty( ProfileID ubTargetNPC );

// TRUE if the line is V:R's; pString is its text from History.xml. No names or numbers in it.
BOOLEAN VRHistoryText( UINT8 ubCode, STR16 pString );

void VRHourlyUpdate( void );

// NO0815, as V:R's emails say; 1.13's XEP624 is not accepted.
BOOLEAN VRIsImpActivationCode( const CHAR16* pCode );

// before the quest's state changes
void VRQuestIsStarting( UINT8 ubQuest );

// The palace whose civilians are set up for the end: VICTORY_SECTOR_X/Y in Mod_Settings.ini.
// 1.13 takes the Queen's sector, which in V:R is not the palace.
BOOLEAN VRIsVictoryPalaceSector( void );

#endif
