#ifndef VR_GAME_OPTIONS_H
#define VR_GAME_OPTIONS_H

// Options of a V:R game that 1.13 does not have. They are chosen on the start
// screen (Vengeance/VRStartScreen.h) and saved with the game as a block of their
// own, so 1.13's GAME_OPTIONS stays exactly as upstream has it.
//
// Die Hard mode: you start with only the money for one I.M.P. profile, the
// A.I.M. site is not bookmarked and Speck never writes about M.E.R.C.
//
// Max I.M.P. characters: how many I.M.P. characters one game may have, from 1 to
// the number of I.M.P. slots in the profile data. 1.13 once had this option and
// dropped it: it lets a game fill every slot (and can price further characters
// with DYNAMIC_IMP_PROFILE_COST). V:R keeps the choice per game. 0 means no cap,
// which is what a game saved before the option existed has.
//
// I.M.P. price: constant, every character costs IMP_PROFILE_COST; or incremental,
// the second costs twice that, the third three times, and so on. The arithmetic is
// 1.13's (GetProfileCost, Laptop/IMP Confirm.cpp); 1.13 switches it for every game
// with DYNAMIC_IMP_PROFILE_COST in Ja2_Options.ini, V:R per game on the start
// screen, and no longer reads that key. A game saved before the option is constant.

#include "types.h"
#include "FileMan.h"

struct VR_GAME_OPTIONS
{
	BOOLEAN	fDieHardMode;
	UINT8	ubMaxIMPCharacters;		// 0: no cap
	BOOLEAN	fIncrementalIMPPrice;
	UINT8	ubFiller[29];			// take new one-byte options from here, so the block keeps its size
};

extern VR_GAME_OPTIONS gVRGameOptions;

// V:R's own keys in Ja2_Options.ini. Read at start-up, not saved with a game.
struct VR_EXTERNAL_OPTIONS
{
	UINT8	ubWeeklyLeaksCheckHour;	// [Strategic Progress Settings] WEEKLY_LEAKS_CHECK_HOUR: hour of the day at which
									// the daily checks of V:R's quests run (0 to 23)
	UINT8	ubWeeklyLeaksFrequency;	// WEEKLY_LEAKS_FREQUENCY: an issue of Weekly Leaks can go out every this many days;
									// 0 sends every issue that is due at once (VRMendax.h)
	UINT8	ubWeeklyLeaksMaximumProgress;	// WEEKLY_LEAKS_MAXIMUM_PROGRESS: the progress at which the last issue goes out
	UINT8	ubMineNoForemanPenalty;	// [Financial Settings] MINE_NO_FOREMAN_PENALTY: per cent of income every mine and oil rig
									// loses, before what its manager adds (VRForemen.h)
	BOOLEAN	fSandbagFillingNeedsShovel;	// [Tactical Fortification Settings] SANDBAG_FILLING_NEEDS_SHOVEL: an empty sandbag is
									// filled only with a shovel in the other hand; FALSE: with bare hands too (VRSandbags.h)
	BOOLEAN	fASDBuysJeepsBesideTanks;	// [Strategic Additional Enemy AI Settings] ASD_BUYS_JEEPS_BESIDE_TANKS: the enemy's strategic
									// deployment keeps buying jeeps once it has tanks, so a group can bring both (Andrzej, 9 December
									// 2026: "I'd prefer both for more varied encounters"); FALSE: 1.13's rule, tanks replace jeeps

	// [Recruitment Settings]: A.I.M. and M.E.R.C. mercs missing in action while working elsewhere (VRMissing.h).
	// Whether any of them dies is 1.13's MERCS_CAN_DIE_ON_ASSIGNMENT.
	BOOLEAN	fMercsGetMIAOnAssignment;			// MERCS_CAN_GET_MIA_ON_ASSIGNMENT
	UINT16	usBaseChanceMercGetsMIAOnAssignment;	// BASE_CHANCE_MERC_GETS_MIA_ON_ASSIGNMENT: out of 1000 a day, less his level
	UINT8	ubChanceMIAIsAlive;					// CHANCE_MIA_IS_ALIVE: per cent, plus his level, that a merc gone missing is alive
	UINT8	ubChanceAliveMIAIsFoundPerDay;		// CHANCE_ALIVE_MIA_IS_FOUND_PER_DAY: per cent a day
	UINT8	ubChanceAliveMIADiesPerDay;			// CHANCE_ALIVE_MIA_DIES_PER_DAY
	UINT8	ubChanceAliveMIAIsMIAForeverPerDay;	// CHANCE_ALIVE_MIA_IS_MIA_FOREVER_PER_DAY
	UINT8	ubChanceDeadMIAIsFoundPerDay;		// CHANCE_DEAD_MIA_IS_FOUND_PER_DAY
	UINT8	ubChanceDeadMIAIsMIAForeverPerDay;	// CHANCE_DEAD_MIA_IS_MIA_FOREVER_PER_DAY
	BOOLEAN	fRandomizedDeathAndMIAEmails;		// RANDOMIZED_DEATH_AND_MIA_EMAILS: A.I.M.'s death and missing emails name a
												// cause and a place drawn from tables (VRCauseAndPlace); old V:R's key, default TRUE

