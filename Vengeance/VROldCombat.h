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
// hearing aid at least moderately, flashes a locator over him for one turn of its animation; a noise without a maker shows 1.13's
// locator at the spot. Replaces 1.13's locator for very loud noises heard with a hearing aid.
// Unlike old V:R, only these locators are drawn over unseen soldiers.
//
// Tank wreck lights (always on, as in old V:R): at night a destroyed tank on the ground lights its tile,
// radius 2, after 60 minutes radius 1; gone at daybreak. A light effect, set at each end of turn, so it
// keeps across saves and sector changes without a save of its own.
//
// Flashbang protection (always on, as in old V:R): a face item with a bright-light bonus keeps a flashbang
// from blinding, in place of 1.13's single SUNGOGGLES item (212, Combat Goggles in V:R's data); ear gear,
// a face item with a hearing bonus or a walkman, keeps it from deafening. Unlike old V:R only face items
// count for the ears (old V:R also counted a talisman in the hand), and one whose ears are protected is
// still blinded when he faces the flash (old V:R let him off altogether).
//
// Attached explosives (with 1.13's ALLOW_EXPLOSIVE_ATTACHMENTS): a rubber band or string on any grenade,
// and on the band a second grenade, or anything that stands for one (alcohol, gas, marbles); duct tape on
// any bomb, and any grenade or bomb on duct tape; any tripwire-activated item on a tripwire, but not a
// tripwire. String now binds like a rubber band and tape. Only a normal blast sets off what is bound to
// it (1.13 also counts stun grenades and flashbangs). Under the new attachment system these items get
// the default attachment slots for it. What goes off and how is 1.13's.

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

// DetermineFlashbangEffect: FIRE_WEAPON_* or 0.
UINT8 VRFlashbangEffect( SOLDIERTYPE* pSoldier, INT8 bNumTurns, BOOLEAN fInBuilding );
// SoldierTakeDamage, FIRE_WEAPON_BLINDED: blinds as 1.13's blinded-and-deafened case does.
void VRFlashBlind( SOLDIERTYPE* pSoldier, UINT16 usWeaponIndex, INT32 sLocationGrid );

// ValidAttachment: TRUE if the rule above lets it on.
BOOLEAN VRExplosiveAttachment( UINT16 usAttachment, UINT16 usItem );
// SetAttachmentSlotsFlag: slot classes the rule above adds to an item.
UINT64 VRExplosiveAttachmentSlots( UINT16 usItem );

// For the test steps.
BOOLEAN VRNoiseLocatorOn( SoldierID ubID );

#endif
