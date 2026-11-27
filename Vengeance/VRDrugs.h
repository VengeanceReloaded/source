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

#include "types.h"
#include "FileMan.h"

class SOLDIERTYPE;

// ApplyDrugs_New (Tactical/Drugs And Alcohol.cpp): a drug brings this disability
// for this many turns. TRUE if V:R's list has taken it; FALSE if 1.13's own place
// is the one for it.
BOOLEAN VRDrugDisabilityTaken( SOLDIERTYPE* pSoldier, UINT8 ubDisability, FLOAT dTurns );

// HandleEndTurnDrugAdjustments_New (the same file): the list runs down by one.
// TRUE if something in it still lasts.
BOOLEAN VRDrugDisabilitiesWearOff( SOLDIERTYPE* pSoldier );

// DoesMercHaveDisability (the same file): TRUE if the list holds this disability.
BOOLEAN VRHasDrugDisability( const SOLDIERTYPE* pSoldier, UINT8 ubDisability );

// TacticalCreateSoldier (Tactical/Soldier Create.cpp): a new soldier takes this
// place in the soldier table.
void VRSoldierTakesSlot( UINT16 usSoldierID );

// Turns left of a disability in the list; 0 if it is not there.
UINT16 VRDrugDisabilityTurns( const SOLDIERTYPE* pSoldier, UINT8 ubDisability );

// V:R's own block of the save game (VRSaveGame.h).
BOOLEAN VRSaveDrugLists( HWFILE hFile );
BOOLEAN VRLoadDrugLists( CHAR8** ppBuffer );

#endif
