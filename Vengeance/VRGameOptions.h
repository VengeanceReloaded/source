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
