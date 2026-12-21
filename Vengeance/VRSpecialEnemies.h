#ifndef VR_SPECIAL_ENEMIES_H
#define VR_SPECIAL_ENEMIES_H

// V:R's special enemies: named characters who fight as bosses, with the combat bonuses of
// 1.13's special NPCs (SPECIAL_NPCS_STRONGER in Ja2_Options.ini). To add one, add a row to the
// table in the .cpp. Also V:R's own wanted men: Mendax, Slay, the Dentist and Morris. Must match
// the files on the laptop. Kingpin's hitmen stay 1.13's six; nobody gets better gear when one dies.

#include "types.h"

class SOLDIERTYPE;

// besides the combat bonuses, which all get
enum VRSpecialEnemyRule
{
	VR_SPECIAL_HOSTILE_FROM_START	= 0x01,	// like 1.13's Warden
	VR_SPECIAL_HUNTS_THE_PLAYER		= 0x02,	// walks up to the nearest merc and turns hostile, like Kingpin's hitmen
	VR_SPECIAL_ONLY_AS_ENEMY		= 0x04,	// bonuses only while he is not on the player's side or for hire
};

BOOLEAN VRIsSpecialEnemy( ProfileID profile );

// For 1.13's switches over special NPCs: a V:R special enemy comes back as one of 1.13's.
ProfileID VRCombatRulesProfile( ProfileID profile );

// not neutral from the moment he is created
BOOLEAN VRIsHostileFromStart( ProfileID profile );

// where DecideActionNamedNPC asks IsAssassin()
BOOLEAN VRHuntsThePlayer( const SOLDIERTYPE* pSoldier );

// the head his corpse gives, 0 if none of his own
UINT16 VRHeadItemOf( ProfileID profile );

// 1.13 treats all terrorists' heads as one item, so one script record takes any; V:R's count too.
BOOLEAN VRIsBountyHead( UINT16 usItem );

void VRSpecialEnemySeesPlayer( SOLDIERTYPE* pViewer );

// Always TRUE: 1.13's own is not run.
BOOLEAN VRMakeRemainingTerroristsTougher( void );

// Always TRUE: 1.13's draw is not run. V:R's wanted men are all in; 1.13's others get no sector.
BOOLEAN VRDecideActiveWantedMen( void );

// For a test. iList: 0 V:R's wanted men, 1 Kingpin's hitmen; FALSE past the end.
BOOLEAN VRBossListEntry( INT32 iList, INT32 iPlace, ProfileID* pProfile );

// TRUE for a hunter who comes to talk, not to attack: Iggy (VRIggy.h).
BOOLEAN VRHunterWalksUpToTalk( SOLDIERTYPE* pSoldier );

// Just before the conversation opens: Iggy's or Bubba's meeting starts here if the player is quicker.
void VRNeutralCharacterAddressed( SOLDIERTYPE* pSoldier );

#endif
