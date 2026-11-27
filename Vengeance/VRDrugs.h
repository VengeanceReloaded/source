#ifndef VR_DRUGS_H
#define VR_DRUGS_H

// What V:R's drugs do that 1.13's cannot.
//
// --- several disabilities from drugs at a time ---------------------------------------------
//
// In the old V:R executable each disability a drug could bring (psychosis,
// nervousness, claustrophobia, heat intolerance, fear of insects, forgetfulness)
// was a kind of drug of its own with its own clock, so a merc could be under
// several at once: the Flu Vaccine gives five, the fries three.
//
// 1.13 keeps one drug disability per soldier (DRUGS::drugdisability in
// Tactical/Soldier Control.h); a drug that brings a different one replaces it.
// V:R leaves that one place as it is and keeps the others in a list of its own:
//   - A disability from a drug goes into 1.13's place if that is empty or already
//     holds the same one, as in 1.13. If another one is there, it goes into V:R's
//     list. One that is already in the list is lengthened there.
//   - Every disability in the list runs down by one each time 1.13's own does, and
//     counts while it lasts wherever the game asks whether a merc has a disability
//     (DoesMercHaveDisability).
//   - The list belongs to a place in the soldier table and is emptied when a new
//     soldier takes the place. It is saved with the game (V:R save version 9).
//     Like 1.13's own drug values it is not kept for the army and the civilians of
//     a sector that is unloaded.
//
// Personalities from drugs stay as 1.13 has them, one at a time: the old V:R had
// none, and 1.13's alcohol rolls for twelve of them, some of which contradict each
// other.
//
// The data has to name all of a drug's disabilities for this to show: one
// DISABILITY_EFFECT each in Drugs.xml, which 1.13 reads as a list already.
//
// --- effects that start later, and the crash after a boost ---------------------------------
//
// In the old V:R executable a drug's effect seeped in, wore off, and only then
// did its side effect run: the low after adrenaline, the weakness after a
// strength drug. Some things happened at the very end of that: blindness some
// seventeen turns after Occulin, a collapse some sixty turns after the Flu
// Vaccine, and cyanide began to hurt four turns after it was taken.
//
// 1.13 starts every effect of a drug at the moment it is taken, and two effects
// of the same kind taken together are merged into one average, so a boost and its
// crash cannot be written into one drug.
//
// V:R adds one thing to 1.13's Drugs.xml: a <delay> inside DRUG_EFFECT and
// DISABILITY_EFFECT, the number of the soldier's turns before that effect starts
// (none, or 0: at once, as in 1.13).
//   - A delayed effect waits in V:R's list. Its chance is rolled, and its size or
//     length scaled by how much of the item was used, when the drug is taken.
//   - When its turns are up it starts as if a drug with just that effect had been
//     taken then: through 1.13's own rules for an effect of that kind (set, or
//     merged with one that is running), and through the rules above for a
//     disability.
//   - A crash is a second effect of the same kind with the opposite sign and a
//     delay as long as the boost. If the boost is still running when the crash is
//     due (a second dose has lengthened it), the crash waits until the boost has
//     run out: as in the old game, the low begins when the high is over.
//   - Waiting effects belong to a place in the soldier table like the list above,
//     and are saved with the game (V:R save version 10).
//
// --- sight, tunnel vision, blindness, interrupts, stealth ----------------------------------
//
// The old V:R executable had kinds of drug that 1.13 has no effect for: one that
// sharpens the eyes and dulls them afterwards (Occulin), one that narrows the
// field of view, one that blinds for a few turns, one that makes a merc quicker
// or slower to interrupt, and adrenaline made him easier to hear and see.
//
// 1.13 keeps a length and a size for twenty kinds of drug effect and uses nine
// (DRUG_EFFECT_HP to DRUG_EFFECT_WIS, Tactical/Soldier Control.h). V:R takes five
// of the unused ones, from the top down, so that 1.13 can add kinds of its own
// for a long time before the two meet. They are written in Drugs.xml like any
// other effect (<effect>19</effect>, with size, duration, chance and delay), and
// 1.13's own code stores, merges, counts down and saves them. V:R's code only
// says what they do:
//   19  sight          size is added to the sight range bonus, in the same unit as
//                      the bonus of an item (the old game: +10, then -10)
//   18  tunnel vision  size is added to the percentage of tunnel vision (25)
//   17  interrupts     size is added to the interrupt level (+2, then -2)
//   16  blindness      blind while it runs, as after a flash; the size is not used.
//                      It takes hold at the end of the soldier's turn.
//   15  stealth        size is added to the stealth skill, in percent (the old
//                      game: minus three for every AP adrenaline gave)
// If 1.13 ever defines one of these numbers itself, the build stops at the check
// in VRDrugs.cpp; V:R's numbers then move, with a new save version that renumbers
// them in older saves and in Drugs.xml.

