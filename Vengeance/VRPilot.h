#ifndef VR_PILOT_H
#define VR_PILOT_H

// The helicopter is flown by a team member aboard it: Skyrider, hired like anyone else, or a merc with
// the Pilot trait; the best one aboard flies (VRDriving.h). In 1.13 it is an off-team Skyrider.
// It becomes the player's when he holds its sector (first refuelling site of HeliSites.xml).
// Skyrider's death, whereabouts and town loyalty do not affect the service.

#include "types.h"
#include "VRProfileID.h"

class SOLDIERTYPE;


SOLDIERTYPE* VRHelicopterPilot( void );

// Who is paid for the flight: the pilot, or Skyrider when nobody is aboard.
ProfileID VRPilotProfile( void );

// For CanSoldierDriveVehicle: this soldier aboard can fly it now.
BOOLEAN VRMayFlyHelicopter( SOLDIERTYPE* pSoldier, BOOLEAN fIgnoreAsleep );

BOOLEAN VRPilotIsFlying( SOLDIERTYPE* pSoldier );

// TRUE: the service does not depend on Skyrider (his death, his debt).
BOOLEAN VRHelicopterNeedsNoSkyrider( void );

// For Skyrider's monologues.
BOOLEAN VRSkyriderCanTalk( void );


// Where it stands before its first flight.
void VRHelicopterHomeSector( INT16* psX, INT16* psY );

// Called when a sector is taken and hourly: the helicopter becomes the player's, once.
void VRTakeOverHelicopter( void );

// HandleAtNewGridNo: notices Skyrider's arrival at the helicopter.
void VRSoldierReachedTile( SOLDIERTYPE* pSoldier );

// HandleTalkInit: the player talks to a team mate. TRUE if V:R has answered.
BOOLEAN VRTeammateTalkedTo( SOLDIERTYPE* pSoldier );


// TRUE if he is flying; fTellPlayer shows a message.
BOOLEAN VRPilotCannotBeReassigned( SOLDIERTYPE* pSoldier, BOOLEAN fTellPlayer );

BOOLEAN VRPilotCannotSleep( SOLDIERTYPE* pSoldier, BOOLEAN fExplainWhyNot );

// Dismissed in the air, he flies the helicopter back to base.
void VRPilotIsLeavingTheTeam( SOLDIERTYPE* pSoldier );

BOOLEAN VRPilotStaysAboard( SOLDIERTYPE* pSoldier );

BOOLEAN VRPilotCannotGetOut( SOLDIERTYPE* pSoldier );

// The pilot too: for repairs, or a landing it cannot take off from again.
UINT8 VRMoveAllOutOfHelicopter( void );


// FALSE: no pilot, or he refuses.
BOOLEAN VRPilotTakesDestination( void );

// On entering a sector: accidents, tired, drunk or missing pilot. TRUE if destroyed.
BOOLEAN VRHelicopterCrashesOnTheWay( INT16 sX, INT16 sY );

// Per cent.
UINT8 VRPilotNoticeChance( UINT8 ubNumEnemies, UINT8 ubUsual );

// A missile is about to hit; TRUE if dodged.
BOOLEAN VRPilotDodgesMissile( void );


// HeliCharacterDialogue. Always TRUE; *pfSaid: whether anyone spoke.
BOOLEAN VRPilotSpeaks( UINT16 usQuoteNum, BOOLEAN* pfSaid );

void VRDialogueStarts( ProfileID usProfile, UINT16 usQuoteNum, UINT8 ubUIHandlerID );

// Queues a line of his NPC-style set (NPCData\nnn.EDT, NPC_Speech\nnn_lll). FALSE: he cannot speak now.
BOOLEAN VRTeamMemberSaysNPCLine( SOLDIERTYPE* pSpeaker, UINT16 usQuoteNum );

// Queued and not begun. The game requeues a merc's line behind a battle sound, so an answer must wait for this.
BOOLEAN VRTeamNPCLineWaits( ProfileID usProfile, UINT16 usQuoteNum );

// GetDialogueDataFilename: his current line comes from the NPC-style set.
BOOLEAN VRSpeaksFromNPCSet( ProfileID usProfile );

// For tests: the last 16 NPC-set lines begun by team members, oldest first. Returns how many.
INT32 VRSpokenTeamLines( INT32 iPlace, ProfileID* pusProfile, UINT16* pusQuote );

// For tests: the last 32 lines begun by anyone, oldest first.
INT32 VRSpokenLines( INT32 iPlace, ProfileID* pusProfile, UINT16* pusQuote, UINT8* pubUIHandlerID );


// PaySkyriderBill and PayOffSkyriderDebtIfAny, for whoever flew. Always TRUE.
BOOLEAN VRPayPilotBill( void );
BOOLEAN VRPayOffPilotDebts( void );


// Replaces a 1.13 message that names Skyrider where V:R means the helicopter.
STR16 VRHelicopterText( UINT32 uiSkyriderTextIndex, STR16 szDefault );

#endif
