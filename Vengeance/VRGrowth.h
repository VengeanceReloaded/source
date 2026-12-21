#ifndef VR_GROWTH_H
#define VR_GROWTH_H

// Slow learners: <VRLevelGrowth>25</VRLevelGrowth> in MercProfiles.xml is the speed of gaining levels,
// in per cent of the usual. Stats use 1.13's growth modifiers, but a level's need grows with the level
// and does not fit the modifier's saved byte: leave bGrowthModifierExpLevel at 0. Counts only while
// MERCS_GROWTH_MODIFIERS_ENABLED is TRUE; not stored in saves.

#include "types.h"
#include "FileMan.h"

class MERCPROFILESTRUCT;

// Tactical/XML_Profiles.cpp
BOOLEAN VRIsGrowthTag( const char* szName );
BOOLEAN VRReadGrowthTag( const char* szName, const char* szText );
void VRGrowthEndOfProfile( UINT32 uiProfile, BOOLEAN fTextOnly );
void VRWriteGrowth( HWFILE hFile, UINT32 uiProfile );

// Subpoints for the next level, given 1.13's figure.
UINT16 VRLevelSubpointsPerPoint( const MERCPROFILESTRUCT* pProfile, UINT16 usUsual );

// 100 if none is stated.
UINT8 VRLevelGrowthPercent( UINT32 uiProfile );

#endif
