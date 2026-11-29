#ifndef VR_PILOT_H
#define VR_PILOT_H

// The helicopter needs a pilot.
//
// In 1.13 the helicopter is flown by Skyrider, who is not on the team: a pilot who
// is always there once the player has his deal with him. In V:R the helicopter is
// flown by someone on the team who sits in it: Skyrider, hired like anyone else, or
// a merc with the Pilot trait (level 1 a "flyboy", level 2 an "ace"). The best
// pilot aboard is the pilot (VRDriving.h); the helicopter has no driver's seat.
//
// Whose helicopter it is (Andrzej, 26 November 2026):
//   - The helicopter stands at the first refuelling site of HeliSites.xml. It is
//     the player's from the moment that sector is the player's: no escort, no deal
//     with Skyrider. 1.13 starts the service when Skyrider has been walked to it.
//   - After that it can take off from any sector that is not the enemy's, which is
//     1.13's own rule.
//   - Skyrider is a character like any other: he stands where the story puts him
//     until he is hired, and is a merc afterwards. 1.13 moves him to wherever the
//     helicopter lands and takes him off the map when it leaves; V:R does not.
//   - The loyalty of Skyrider's town does not ground the helicopter.
//   - The first time Skyrider, hired, comes near the helicopter standing on the
//     ground he stops and says his arrival lines (15 to 19 of his NPC-style set),
//     as he did when he was walked there under escort. His script cannot say them:
//     once a local character is hired the game reads the script all hired
//     characters share (NPCData\000.npc) in place of his own.
//   - After that, talked to with the helicopter on the ground in the sector, he says
//     where to give him a destination (line 37, "Just show me on the map where ya
//     wanna go"), as his script made him say beside the helicopter (Andrzej, 27
//     November 2026).
//
// What follows from the pilot being aboard:
//   - No pilot aboard, no destination. A pilot who is owed money takes none either,
//     and says so. Giving a destination wakes the pilot.
//   - While the helicopter is in the air its pilot cannot be given another
//     assignment, put to sleep, or taken out; when the others are set down he stays
//     in. If he is dismissed in the air, the helicopter flies back to base.
//   - On every sector flown into: a pilot may damage the helicopter by accident
//     (the chance is his level's, in Skills_Settings.ini), a pilot too tired to
//     stand flies it into the ground, a drunk one does so one time in three, and a
//     helicopter left without a pilot comes down.
//   - A pilot notices enemies below with his level's chance, and dodges an enemy
//     missile with his level's chance.
//   - The pilot says the helicopter lines himself, from his own NPC-style speech
//     set (NPCData and NPC_Speech under his number), and it is he who is paid for
//     the flight and to whom a debt is owed. Skyrider's own monologues are spoken
//     only while Skyrider is alive and on the team.
//   - Skyrider's death no longer ends the helicopter service.
//
// Different from the old executable:
//   - Dodging a missile. The old code put the two "avoid SAM attack" settings into
//     the function that decides whether the player's own SAM site stops an enemy
//     air raid, so a pilot made air raids fail more often and a missile fired at
//     the helicopter was never dodged. Here the setting does what its text says.
//   - Which speech set a line comes from is decided for each line as it is spoken.
//     The old code set a mark on the speaker's profile before a helicopter line and
//     took it off when the sound file was looked up, which went wrong with two
//     lines in a row or with speech switched off.
//   - The message that the pilot cannot be reassigned appears where the player
//     clicks, not every time the game asks itself what a merc may do.
//   - The pilot is not locked into TakeSoldierOutOfVehicle itself: the game uses
//     that function too when a merc dies or leaves, and must not be refused.

#include "types.h"
#include "VRProfileID.h"

class SOLDIERTYPE;

// --- who flies ---------------------------------------------------------------------------

// The pilot aboard the helicopter, or NULL.
SOLDIERTYPE* VRHelicopterPilot( void );

// The profile the flight is paid to and a debt is owed to: the pilot's, or
// Skyrider's when nobody is aboard.
ProfileID VRPilotProfile( void );

// CanSoldierDriveVehicle (Tactical/Vehicles.cpp), for a soldier aboard the
// helicopter: TRUE if he can fly it now.
BOOLEAN VRMayFlyHelicopter( SOLDIERTYPE* pSoldier, BOOLEAN fIgnoreAsleep );

// TRUE if the helicopter is in the air and this soldier is flying it.
BOOLEAN VRPilotIsFlying( SOLDIERTYPE* pSoldier );

// TRUE: in V:R the helicopter does not depend on Skyrider (his death, what he is
// owed). The places where 1.13 ties the two together ask this.
BOOLEAN VRHelicopterNeedsNoSkyrider( void );

// mapscreen.cpp: TRUE if Skyrider is there to speak his monologues.
BOOLEAN VRSkyriderCanTalk( void );

// --- whose helicopter it is ---------------------------------------------------------------

// The sector the helicopter stands in before anyone has flown it.
void VRHelicopterHomeSector( INT16* psX, INT16* psY );

// SetThisSectorAsPlayerControlled (Strategic/Player Command.cpp), and once an hour
// (VRStory): the helicopter becomes the player's if the sector it stands in is, and
// it has not become so before.
void VRTakeOverHelicopter( void );

// HandleAtNewGridNo (Tactical/Overhead.cpp): a soldier has stepped onto a tile.
// Skyrider's arrival at the helicopter is noticed here.
void VRSoldierReachedTile( SOLDIERTYPE* pSoldier );

