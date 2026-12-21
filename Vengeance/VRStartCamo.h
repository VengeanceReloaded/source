#ifndef VR_START_CAMO_H
#define VR_START_CAMO_H

// Starting camouflage from MercProfiles.xml: <VRStartCamoJungle>, <VRStartCamoUrban>,
// <VRStartCamoDesert>, <VRStartCamoSnow>, 0 to 100 each. Put on when the soldier joins the player's
// team, at most CAMO_KIT_AREA in all; wears off as usual. New traits only: under the old ones
// 1.13's Camouflaged trait does this.

#include "types.h"
#include "FileMan.h"

class SOLDIERTYPE;

// for Tactical/XML_Profiles.cpp
BOOLEAN VRIsStartCamoTag( const char* szName );
BOOLEAN VRReadStartCamoTag( const char* szName, const char* szText );
void VRStartCamoEndOfProfile( UINT32 uiProfile, BOOLEAN fTextOnly );
void VRWriteStartCamo( HWFILE hFile, UINT32 uiProfile );

// after 1.13's Camouflaged trait in TacticalCopySoldierFromProfile
void VRStartCamouflage( SOLDIERTYPE* pSoldier );

// For a test: "jungle urban desert snow".
void VRStartCamoDescribe( UINT32 uiProfile, char* szOut, size_t uiSize );

#endif
