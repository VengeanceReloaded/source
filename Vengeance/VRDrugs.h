#ifndef VR_DRUGS_H
#define VR_DRUGS_H

// What V:R's drugs do that 1.13's cannot.
//
// Several drug disabilities at a time: 1.13 keeps one per soldier, V:R lists the others. The list belongs
// to a soldier slot and is not kept for the army and civilians of an unloaded sector.
//
// <delay> in DRUG_EFFECT and DISABILITY_EFFECT (Drugs.xml): the soldier's turns before an effect starts.
// Chance and size are fixed when the drug is taken. A crash is an effect of the same kind and opposite
// sign, delayed by the boost's length; it waits until the boost has run out.
//
// New kinds of effect, from the top of 1.13's table of twenty down. If 1.13 takes one of the numbers, the
// build stops in VRDrugs.cpp; moving V:R's needs a new save version and Drugs.xml renumbered.
// 19 sight: added to the sight range bonus, in an item bonus's unit
// 18 tunnel vision: added to its percentage
// 17 interrupts: added to the interrupt level
// 16 blindness: from the end of the soldier's turn; size unused
// 15 stealth: added to the stealth skill, in percent

#include "types.h"
#include "FileMan.h"

class SOLDIERTYPE;

enum
{
	VR_DRUG_EFFECT_STEALTH = 15,
	VR_DRUG_EFFECT_BLIND = 16,
	VR_DRUG_EFFECT_INTERRUPT = 17,
	VR_DRUG_EFFECT_TUNNELVISION = 18,
	VR_DRUG_EFFECT_SIGHT = 19,

	VR_DRUG_EFFECT_FIRST = VR_DRUG_EFFECT_STEALTH
};

// ApplyDrugs_New: TRUE if V:R's list has taken it; FALSE: use 1.13's own place.
BOOLEAN VRDrugDisabilityTaken( SOLDIERTYPE* pSoldier, UINT8 ubDisability, FLOAT dTurns );

// ApplyDrugs_New, before the others: TRUE if put on the waiting list. dShare: part of the item used, 1.0 all.
BOOLEAN VRDrugEffectStartsLater( SOLDIERTYPE* pSoldier, UINT16 usDelay, UINT8 ubEffect, UINT16 usDuration, INT16 sSize, FLOAT dShare );
BOOLEAN VRDrugDisabilityStartsLater( SOLDIERTYPE* pSoldier, UINT16 usDelay, UINT8 ubDisability, UINT16 usDuration, FLOAT dShare );

// After 1.13's own effects have run down. TRUE if anything still lasts or waits.
BOOLEAN VRDrugsEndTurn( SOLDIERTYPE* pSoldier );

// GetTotalVisionRangeBonus: what a drug adds.
INT16 VRDrugSightRangeBonus( const SOLDIERTYPE* pSoldier );

// GetPercentTunnelVision: ubUsual plus what a drug adds.
UINT8 VRDrugTunnelVision( const SOLDIERTYPE* pSoldier, UINT8 ubUsual );

INT16 VRDrugInterruptModifier( const SOLDIERTYPE* pSoldier );

// In percent of the stealth skill.
INT32 VRDrugStealthModifier( const SOLDIERTYPE* pSoldier );

// DoesMercHaveDisability: TRUE if the list holds it.
BOOLEAN VRHasDrugDisability( const SOLDIERTYPE* pSoldier, UINT8 ubDisability );

// TacticalCreateSoldier: a new soldier takes this slot.
void VRSoldierTakesSlot( UINT16 usSoldierID );

// 0 if it is not in the list.
UINT16 VRDrugDisabilityTurns( const SOLDIERTYPE* pSoldier, UINT8 ubDisability );

// For tests: returns how many wait; with iPlace below that, the entry is written out.
INT32 VRWaitingDrugEffects( const SOLDIERTYPE* pSoldier, INT32 iPlace, BOOLEAN* pfDisability, UINT8* pubWhich, UINT16* pusTurnsToGo, UINT16* pusDuration, INT16* psSize );

BOOLEAN VRSaveDrugLists( HWFILE hFile );
BOOLEAN VRLoadDrugLists( CHAR8** ppBuffer );
BOOLEAN VRSaveWaitingDrugEffects( HWFILE hFile );
BOOLEAN VRLoadWaitingDrugEffects( CHAR8** ppBuffer );

#endif
