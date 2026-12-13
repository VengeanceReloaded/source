#ifndef VR_EXEC_H
#define VR_EXEC_H

// Exec's relapse: a copy of what 1.13 does for Larry.
//
// Larry Roachburn has two profiles in 1.13, a sober one and one for when he has
// fallen off the wagon; drink or drugs turn the soldier from the first into the
// second, and time without them turns him back. V:R's A.I.M. merc Exec is the same
// kind of man, with profiles 710 (sober) and 711. The old executable gave him
// Larry's treatment by naming him next to Larry in the code. Here he gets a copy of
// what 1.13 does for Larry today, in one place:
//
//   Taking his drug turns sober Exec into the other profile (Tactical/Drugs And
//     Alcohol.cpp). His drug is what his background names: 1.13's "drug use"
//     background has a list of items and a list of kinds of drug, and V:R's data
//     names coca leaves for him; a background that names nothing would mean
//     anything. This is the old executable's rule, and the one difference from
//     Larry, who falls for any drug that has an effect. How far gone he is, is
//     counted in the sober profile's spare counter, as for Larry: 8 when he
//     falls, more with every dose, 24 at most.
//   Every hour (Strategic/Hourly Update.cpp) he looks for drink or drugs like
//     Larry and the mercs whose background says so: in his pockets, or in a bar. If
//     he took some, the counter rises; if not, it falls, and at nothing he is sober
//     again.
//   Fact 607 says which of the two he is now (set when the profiles are swapped,
//     Tactical/Soldier Profile.cpp). The A.I.M. pages show the face and the file
//     of that profile, and the two places where 1.13 looks for "Larry, whichever
//     he is now" do the same for him.
//   The two profiles are one man for hiring: 1.13 keeps a list of such pairs
//     (GetMercSwapPartner), and Exec's is on it.
//   When he leaves the team he is sober again. That is not Larry's: the old
//     executable added it for Exec.

#include "types.h"

class SOLDIERTYPE;

// Strategic/Hourly Update.cpp: TRUE for a merc of V:R's with a sober and a relapsed
// profile, whichever of the two is asked about.
BOOLEAN VRIsRelapser( ProfileID profile );

// GetMercSwapPartner (Tactical/Soldier Profile.cpp): the other profile of such a
// merc, or NO_PROFILE.
ProfileID VRMercSwapPartner( ProfileID profile );

// SwapToProfile (Tactical/Soldier Profile.cpp): the soldier has just been given
// his other profile.
void VRProfileSwapped( SOLDIERTYPE* pSoldier );

// SwapToProfile, for such a merc: V:R's own copy of it. Each profile keeps its own
// base stats and takes the growth of all eleven from the other, and the salary goes
// with him (old V:R); 1.13 copies the six attributes and carries no skill growth.
SOLDIERTYPE* VRSwapToProfile( SOLDIERTYPE* pSoldier, ProfileID ubDestProfile );

// Tactical/Drugs And Alcohol.cpp: the soldier has taken this item, a drug that had
// an effect.
void VRRelapserTookDrugs( SOLDIERTYPE* pSoldier, UINT16 usItem );

// Strategic/Hourly Update.cpp, after 1.13's hourly look for drink and drugs:
// whether this soldier took some, and how tempting it was.
void VRRelapserHourly( SOLDIERTYPE* pSoldier, BOOLEAN fTookDrugs, UINT16 usTemptation );

// The profile such a merc has now, given either of his two; any other profile
// comes back unchanged. For the A.I.M. pages (Laptop/AimFacialIndex.cpp,
// Laptop/AimMembers.cpp) and where 1.13 does the same for Larry
// (MercComplainAboutEquipment, ResetMercAnnoyanceAtPlayer).
ProfileID VRActiveHalf( ProfileID profile );

// A member of the player's team leaves it for good (through VRStory.h).
void VRExecLeavesTeam( SOLDIERTYPE* pSoldier );

#endif
