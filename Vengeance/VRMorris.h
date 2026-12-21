#ifndef VR_MORRIS_H
#define VR_MORRIS_H

// Morris (profile 641) and the execution in I10. A firing squad aims at three prisoners until the
// camp knows of the player's squad. The player then has one turn; a hit on Morris or the firing
// squad calls the execution off, otherwise it runs in real time with the controls locked, before
// the army's turn. Prisoners alive when the sector is won are saved and raise loyalty.
//
// Facts: 628 the execution (0 never in I10, 3 waiting, 4 noticed, 1 running, 2 over),
// 629 Morris has greeted the squad, 630 Ilya has spoken to him.
//
// Trap: the places are hard-coded in the .cpp and must follow if the camp moves on the map.

#include "types.h"

class SOLDIERTYPE;

#include "Overhead Types.h"	// SoldierID; must follow the line above

// every tactical tick
void VRMorrisTick( void );

// TRUE: the scene has decided for him, or he is to stand still
BOOLEAN VRMorrisAIOrders( SOLDIERTYPE* pSoldier );

// TRUE: nobody hears it
BOOLEAN VRMorrisMutesNoise( SoldierID ubNoiseMaker, UINT8 ubNoiseType );

// TRUE: no turn-based fight may start
BOOLEAN VRMorrisHoldsFight( void );

// TRUE: the execution runs now, outside the turns; the army's turn comes after it
BOOLEAN VRMorrisTurnEnds( UINT8 ubNextTeam );

// returns the life the wound takes; ubReason is a TAKE_DAMAGE_...
INT16 VRMorrisLifeLoss( SOLDIERTYPE* pVictim, INT16 sLifeDeduct, UINT8 ubReason, SoldierID ubAttacker );

// how many of the map's own militia places the game may fill
UINT8 VRMorrisMapMilitia( UINT8 ubMaxNum );

// TRUE: skip 1.13's taunts. iTauntType is a TAUNTTYPE; ubTarget: who shot or was hit.
BOOLEAN VRMorrisTaunts( SOLDIERTYPE* pSoldier, INT32 iTauntType, SoldierID ubTarget );

void VRMorrisSeesPlayer( SOLDIERTYPE* pViewer );

void VRMorrisVictoryInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ );

// test step "morris"
void VRMorrisReport( CHAR8* pText, UINT32 uiSize );

#endif
