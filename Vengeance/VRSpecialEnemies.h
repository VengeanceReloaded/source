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
// On 27 November 2026 Andrzej asked for all of it back ("they should preserve their
// functionality from before shift"), and for two days Iggy and Morris were also
// hitmen wherever 1.13 asks, with the hitmen's disguise, a place on Kingpin's list
// and his contract. On 29 November he took the role away again: "Morris is not a
// hitman then. He just occupied on of their slots, but not anymore. This applies to
// all the other new characters", "Yes, Iggy also shouldn't be a hitman. Jim, Jack and
// Ray back. Equipment means equipment they come with, in their inventory, not the
// upgrade mechanic." So:
//   - None of the three is one of Kingpin's hitmen. Kingpin's list is 1.13's six
//     again (Jim, Jack, Olaf, Ray, Olga, Tyrone), with 1.13's own code for the
//     better gear when one of them dies and for the contract.
//   - Walking up to the squad is a rule of its own here ("hunts the player"), and
//     Iggy and Morris keep it: Iggy's meeting begins that way (VRIggy.h).
//   - V:R has a list of wanted men of its own: Mendax, Slay, the Dentist and
//     Morris, the same four whose files the laptop gets ("it has to by synced with
//     what the laptop says. Morris should be on both."). 1.13's Annie, Chris and
//     Tiffany are off it ("Canonically all the wanted men except Slay died in
//     vanilla game, hence the replacements"), and with T-Rex and the Druggist they
//     are given no sector at the start of a game, so they are nowhere in V:R's
//     world. Carmen counts four heads to come.
//   - No better gear when a wanted man dies: "Gear upgrades should be disabled, and
//     wanted men should always use their predefined equipment."
//
// Three of them leave a head that can be handed in for a bounty, as 1.13's
// terrorists do: the Dentist (the item that was T-Rex's head), Mendax and Morris
// (items of V:R's own).
//
// Bubba, the prison boss of Tixa (VRBubba.h), has been on the list since 16 December 2026, with the
// bosses' combat bonuses while he is the invaders' man and none once he has come over to the player
// (Andrzej, 15 December 2026, answering "bonuses while he is an enemy, none once he joins": "5a"). A
// hired Iggy, who has no such rule, keeps the bonuses: 1.13 asks for them by profile, whatever the team.
//
// To make another character a special enemy, add a row to the table in the .cpp.

#include "types.h"

class SOLDIERTYPE;

// What a special enemy has besides the combat bonuses, which all of them get.
enum VRSpecialEnemyRule
{
	VR_SPECIAL_HOSTILE_FROM_START	= 0x01,	// never neutral, like 1.13's Warden
	VR_SPECIAL_HUNTS_THE_PLAYER		= 0x02,	// walks up to the nearest merc and turns hostile there, like Kingpin's hitmen
	VR_SPECIAL_ONLY_AS_ENEMY		= 0x04,	// the combat bonuses only while he is not on the player's side: not hired, not a merc for hire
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

// MakeRemainingTerroristsTougher (Tactical/Soldier Profile.cpp): in V:R nobody gets
// better gear when a wanted man dies. Always TRUE: 1.13's own is not run.
BOOLEAN VRMakeRemainingTerroristsTougher( void );

// DecideActiveTerrorists (Tactical/Soldier Profile.cpp), at the start of a game: V:R's
// wanted men are all in it and have their homes; 1.13's others get no sector. Always
// TRUE: 1.13's draw is not run.
BOOLEAN VRDecideActiveWantedMen( void );

// For a test: the two lists. piList 0 is V:R's wanted men, 1 Kingpin's hitmen (1.13's
// own); FALSE when iPlace is past the end.
BOOLEAN VRBossListEntry( INT32 iList, INT32 iPlace, ProfileID* pProfile );

// One who hunts the player walks up to talk, not to turn on the squad: Iggy
// (VRIggy.h). DecideActionNamedNPC (TacticalAI/DecideAction.cpp), where 1.13 puts a
// hitman, and V:R a hunter, who has come near on its hostile-or-say-quote list.
BOOLEAN VRHunterWalksUpToTalk( SOLDIERTYPE* pSoldier );

// The player addresses a neutral character (SOLDIERTYPE::PlayerSoldierStartTalking,
// Tactical/Soldier Control.cpp), just before the conversation opens: Iggy's one
// conversation begins here if the player is quicker than he, and Bubba's (VRBubba.h).
void VRNeutralCharacterAddressed( SOLDIERTYPE* pSoldier );

#endif
