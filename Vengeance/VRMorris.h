#ifndef VR_MORRIS_H
#define VR_MORRIS_H

// Morris and the execution in I10, as Andrzej designed the scene on 28 and 29
// November 2026 ("So we clearly enter the map during firing squad, led by Morris,
// executing some innocent civvies."; docs/decisions.md has the whole of it).
//
// Deputy Commander Morris (profile 641) is one of V:R's wanted men. He is hostile
// from the start and fights beside his soldiers; he does not walk up to the squad.
//
// THE EXECUTION runs once, the first time the squad is in I10, in real time:
//
//   - The map of I10 has Morris, three soldiers in a line beside him and three places
//     at the wall, nine tiles in front of the soldiers. The scene brings three
//     prisoners in at those places: unarmed civilians who are nobody's enemy, so no
//     fight starts over them. (The map has them as militia, the only militia it has;
//     the game does not fill the map's own militia places in this sector, and the
//     scene reads them for body and clothes.) The player is shown Morris, the
//     soldiers and the prisoners.
//   - While it runs the rest of the camp stands still, and the shots of the firing
//     squad are heard by nobody: "guys from across the settlement were running
//     towards execution" was what Andrzej did not want.
//   - The squad comes into I10 in plain sight of the camp (seen in the game on 29
//     November: the fight began before the first shot). So the fight is held while
//     the scene runs: the camp is busy with the execution and nobody reacts to the
//     squad, from the moment the sector is loaded until the scene is over. The hold
//     ends at once when a merc fires or hurts someone (the squad then has the first
//     turn) or comes within eight tiles of Morris, the soldiers or the prisoners
//     (the camp has it). This hold is the code session's answer to what the game
//     showed, not something Andrzej asked for in these words.
//   - Morris says "This is where you die." Then the soldiers fire one after another,
//     each at the prisoner in front of him. A prisoner who is hit dies, whatever the
//     wound ("Each hit prisoner dies automatically."). The last one only falls;
//     Morris walks over and finishes him with his pistol.
//   - Then everyone is on his own again.
//
// THE RESCUE ("we would like to be able to save the men, but only if it doesn't mess
// with initial proposed flow. It needs to feel organic."): the player keeps control
// throughout. A soldier of the firing squad who is hit or killed before his shot does
// not fire it. When a fight starts before the end, the scene is over: every soldier
// of the squad whose prisoner still stands shoots him first, on his own turn, unless
// he has been hit; Morris no longer walks over. A prisoner who is alive when the
// sector is won is saved: every town's loyalty rises a little for each, and they
// leave.
//
// HIS LINES come from his own line file (NPCData\641.EDT, NPC_Speech\641_nnn),
// without the talk panel, in two ways. Above his head, as soldiers' shouts are
// shown: the opening at the wall (15), and in a fight a line for the moment: missed
// (5, 7), when he hits a merc (11, 10, 6, 15, 9), when he kills one (13); none of
// these is said while somebody speaks with a face. With his portrait beside the
// view, text and recording, in turn with whatever else is being said (Andrzej,
// 29 November 2026: "it appeared without portraits for either one, and was
// overlapping with other faced quotes being said"): his greeting the first time he
// sees a merc once the execution is over (14), and his answer to Ilya (1). The
// first time Ilya, on the team, sees him, Ilya says his line 25 through his own
// face and Morris answers. The scene itself waits, up to eight seconds, for the
// squad's own lines on arriving to end.
//
// Facts: 628 where the execution stands (0 not begun, 1 running, 2 over), 629 Morris
// has greeted the squad, 630 Ilya has had his word.
//
// The places are those of V:R's map of I10 and are written out in the .cpp: if the
// map changes there, the scene has to follow.

#include "types.h"

class SOLDIERTYPE;

#include "Overhead Types.h"	// SoldierID; after the line above, which is how V:R's files name the class

// Every tactical tick (through VRStory.h, beside Iggy's meeting).
void VRMorrisTick( void );

// RTHandleAI and TurnBasedHandleNPCAI (TacticalAI): a character is about to decide
// what to do. TRUE: the scene has decided for him (also: he is to stand still).
BOOLEAN VRMorrisAIOrders( SOLDIERTYPE* pSoldier );

// MakeNoise (Tactical/opplist.cpp). TRUE: nobody hears this one.
BOOLEAN VRMorrisMutesNoise( SoldierID ubNoiseMaker, UINT8 ubNoiseType );

// EnterCombatMode (Tactical/Overhead.cpp). TRUE: no turn-based fight starts now.
BOOLEAN VRMorrisHoldsFight( void );

// SOLDIERTYPE::SoldierTakeDamage (Tactical/Soldier Control.cpp): the life a wound is
// about to take, as the scene has it. ubReason is one of TAKE_DAMAGE_...
INT16 VRMorrisLifeLoss( SOLDIERTYPE* pVictim, INT16 sLifeDeduct, UINT8 ubReason, SoldierID ubAttacker );

// Entering a sector (Strategic/strategicmap.cpp), where the game fills the militia
// places of the map itself: how many of them it may fill.
UINT8 VRMorrisMapMilitia( UINT8 ubMaxNum );

// PossiblyStartEnemyTaunt (Tactical/Civ Quotes.cpp). TRUE: the character has lines
// of his own for such moments and 1.13's taunts are not looked at. iTauntType is a
// TAUNTTYPE; ubTarget is whom the moment is about (who shot, who was hit).
BOOLEAN VRMorrisTaunts( SOLDIERTYPE* pSoldier, INT32 iTauntType, SoldierID ubTarget );

// A soldier has caught sight of one of the player's (through VRStory.h).
void VRMorrisSeesPlayer( SOLDIERTYPE* pViewer );

// The player has won a sector (through VRStory.h).
void VRMorrisVictoryInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ );

// For the test log (VRTest.cpp, step "morris"): where the scene stands, Morris, and who is on the six places.
void VRMorrisReport( CHAR8* pText, UINT32 uiSize );

#endif
