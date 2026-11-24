#ifndef VR_CIV_GROUPS_H
#define VR_CIV_GROUPS_H

// Vengeance: Reloaded civilian groups.
//
// The old V:R executable numbered its own groups 31 to 37. 1.13 has since given
// 31 to 34 to groups of its own (factory, administrative staff, loyal civilians,
// black market), so V:R's groups now sit four numbers higher, in slots 1.13 leaves
// unnamed. If 1.13 ever names one of those slots, the lines below stop compiling:
// move V:R's groups up again and add a step to VRCivGroupFromOldMap.
//
// Only the numbers exist so far. What the groups do (who turns hostile when, their
// civilian quotes) is ported separately.
//
// V:R's maps were made with the old numbers. They are converted while a map is
// read: every map older than format 8.0 is taken to use the old numbering, and
// the map editor of this code base writes 8.0 with the new one. MercProfiles.xml
// and CivGroupNames.xml are converted by the data conversion instead.

#include "types.h"
#include "EditorMercs.h"	// 1.13's civilian group list

enum
{
	VR_CIA_OPERATIVES_GROUP		= UNNAMED_CIV_GROUP_35,	// was 31
	VR_TRACONA_OPERATIVES_GROUP	= UNNAMED_CIV_GROUP_36,	// was 32
	VR_COCKEYE_THUGS_GROUP		= UNNAMED_CIV_GROUP_37,	// was 33
	VR_CIA_STANLEY_GROUP		= UNNAMED_CIV_GROUP_38,	// was 34
	VR_TRACONA_DRAGON_GROUP		= UNNAMED_CIV_GROUP_39,	// was 35
	// 40 was V:R's unnamed 36
	VR_KINGPIN_FORT_GROUP		= UNNAMED_CIV_GROUP_41,	// was 37
};

// First and last of the old V:R numbers, and how far they moved.
#define VR_OLD_CIV_GROUP_FIRST	31
#define VR_OLD_CIV_GROUP_LAST	37
#define VR_CIV_GROUP_SHIFT		4

// The civilian group of a placement read from a map of the given format version.
UINT8 VRCivGroupFromOldMap( UINT8 ubCivilianGroup, FLOAT dMajorMapVersion );

#endif