#include "types.h"
#include "FileMan.h"

class SOLDIERTYPE;

// V:R's kinds of drug effect, in 1.13's table of twenty (see above)
enum
{
	VR_DRUG_EFFECT_STEALTH = 15,
	VR_DRUG_EFFECT_BLIND = 16,
	VR_DRUG_EFFECT_INTERRUPT = 17,
	VR_DRUG_EFFECT_TUNNELVISION = 18,
	VR_DRUG_EFFECT_SIGHT = 19,

	VR_DRUG_EFFECT_FIRST = VR_DRUG_EFFECT_STEALTH
};

// ApplyDrugs_New (Tactical/Drugs And Alcohol.cpp): a drug brings this disability
// for this many turns. TRUE if V:R's list has taken it; FALSE if 1.13's own place
// is the one for it.
BOOLEAN VRDrugDisabilityTaken( SOLDIERTYPE* pSoldier, UINT8 ubDisability, FLOAT dTurns );

// ApplyDrugs_New, before either of the two above: an effect or a disability of
// the drug has a delay. TRUE if it has been put on the waiting list (dShare is how
// much of the item was used, 1.0 for all of it).
BOOLEAN VRDrugEffectStartsLater( SOLDIERTYPE* pSoldier, UINT16 usDelay, UINT8 ubEffect, UINT16 usDuration, INT16 sSize, FLOAT dShare );
BOOLEAN VRDrugDisabilityStartsLater( SOLDIERTYPE* pSoldier, UINT16 usDelay, UINT8 ubDisability, UINT16 usDuration, FLOAT dShare );

// HandleEndTurnDrugAdjustments_New (the same file), after 1.13's own effects have
// run down by one: the list of disabilities runs down by one, and waiting effects
// come a turn nearer and start when they are due. TRUE if anything still lasts
// or waits.
BOOLEAN VRDrugsEndTurn( SOLDIERTYPE* pSoldier );

// GetTotalVisionRangeBonus (Tactical/Items.cpp): what a drug adds to the sight
// range bonus.
INT16 VRDrugSightRangeBonus( const SOLDIERTYPE* pSoldier );

// GetPercentTunnelVision (the same file): the percentage of tunnel vision with
// what a drug adds to it.
UINT8 VRDrugTunnelVision( const SOLDIERTYPE* pSoldier, UINT8 ubUsual );

// SOLDIERTYPE::GetInterruptModifier (Tactical/Soldier Control.cpp): what a drug
// adds to the interrupt level.
INT16 VRDrugInterruptModifier( const SOLDIERTYPE* pSoldier );

// The stealth of a moving soldier (Tactical/opplist.cpp): what a drug adds to the
// stealth skill, in percent.
INT32 VRDrugStealthModifier( const SOLDIERTYPE* pSoldier );

// DoesMercHaveDisability (the same file): TRUE if the list holds this disability.
BOOLEAN VRHasDrugDisability( const SOLDIERTYPE* pSoldier, UINT8 ubDisability );

// TacticalCreateSoldier (Tactical/Soldier Create.cpp): a new soldier takes this
// place in the soldier table.
void VRSoldierTakesSlot( UINT16 usSoldierID );

// Turns left of a disability in the list; 0 if it is not there.
UINT16 VRDrugDisabilityTurns( const SOLDIERTYPE* pSoldier, UINT8 ubDisability );

// For tests and the log: the waiting effects of a soldier, by place in his list.
// Returns how many there are; with iPlace below that number the entry is written
// out (fDisability: a disability, else one of 1.13's DRUG_EFFECT kinds).
INT32 VRWaitingDrugEffects( const SOLDIERTYPE* pSoldier, INT32 iPlace, BOOLEAN* pfDisability, UINT8* pubWhich, UINT16* pusTurnsToGo, UINT16* pusDuration, INT16* psSize );

// V:R's own blocks of the save game (VRSaveGame.h).
BOOLEAN VRSaveDrugLists( HWFILE hFile );
BOOLEAN VRLoadDrugLists( CHAR8** ppBuffer );
BOOLEAN VRSaveWaitingDrugEffects( HWFILE hFile );
BOOLEAN VRLoadWaitingDrugEffects( CHAR8** ppBuffer );

#endif