// HandleTalkInit (Tactical/Handle UI.cpp): the player talks to someone on his own
// team. TRUE if V:R has answered: Skyrider beside his helicopter.
BOOLEAN VRTeammateTalkedTo( SOLDIERTYPE* pSoldier );

// --- what the pilot may not do in the air -------------------------------------------------

// Strategic/Assignments.cpp, Strategic/mapscreen.cpp: TRUE if this soldier is
// flying and so cannot be given another assignment; with fTellPlayer a message
// says so.
BOOLEAN VRPilotCannotBeReassigned( SOLDIERTYPE* pSoldier, BOOLEAN fTellPlayer );

// CanCharacterSleep (Strategic/Assignments.cpp): the same for sleep.
BOOLEAN VRPilotCannotSleep( SOLDIERTYPE* pSoldier, BOOLEAN fExplainWhyNot );

// BeginRemoveMercFromContract (Strategic/Assignments.cpp): a merc is being
// dismissed; if he is flying, the helicopter goes back to base.
void VRPilotIsLeavingTheTeam( SOLDIERTYPE* pSoldier );

// MoveAllInHelicopterToFootMovementGroup (Strategic/Map Screen Helicopter.cpp):
// TRUE if this passenger is the pilot and stays in while the others get out.
BOOLEAN VRPilotStaysAboard( SOLDIERTYPE* pSoldier );

// RemoveSoldierFromHelicopter (the same file): TRUE if this soldier is flying and
// may not get out now.
BOOLEAN VRPilotCannotGetOut( SOLDIERTYPE* pSoldier );

// The same function called so that the pilot gets out too (repairs, a landing
// from which the helicopter cannot take off again).
UINT8 VRMoveAllOutOfHelicopter( void );

// --- flying ------------------------------------------------------------------------------

// RequestGiveSkyriderNewDestination (Strategic/mapscreen.cpp): FALSE if there is
// no pilot to give a destination to, or he will not take one.
BOOLEAN VRPilotTakesDestination( void );

// HandleHeliEnteringSector (Strategic/Map Screen Helicopter.cpp): what the pilot,
// or the lack of one, does to the helicopter on entering a sector. TRUE if it has
// been destroyed.
BOOLEAN VRHelicopterCrashesOnTheWay( INT16 sX, INT16 sY );

// DoesSkyriderNoticeEnemiesInSector (the same file): the chance in a hundred that
// enemies below are noticed.
UINT8 VRPilotNoticeChance( UINT8 ubNumEnemies, UINT8 ubUsual );

// HandleSAMSiteAttackOfHelicopterInSector (the same file): a missile is about to
// hit; TRUE if the pilot dodges it.
BOOLEAN VRPilotDodgesMissile( void );

// --- speech ------------------------------------------------------------------------------

// HeliCharacterDialogue (the same file): the pilot says a helicopter line. Always
// TRUE (the line is V:R's business); *pfSaid tells whether anyone spoke.
BOOLEAN VRPilotSpeaks( UINT16 usQuoteNum, BOOLEAN* pfSaid );

// ExecuteCharacterDialogue (Tactical/Dialogue Control.cpp): a line is about to be
// spoken.
void VRDialogueStarts( ProfileID usProfile, UINT16 usQuoteNum, UINT8 ubUIHandlerID );

// A character on the team says a line of his NPC-style set (NPCData\nnn.EDT,
// NPC_Speech\nnn_lll), with his face, in turn with everything else that is being
// said: what the pilot's helicopter lines use, for anyone. FALSE: he cannot speak now.
BOOLEAN VRTeamMemberSaysNPCLine( SOLDIERTYPE* pSpeaker, UINT16 usQuoteNum );

// TRUE while such a line waits its turn and has not begun to be spoken. (The game
// puts a merc's line back at the end of the queue while he makes a battle sound, so
// whoever answers him has to wait for this.)
BOOLEAN VRTeamNPCLineWaits( ProfileID usProfile, UINT16 usQuoteNum );

// GetDialogueDataFilename (the same file): TRUE if the line being spoken by this
// character comes from his NPC-style speech set.
BOOLEAN VRSpeaksFromNPCSet( ProfileID usProfile );

// For tests: the lines that have begun to be spoken from an NPC-style set by a
// character on the team, oldest first (the last 16). Returns how many; with
// iPlace below that number the line is written to *pusProfile and *pusQuote.
INT32 VRSpokenTeamLines( INT32 iPlace, ProfileID* pusProfile, UINT16* pusQuote );

// For tests: every line anyone has begun to speak, oldest first (the last 32),
// in the same way; *pubUIHandlerID is how the game shows it (Dialogue Control.h).
INT32 VRSpokenLines( INT32 iPlace, ProfileID* pusProfile, UINT16* pusQuote, UINT8* pubUIHandlerID );

// --- money -------------------------------------------------------------------------------

// PaySkyriderBill and PayOffSkyriderDebtIfAny (Strategic/Map Screen
// Helicopter.cpp): V:R's versions, paying whoever flew. Always TRUE.
BOOLEAN VRPayPilotBill( void );
BOOLEAN VRPayOffPilotDebts( void );

// --- text --------------------------------------------------------------------------------

// A message of 1.13's that names Skyrider where V:R means the helicopter.
STR16 VRHelicopterText( UINT32 uiSkyriderTextIndex, STR16 szDefault );

#endif
