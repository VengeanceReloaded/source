#ifndef VR_TRAITS_H
#define VR_TRAITS_H

// Vengeance: Reloaded skill traits: Driver (minor) and Pilot (major, two levels).
// Their numbers are DRIVER_NT and PILOT_NT in Tactical/soldier profile type.h, their
// names are in gzMercSkillTextNew of every language file (i18n/).
//
// Only the numbers and names exist so far. What the traits do (vehicle travel
// bonuses, flying the helicopter) is ported separately.

#include "types.h"

// TRUE for V:R traits that are major traits. 1.13's own test (TwoStagedTrait and
// MajorTrait in Tactical/Soldier Control.cpp) goes by number ranges and cannot know.
BOOLEAN VRIsMajorTrait( UINT8 ubSkillTraitNumber );

#endif
