#ifndef VR_ENEMY_HELI_H
#define VR_ENEMY_HELI_H

// The bases of the enemy's helicopters (1.13's Strategic/ASD.cpp).
//
// 1.13 has one base, Burton Airport (N3) in V:R, with two helicopters. In V:R Tracona's airport, the Airfield N16, takes
// over with one helicopter once the player has taken Burton Airport; it is not used from the start (Andrzej, 19 December
// 2026: "1. Takes over."). With neither airport in the enemy's hands there are no helicopters.
//
// - New helicopters, and the fuel for them, come to the base in use; jeeps, tanks and robots still come by N3 only.
// - A helicopter in the air when its base falls flies to the base in use if there is room for it there and its fuel
//   lasts; otherwise the enemy has lost it.
// - If the enemy takes Burton Airport back, it buys there again, two helicopters in all; one at Tracona's stays there.
// - Burton's parking tiles belong to the first two places of the list of helicopters, as in 1.13. A helicopter bought for
//   Tracona's airport gets a later place, so that those captured at Burton stay where they stand.
//   One that moves from Tracona's to Burton takes one of the first two places again.
//
// Mod_Settings.ini, [Enemy Heli]; without the keys V:R's values hold:
//   ENEMYHELI_SECOND_BASE_X = 16, ENEMYHELI_SECOND_BASE_Y = 14		(X = 0: no second base)
//   ENEMYHELI_SECOND_BASE_PARKPOSITION = 11277						(-1: not drawn)

#include "types.h"

#define VR_NO_HELI_BASE		-1

// read the settings (Ja2/GameSettings.cpp, after 1.13's own of the section)
void	VRLoadEnemyHeliBase( void );
// the sector of the base in use now, or VR_NO_HELI_BASE
INT32	VREnemyHeliBase( void );
// is this one of the two bases, whoever holds it
BOOLEAN	VREnemyHeliIsBase( INT32 iSector );
BOOLEAN	VREnemyHeliIsSecondBase( INT32 iSector );
// how many helicopters the base is meant for (0 for any other sector)
INT32	VREnemyHeliMax( INT32 iSector );
// the tile where a helicopter (its place in the list, its home) stands at this base, or -1
INT32	VREnemyHeliParkTile( INT32 iSector, INT32 iHeli, INT32 iHome );
// does fuel bought by the enemy arrive: by 1.13's supply sector, or by the second base while that one is in use
BOOLEAN	VREnemyFuelArrives( void );

#endif
