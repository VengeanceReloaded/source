#ifndef VR_OLD_COMBAT_H
#define VR_OLD_COMBAT_H

// Small combat and interface rules of old V:R that 1.13 never took, rewritten on current 1.13.
//
// Bullets chip weak structures (TOTAL_DESTRUCTION, default TRUE): any bullet, not only 1.13's
// anti-materiel ones, may damage a structure whose material armour is under 75, if what is left of its
// impact is over half that armour, with a chance of 20 + 20 x impact / armour per cent. The damage and
// what follows (roofs, rubble, items inside) are 1.13's anti-materiel rule.
//
// Noise locator (SHOW_NOISE_LOCATOR, default TRUE): a merc who hears an unseen soldier, loudly or with a
// hearing aid at least moderately, flashes a short locator over him; a noise without a maker shows 1.13's
// locator at the spot. Replaces 1.13's locator for very loud noises heard with a hearing aid.
// Unlike old V:R, only these locators are drawn over unseen soldiers.
//
// Tank wreck lights (always on, as in old V:R): at night a destroyed tank on the ground lights its tile,
// radius 2, after 60 minutes radius 1; gone at daybreak. A light effect, set at each end of turn, so it
// keeps across saves and sector changes without a save of its own.

#include "types.h"

class SOLDIERTYPE;
struct TAG_STRUCTURE;

#include "Overhead Types.h"	// SoldierID; must follow the lines above

// Bullets: the impact passed to DamageStructure for a bullet that is not anti-materiel; 0: none.
INT32 VRGunfireStructureImpact( TAG_STRUCTURE* pStructure, INT32 iImpactLeft );

// Noise locator. TRUE if it handled the noise (1.13's hearing-aid locator then stays off).
BOOLEAN VRNoiseLocator( SOLDIERTYPE* pListener, SoldierID ubNoiseMaker, INT32 sGridNo, INT8 bLevel, UINT8 ubVolumeIndex );
// DrawSelectedUIAboveGuy, for a soldier the player does not see.
void VRDrawLocatorOverUnseen( SOLDIERTYPE* pSoldier );

// HandleTacticalEndTurn
void VRTankWreckLights( void );

#endif
