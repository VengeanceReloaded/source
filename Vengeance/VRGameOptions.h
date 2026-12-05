#ifndef VR_GAME_OPTIONS_H
#define VR_GAME_OPTIONS_H

// Options of a V:R game that 1.13 does not have. They are chosen on the start
// screen (Vengeance/VRStartScreen.h) and saved with the game as a block of their
// own, so 1.13's GAME_OPTIONS stays exactly as upstream has it.
//
// Die Hard mode: you start with only the money for one I.M.P. profile, the
// A.I.M. site is not bookmarked and Speck never writes about M.E.R.C.
//
// The old V:R start screen also had a cap on the number of I.M.P. characters.
// It is gone: 1.13 now takes the number of I.M.P. slots from the profile data
// (V:R's MercProfiles.xml has 15) and prices further characters with
// DYNAMIC_IMP_PROFILE_COST.

#include "types.h"
#include "FileMan.h"

struct VR_GAME_OPTIONS
{
	BOOLEAN	fDieHardMode;
	UINT8	ubFiller[31];			// take new one-byte options from here, so the block keeps its size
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

#endif
