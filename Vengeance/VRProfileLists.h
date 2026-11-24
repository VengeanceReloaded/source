#ifndef VR_PROFILE_LISTS_H
#define VR_PROFILE_LISTS_H

// The buddy and hated lists of a merc profile (MERCPROFILESTRUCT::bBuddy, bHated,
// bLearnToLike, bLearnToHate).
//
// In 1.13 these are single bytes and an unused slot holds 255, which some code
// tests as "below zero" and other code as "equal to NUM_PROFILES". In V:R they are
// ProfileID, and an unused slot holds NO_PROFILE like everywhere else.
//
// Data files keep their meaning: -1 and 255 both stand for an unused slot. So
// profile number 255 cannot be listed as a buddy or hated merc; use another number
// for a merc who needs to be.

#include "types.h"

// A list entry as read from MercProfiles.xml or from one of 1.13's old profile layouts.
ProfileID VRListedProfileFromData( INT32 iValue );

// The value to write to MercProfiles.xml for a list entry: -1 for an unused slot.
INT32 VRListedProfileToData( ProfileID usProfile );

#endif
