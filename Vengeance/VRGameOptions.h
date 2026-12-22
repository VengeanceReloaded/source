#ifndef VR_GAME_OPTIONS_H
#define VR_GAME_OPTIONS_H

// V:R's game options, saved as a block of their own, so that 1.13's GAME_OPTIONS stays as it is.
//
// Die Hard: money for one I.M.P. profile only, no A.I.M. bookmark, no mail from Speck.
// Incremental I.M.P. price: the second character costs twice IMP_PROFILE_COST, the third three times;
// replaces DYNAMIC_IMP_PROFILE_COST, which is no longer read.

#include "types.h"
#include "FileMan.h"

struct VR_GAME_OPTIONS
{
	BOOLEAN	fDieHardMode;
	UINT8	ubMaxIMPCharacters;		// 0: no cap
	BOOLEAN	fIncrementalIMPPrice;
	UINT8	ubFiller[29];			// take new options from here: the block's size is fixed
};

extern VR_GAME_OPTIONS gVRGameOptions;

// V:R's keys in Ja2_Options.ini; not saved with a game.
struct VR_EXTERNAL_OPTIONS
{
	UINT8	ubWeeklyLeaksCheckHour;	// WEEKLY_LEAKS_CHECK_HOUR: hour (0 to 23) of the daily checks of V:R's quests
	UINT8	ubWeeklyLeaksFrequency;	// WEEKLY_LEAKS_FREQUENCY: days between issues; 0: all that are due at once (VRMendax.h)
	UINT8	ubWeeklyLeaksMaximumProgress;	// WEEKLY_LEAKS_MAXIMUM_PROGRESS: progress for the last issue
	UINT8	ubMineNoForemanPenalty;	// MINE_NO_FOREMAN_PENALTY: per cent of income (VRForemen.h)
	BOOLEAN	fSandbagFillingNeedsShovel;	// SANDBAG_FILLING_NEEDS_SHOVEL; FALSE: bare hands will do (VRSandbags.h)
	BOOLEAN	fASDBuysJeepsBesideTanks;	// ASD_BUYS_JEEPS_BESIDE_TANKS; FALSE: 1.13's rule, tanks replace jeeps

	// [Recruitment Settings]: mercs missing in action while working elsewhere (VRMissing.h). Whether any
	// dies is 1.13's MERCS_CAN_DIE_ON_ASSIGNMENT.
	BOOLEAN	fMercsGetMIAOnAssignment;
	UINT16	usBaseChanceMercGetsMIAOnAssignment;	// out of 1000 a day, less his level
	UINT8	ubChanceMIAIsAlive;					// per cent, plus his level
	UINT8	ubChanceAliveMIAIsFoundPerDay;		// per cent a day, as those below
	UINT8	ubChanceAliveMIADiesPerDay;
	UINT8	ubChanceAliveMIAIsMIAForeverPerDay;
	UINT8	ubChanceDeadMIAIsFoundPerDay;
	UINT8	ubChanceDeadMIAIsMIAForeverPerDay;
	BOOLEAN	fRandomizedDeathAndMIAEmails;		// A.I.M.'s emails name a cause and a place (VRCauseAndPlace)

	// Settings of old V:R that 1.13 lacks; defaults are V:R's values.
	BOOLEAN	fDisableUninvolvedSectionInBattlePanel;	// the pre-battle panel leaves out its "Uninvolved" part (default TRUE)
	// [Tactical Gameplay Settings] LIGHT_VEGETATION_STOPS_*: whether bushes and high grass stop these.
	// FALSE: they pass like an ordinary bullet.
	BOOLEAN	fLightVegetationStopsMissiles;	// default FALSE
	BOOLEAN	fLightVegetationStopsTankCannon;	// default FALSE
	BOOLEAN	fLightVegetationStopsKnives;	// default TRUE
	BOOLEAN	fLightVegetationStopsFlames;	// default TRUE
	BOOLEAN	fLightVegetationStopsHEAmmo;	// high-explosive rounds that are not anti-tank; default FALSE
	// HEAT_INTOLERANT_COLD_*_NIGHTS: heat intolerant mercs do not suffer at night there
	BOOLEAN	fHeatIntolerantColdDesertNights;	// default TRUE
	BOOLEAN	fHeatIntolerantColdTropicalNights;	// default FALSE
	BOOLEAN	fExtendedItemImages;	// guns drawn with their parts on (VRGunPictures.h); default TRUE
	// [Extended Options], old V:R's keys and defaults (VROldCombat.h)
	BOOLEAN	fTotalDestruction;		// TOTAL_DESTRUCTION: any bullet may chip weak structures
	BOOLEAN	fShowNoiseLocator;		// SHOW_NOISE_LOCATOR
};
extern VR_EXTERNAL_OPTIONS gVRExternalOptions;

// LoadGameExternalOptions
void VRLoadExternalOptions( void );

void VRResetGameOptions( void );

BOOLEAN VRSaveGameOptions( HWFILE hFile );
BOOLEAN VRLoadGameOptions( CHAR8** ppBuffer );

// Hooks
INT32	VRStartingCash( INT32 iStartingCashOfDifficulty );	// Die Hard: the price of one I.M.P. profile
BOOLEAN	VRBookmarkAIMAtStart( void );
BOOLEAN	VRBlocksEmail( INT32 iMessageOffset );				// Die Hard: the M.E.R.C. introduction
void	VRDisplayGameSettings( void );
INT32	VRFreeIMPSlots( INT32 iEmptySlots, INT32 iFilledSlots );	// empty slots left under the game's cap
INT32	VRCountIMPSlots( void );
BOOLEAN	VRIncrementalIMPPrice( void );
BOOLEAN	VRBattlePanelHidesUninvolved( void );
// TRUE if a structure of this material lets the projectile through where 1.13 would stop it.
BOOLEAN	VRLightVegetationLetsThrough( UINT16 usBulletFlags, UINT8 ubArmour, BOOLEAN fHEAmmo );
// TRUE if heat intolerance does not count now: a night V:R's settings call cool.
BOOLEAN	VRColdNight( BOOLEAN fDesert );

#endif
