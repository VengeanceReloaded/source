#ifndef VR_PROFILE_LISTS_H
#define VR_PROFILE_LISTS_H

// Buddy and hated lists of a profile (bBuddy, bHated, bLearnToLike, bLearnToHate): ProfileID, unused
// slot NO_PROFILE (1.13: bytes, 255). In data files -1 and 255 both mean unused, so profile 255
// cannot be listed.

#include "types.h"

// From MercProfiles.xml or 1.13's old profile layouts.
ProfileID VRListedProfileFromData( INT32 iValue );

// For MercProfiles.xml: -1 for an unused slot.
INT32 VRListedProfileToData( ProfileID usProfile );

#endif
