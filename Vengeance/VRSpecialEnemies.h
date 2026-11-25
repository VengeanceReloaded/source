#ifndef VR_SPECIAL_ENEMIES_H
#define VR_SPECIAL_ENEMIES_H

// V:R's special enemies: named characters who fight as bosses.
//
// The old V:R executable had no list of them. It put each boss into the slot of a
// 1.13 character whose code did what the boss needed:
//
//   Dentist and Mendax sat in the slots of two terrorists (T-Rex, the Druggist),
//   Iggy, Morris and Colonel Ayala in the slots of three of Kingpin's hitmen.
//
// Those slots are on 1.13's list of "special NPCs", who get combat bonuses scaled by
// SPECIAL_NPCS_STRONGER in Ja2_Options.ini: more action points, damage resistance,
// a better chance to hit, and more experience for the merc who kills one. The
// hitmen's slots also brought the hitmen's behaviour: such a character walks up to
// the nearest merc and turns hostile when he is close. For the Colonel the old
// executable switched that off and made him hostile from the moment he appears.
//
// The bosses now have numbers of their own (VRProfiles.h), and the slots are 1.13's
// characters again. This list gives each boss what he took from his old slot, and
// nothing else of it: no disguise, no part in Kingpin's contract killings, and the
// other bosses no longer get better gear when one of them dies.
//
// Three of them leave a head that can be handed in for a bounty, as 1.13's
// terrorists do: the Dentist (the item that was T-Rex's head), Mendax and Morris
// (items of V:R's own).
//
// To make another character a special enemy, add a row to the table in the .cpp.

#include "types.h"

class SOLDIERTYPE;

// What a special enemy has besides the combat bonuses, which all of them get.
enum VRSpecialEnemyRule
{
	VR_SPECIAL_HOSTILE_FROM_START	= 0x01,	// never neutral, like 1.13's Warden
	VR_SPECIAL_HUNTS_THE_PLAYER		= 0x02,	// walks up to the nearest merc and turns hostile there, like Kingpin's hitmen
};

BOOLEAN VRIsSpecialEnemy( ProfileID profile );

// For 1.13's six lists of special NPCs (Tactical/Soldier Control.cpp, Weapons.cpp,
// Overhead.cpp), each a switch over the profile: a V:R special enemy counts as one
// of 1.13's there. Any other profile comes back unchanged.
ProfileID VRCombatRulesProfile( ProfileID profile );

// TacticalCreateSoldier (Tactical/Soldier Create.cpp): a civilian who is not neutral
// when he is created.
BOOLEAN VRIsHostileFromStart( ProfileID profile );

// DecideActionNamedNPC (TacticalAI/DecideAction.cpp), where 1.13 asks IsAssassin().
// (1.13 asks the same when a character arrives at a new tile, but that code is
// switched off in favour of a script, Overhead.lua, whose block for it does not work.)
BOOLEAN VRHuntsThePlayer( const SOLDIERTYPE* pSoldier );

// DecapitateCorpse (Tactical/Rotting Corpses.cpp): the head a corpse of this character
// gives, or 0 if he is not a special enemy with a head item of his own. 1.13 names
// its terrorists' heads there by profile number.
UINT16 VRHeadItemOf( ProfileID profile );

// NPCConsiderReceivingItemFromMerc (TacticalAI/NPC.cpp): 1.13 treats the heads of its
// terrorists as one and the same item when a character is handed one, so that one
// script record takes any of them. TRUE if the item is such a head of V:R's.
BOOLEAN VRIsBountyHead( UINT16 usItem );

// A soldier has caught sight of the squad (through VRStory.h): a hunter goes after it.
void VRSpecialEnemySeesPlayer( SOLDIERTYPE* pViewer );

#endif
