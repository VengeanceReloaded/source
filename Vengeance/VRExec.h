#ifndef VR_EXEC_H
#define VR_EXEC_H

// Exec's relapse, a copy of what 1.13 does for Larry: profiles 710 (sober) and 711, fact 607 says which.
// Only the drug his background names (coca leaves) makes him fall. How far gone he is, up to 24, is in the
// sober profile's spare counter: 8 when he falls, more with every dose, less with every hour without.
// Unlike Larry he is sober again when he leaves the team.

#include "types.h"

class SOLDIERTYPE;

// Has a sober and a relapsed profile; either may be asked about.
BOOLEAN VRIsRelapser( ProfileID profile );

// GetMercSwapPartner: the other profile, or NO_PROFILE.
ProfileID VRMercSwapPartner( ProfileID profile );

void VRProfileSwapped( SOLDIERTYPE* pSoldier );

// V:R's copy of SwapToProfile for such a merc; differences in the .cpp.
SOLDIERTYPE* VRSwapToProfile( SOLDIERTYPE* pSoldier, ProfileID ubDestProfile );

// He has taken this drug and it had an effect.
void VRRelapserTookDrugs( SOLDIERTYPE* pSoldier, UINT16 usItem );

// After 1.13's hourly look for drink and drugs: whether he took some, and how tempting it was.
void VRRelapserHourly( SOLDIERTYPE* pSoldier, BOOLEAN fTookDrugs, UINT16 usTemptation );

// The profile he has now, given either of the two; any other comes back unchanged.
ProfileID VRActiveHalf( ProfileID profile );

void VRExecLeavesTeam( SOLDIERTYPE* pSoldier );

#endif
