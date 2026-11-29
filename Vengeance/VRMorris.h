#ifndef VR_MORRIS_H
#define VR_MORRIS_H

// Morris and the execution in I10, as Andrzej designed the scene on 28 and 29
// November 2026 ("So we clearly enter the map during firing squad, led by Morris,
// executing some innocent civvies."; docs/decisions.md has the whole of it).
//
// Deputy Commander Morris (profile 641) is one of V:R's wanted men. He is hostile
// from the start and fights beside his soldiers; he does not walk up to the squad.
//
// THE FIRING SQUAD WAITS, as Andrzej changed the scene on 29 November 2026 ("our
// three civvies are awaiting execution, but are not instantly killed"; "Idea is that
// we need to sneak up on the firing squad, or snipe them from afar."):
//
//   - The map of I10 has Morris, three soldiers in a line beside him and three places
//     at the wall, nine tiles in front of the soldiers. When the sector is loaded the
//     scene brings three prisoners in at those places: unarmed civilians who are
//     nobody's enemy, so no fight starts over them. (The map has them as militia, the
//     only militia it has; the game does not fill the map's own militia places in this
//     sector, and the scene reads them for body and clothes.) The three soldiers have
//     their weapons raised at them from the start ("bonus if our 3 shooter are already
//     aiming their guns at the civvies") and, like Morris, keep their places. The rest
//     of the camp goes about its day. Nobody is shown to the player who is not seen.
//   - This lasts for as long as the camp does not know of the squad, also when the
//     squad leaves the sector and comes back.
//
// NOTICED ("if we get spotted, the execution begins, uninterruptable"; asked what
// spotted means: "Enemies alerted to your presence."): the moment a soldier of the
// camp knows of the squad, by seeing a merc or by being put on alert (a shot or an
// explosion heard, shot at, told by another), the squad has one turn (Andrzej,
// 29 November 2026: "To consider: give one turn after being spotted before execution
// starts.", and to how it would be built: "Sounds good."): a turn-based fight begins
// with the squad's turn; Morris and the firing squad keep their places through it;
// a hit on one of them in that turn calls the execution off as before.
//
// THE EXECUTION: when that turn ends without such a hit, the execution is carried
// out before the army has its turn, outside the fight's turns, in real time, once:
//
//   - The player's controls are locked ("Uninterruptable means watch timer active."),
//     the mercs stop, the view goes to the wall and the cast is shown.
//   - No turn-based fight starts, the rest of the camp stands still, and the shots of
//     the firing squad are heard by nobody: "guys from across the settlement were
//     running towards execution" was what Andrzej did not want.
//   - Morris says "This is where you die." Then the soldiers fire one after another,
//     each at the prisoner in front of him. A prisoner who is hit dies, whatever the
//     wound ("Each hit prisoner dies automatically."). The last one only falls;
//     Morris walks over and finishes him with his pistol.
//   - Then the fight goes on with the army's turn.
//
// CALLED OFF ("if we get spotted, but as a result of messing up a sequence (e.g. shot
// Morris or one of the shooters) then, the execution doesn't begin - they enemies can
// still target civvies, but not instakill them"): a merc's hit on Morris or on a
// soldier of the firing squad, before the camp knows of the squad, ends the scene
// without an execution. A hit on anyone else does not ("Yes, exactly."): if the camp
// comes to know of the squad by it, the execution is carried out. A merc's shot is
// judged when its bullet has landed, since the shot is heard first. From then on the
// prisoners are on the player's side and the army's opponents like anyone else; a
// wound is a wound; they stay at the wall. (That they stay, the judging of a shot
// and the side are this code's choices, not Andrzej's words.)
//
// THE RESCUE ("we would like to be able to save the men, but only if it doesn't mess
// with initial proposed flow. It needs to feel organic."): a prisoner who is alive
// when the sector is won is saved: every town's loyalty rises a little for each, and
// they leave.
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
// face and Morris answers. Neither is said while the firing squad waits unseen or
// while the execution is carried out.
//
// Facts: 628 where the execution stands (0 the squad has never been in I10, 3 the
// firing squad waits, 4 the camp knows of the squad and the squad has its one turn,
// 1 the execution is being carried out, 2 over), 629 Morris has greeted the squad,
// 630 Ilya has had his word.
//
// The places are those of V:R's map of I10 and are written out in the .cpp as column
// and row of the map at its first size, 160 by 160. An enlarged map has the old one
// in its centre, and the places follow the map's size; if the camp itself is moved
// on the map, the scene has to follow.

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

// EnterCombatMode (Tactical/Overhead.cpp) and three more places. TRUE: no turn-based fight starts now.
BOOLEAN VRMorrisHoldsFight( void );

// EndTurn (Tactical/TeamTurns.cpp). TRUE: the squad's one turn after being noticed is over and the
// execution is carried out now, outside the fight's turns; the army has its turn afterwards.
BOOLEAN VRMorrisTurnEnds( UINT8 ubNextTeam );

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
