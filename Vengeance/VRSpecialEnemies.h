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
// characters again. This list gives each boss what he took from his old slot.
//
// Since 27 November 2026 that is all of it (Andrzej: "they should preserve their
// functionality from before shift"):
//   - Iggy and Morris are hitmen wherever 1.13 asks IsAssassin(), as they were in
//     the slots of Jim and Jack: they come disguised (with ASSASSINS_DISGUISED and
//     the new traits), and everything else 1.13 does for a hitman applies to them.
//     The Colonel is not one; the old executable had excepted his slot.
//   - Better gear when a slot-mate dies. 1.13 has two lists for that, its six
//     wanted men and Kingpin's six hitmen; in V:R they read
//       Mendax, Slay, Annie, Chris, Tiffany, the Dentist    and
//       Iggy, Morris, Olaf, the Colonel, Olga, Tyrone,
//     with V:R's numbers where the bosses' old slots were. When one of a list
//     dies, the others of it get a grenade or, later, a rocket launcher. The
//     Colonel's death does not count for it, as in the old executable.
//   - Kingpin's contract: the hitman it sends to the town the player enters is
//     chosen from the second list, so it can be Iggy or Morris, each for the
//     towns of his old slot. Only a hitman without a home sector is sent, and
//     Iggy and Morris have theirs, so this did not happen in the old game either
//     unless one of them had lost it.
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
	VR_SPECIAL_IS_HITMAN			= 0x04,	// a hitman wherever 1.13 asks IsAssassin(): the disguise and the rest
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

// SOLDIERTYPE::IsAssassin (Tactical/Soldier Control.cpp): TRUE for a boss who is a
// hitman as the character in his old slot was.
BOOLEAN VRIsHitman( ProfileID profile );

// MakeRemainingTerroristsTougher, MakeRemainingAssassinsTougher and DecideOnAssassin
// (Tactical/Soldier Profile.cpp): V:R's copies of them, over V:R's two lists.
// Always TRUE: 1.13's own are not run.
BOOLEAN VRMakeRemainingTerroristsTougher( void );
BOOLEAN VRMakeRemainingAssassinsTougher( void );
BOOLEAN VRDecideOnAssassin( void );

// A character has died (through VRStory.h): if he is a boss whose old slot made the
// others of his list tougher, they are.
void VRBossDied( ProfileID profile );

// For a test: V:R's two lists. piList 0 is the wanted men, 1 the hitmen; FALSE
// when iPlace is past the end.
BOOLEAN VRBossListEntry( INT32 iList, INT32 iPlace, ProfileID* pProfile );

// One of them walks up to talk, not to turn on the squad: Iggy (VRIggy.h).
// DecideActionNamedNPC (TacticalAI/DecideAction.cpp), where 1.13 puts a hitman who has
// come near on its hostile-or-say-quote list, and SOLDIERTYPE::PlayerSoldierStartTalking
// (Tactical/Soldier Control.cpp), where it does the same to one the player addresses.
BOOLEAN VRHitmanWalksUpToTalk( SOLDIERTYPE* pSoldier );
BOOLEAN VRHitmanTalksWhenAddressed( SOLDIERTYPE* pSoldier );

#endif