	// Three settings of old V:R that 1.13 lacks (Andrzej, 13 December 2026: "Port these three settings."). The defaults
	// are V:R's values, so the game behaves as V:R with the key missing.
	BOOLEAN	fDisableUninvolvedSectionInBattlePanel;	// [Strategic Interface Settings] DISABLE_UNINVOLVED_SECTION_IN_BATTLE_PANEL: the
									// pre-battle panel lists only those in the battle; its "Uninvolved" part is left out (V:R TRUE)
	// [Tactical Gameplay Settings] LIGHT_VEGETATION_STOPS_*: whether light vegetation (bushes, high grass) stops these
	// projectiles where 1.13 stops them on any structure. FALSE: it passes them like an ordinary bullet does
	BOOLEAN	fLightVegetationStopsMissiles;	// LIGHT_VEGETATION_STOPS_MISSILES (V:R FALSE)
	BOOLEAN	fLightVegetationStopsTankCannon;	// LIGHT_VEGETATION_STOPS_TANK_CANNON (V:R FALSE)
	BOOLEAN	fLightVegetationStopsKnives;	// LIGHT_VEGETATION_STOPS_KNIVES (V:R TRUE)
	BOOLEAN	fLightVegetationStopsFlames;	// LIGHT_VEGETATION_STOPS_FLAMES (V:R TRUE)
	BOOLEAN	fLightVegetationStopsHEAmmo;	// LIGHT_VEGETATION_STOPS_HE_AMMO: high-explosive rounds that are not anti-tank (V:R FALSE)
	// [Strategic Gameplay Settings] HEAT_INTOLERANT_COLD_*_NIGHTS: a heat intolerant merc does not suffer at night there
	BOOLEAN	fHeatIntolerantColdDesertNights;	// HEAT_INTOLERANT_COLD_DESERT_NIGHTS (V:R TRUE)
	BOOLEAN	fHeatIntolerantColdTropicalNights;	// HEAT_INTOLERANT_COLD_TROPICAL_NIGHTS (V:R FALSE)
	BOOLEAN	fExtendedItemImages;	// [Extended Options] EXTENDED_ITEM_IMAGES: guns drawn with their parts on (VRGunPictures.h; V:R TRUE)
};
extern VR_EXTERNAL_OPTIONS gVRExternalOptions;

// Called from LoadGameExternalOptions (Ja2/GameSettings.cpp).
void VRLoadExternalOptions( void );

// The state of a game that has no V:R options set.
void VRResetGameOptions( void );

BOOLEAN VRSaveGameOptions( HWFILE hFile );
BOOLEAN VRLoadGameOptions( CHAR8** ppBuffer );

// Hooks for the places where the options act.
INT32	VRStartingCash( INT32 iStartingCashOfDifficulty );	// Die Hard: the price of one I.M.P. profile
BOOLEAN	VRBookmarkAIMAtStart( void );						// Die Hard: no
BOOLEAN	VRBlocksEmail( INT32 iMessageOffset );				// Die Hard: the M.E.R.C. introduction
void	VRDisplayGameSettings( void );						// lines for the settings summary shown when a game starts
INT32	VRFreeIMPSlots( INT32 iEmptySlots, INT32 iFilledSlots );	// the empty I.M.P. slots the game's cap still lets the player use
INT32	VRCountIMPSlots( void );							// I.M.P. slots in the profile data, as read at start-up
BOOLEAN	VRIncrementalIMPPrice( void );						// each further I.M.P. character costs one base price more
BOOLEAN	VRBattlePanelHidesUninvolved( void );				// RenderPreBattleInterface (Strategic/PreBattle Interface.cpp): no "Uninvolved" part
// HandleBulletStructureInteraction and CTGTHandleBulletStructureInteraction (Tactical/LOS.cpp): TRUE if a structure of
// this material lets the projectile through where 1.13 would stop it; fHEAmmo for the test of high-explosive rounds
BOOLEAN	VRLightVegetationLetsThrough( UINT16 usBulletFlags, UINT8 ubArmour, BOOLEAN fHEAmmo );
// MercIsHot (Tactical/Soldier Profile.cpp): TRUE if it is night and V:R's setting says nights in the desert (or the
// tropics) are cool, so heat intolerance does not count
BOOLEAN	VRColdNight( BOOLEAN fDesert );

#endif
