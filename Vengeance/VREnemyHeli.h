#ifndef VR_ENEMY_HELI_H
#define VR_ENEMY_HELI_H

// The enemy helicopters' bases (1.13's Strategic/ASD.cpp): Burton Airport (N3) with two helicopters; once
// the player takes it, the Airfield N16 with one. If the enemy retakes N3, it buys there again.
// Helicopters and their fuel come to the base in use; jeeps, tanks and robots still by N3 only.
// N3's parking tiles belong to the first two list places, so N16's helicopters get later ones.
//
// Mod_Settings.ini, [Enemy Heli]; defaults:
// ENEMYHELI_SECOND_BASE_X = 16, ENEMYHELI_SECOND_BASE_Y = 14		(X = 0: no second base)
// ENEMYHELI_SECOND_BASE_PARKPOSITION = 11277						(-1: not drawn)

#include "types.h"

#define VR_NO_HELI_BASE		-1

// after 1.13's own of the section
void	VRLoadEnemyHeliBase( void );
// sector of the base in use, or VR_NO_HELI_BASE
INT32	VREnemyHeliBase( void );
// one of the two bases, whoever holds it
BOOLEAN	VREnemyHeliIsBase( INT32 iSector );
BOOLEAN	VREnemyHeliIsSecondBase( INT32 iSector );
// 0 for any other sector
INT32	VREnemyHeliMax( INT32 iSector );
// iHeli: place in the list; iHome: its home; -1: no tile
INT32	VREnemyHeliParkTile( INT32 iSector, INT32 iHeli, INT32 iHome );
// by 1.13's supply sector, or the second base while in use
BOOLEAN	VREnemyFuelArrives( void );

#endif
