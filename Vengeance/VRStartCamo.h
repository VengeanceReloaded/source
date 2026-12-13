#ifndef VR_START_CAMO_H
#define VR_START_CAMO_H

// Starting camouflaged, from the data and not the code. Old V:R kept Shadow, Monk and
// Tex camouflaged by naming their profiles in the code; Andrzej, 13 December 2026:
// "Camouflage - let's use 1.13 approach, just 75% slower camo degradation.", then
// "Starting camo could be a merc profile property or merc starting gear property,
// without hardcoding specific profiles?" 1.13 has neither, so V:R reads tags of the
// profile in MercProfiles.xml (read the way <VRLevelGrowth> is, VRGrowth.h):
//
//   <VRStartCamoJungle>100</VRStartCamoJungle>   paint of each kind, 0 to 100
//   <VRStartCamoUrban>0</VRStartCamoUrban>
//   <VRStartCamoDesert>0</VRStartCamoDesert>
//   <VRStartCamoSnow>0</VRStartCamoSnow>
//
// When a soldier with such a profile is made for the player's team under the new
// traits (hired, or a local recruited), he starts with that paint, held as a camo kit
// holds it: each kind and all of them together at most CAMO_KIT_AREA
// (gGameExternalOptions.bCamoKitArea). He wears it off as anyone does. Under the old
// traits 1.13's Camouflaged trait does this already and the tags are not used. No
// face code changes; 1.13's camouflaged faces follow the paint as for anyone.
// Read when the game starts; the paint is the soldier's and saved as 1.13 saves it.

#include "types.h"
#include "FileMan.h"

class SOLDIERTYPE;

// Tactical/XML_Profiles.cpp, as for the other tags of V:R's.
BOOLEAN VRIsStartCamoTag( const char* szName );
BOOLEAN VRReadStartCamoTag( const char* szName, const char* szText );
void VRStartCamoEndOfProfile( UINT32 uiProfile, BOOLEAN fTextOnly );
void VRWriteStartCamo( HWFILE hFile, UINT32 uiProfile );

// TacticalCopySoldierFromProfile (Tactical/Soldier Create.cpp), after 1.13's
// Camouflaged trait: the soldier starts painted if his profile says so.
void VRStartCamouflage( SOLDIERTYPE* pSoldier );

// For a test: the profile's four values, "jungle urban desert snow".
void VRStartCamoDescribe( UINT32 uiProfile, char* szOut, size_t uiSize );

#endif
