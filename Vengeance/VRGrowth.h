#ifndef VR_GROWTH_H
#define VR_GROWTH_H

// Slow learners: how fast a character gains experience levels.
//
// The old executable gave 28 characters a slower growth, three quarters, half or a
// quarter of the usual (bEvolution 3, 4 and 5 in MercProfiles.xml): every roll to
// gain a subpoint, of every stat and of the level, had its chance multiplied by
// 0.75, 0.5 or 0.25.
//
// 1.13 has per-stat growth modifiers instead (bGrowthModifier..., on when
// MERCS_GROWTH_MODIFIERS_ENABLED): each adds subpoints to what a stat needs for one
// point. For the ten stats that gives the old speed exactly: a quarter of the chance
// is four times the subpoints, so the modifier is three times what the stat needs
// (150 for an attribute, which needs 50; 75 for a skill, which needs 25), a half is
// once (50, 25), three quarters a third (17, 8).
//
// The level cannot be done that way. What a level needs grows with the level
// (LEVEL_SUBPOINTS_TO_IMPROVE times the level reached), so the modifier would have
// to grow with it too; and 1.13's save keeps each modifier in a single byte, which
// the values needed (up to 1050 a level) do not fit. More: with the modifiers on the
// stats, a slow learner gains stat subpoints as often as anyone, and every stat
// subpoint is also a level subpoint, so his levels would come at the usual speed.
//
// So V:R reads, for any profile that states it,
//
//   <VRLevelGrowth>25</VRLevelGrowth>
//
// the speed, in per cent of the usual, at which the character gains levels: what a
// level needs is multiplied by 100 / that number (a quarter: four times as many level
// subpoints). Leave its stat modifier for the level, bGrowthModifierExpLevel, at 0.
// Like 1.13's modifiers it counts only while MERCS_GROWTH_MODIFIERS_ENABLED is TRUE.
// It is read from the XML when the game starts and is not stored in a saved game.

#include "types.h"
#include "FileMan.h"

class MERCPROFILESTRUCT;

// Tactical/XML_Profiles.cpp: is this the tag; take its text for the profile being
// read; the profile's end, with its number; the profile writer.
BOOLEAN VRIsGrowthTag( const char* szName );
BOOLEAN VRReadGrowthTag( const char* szName, const char* szText );
void VRGrowthEndOfProfile( UINT32 uiProfile, BOOLEAN fTextOnly );
void VRWriteGrowth( HWFILE hFile, UINT32 uiProfile );

// SubpointsPerPoint (Tactical/Campaign.cpp): the subpoints this profile needs for its
// next level, given 1.13's figure.
UINT16 VRLevelSubpointsPerPoint( const MERCPROFILESTRUCT* pProfile, UINT16 usUsual );

// The profile's level growth in per cent of the usual (100 if it states none).
UINT8 VRLevelGrowthPercent( UINT32 uiProfile );

#endif
