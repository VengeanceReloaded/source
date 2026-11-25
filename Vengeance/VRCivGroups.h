#ifndef VR_CIV_GROUPS_H
#define VR_CIV_GROUPS_H

// Vengeance: Reloaded civilian groups.
//
// The old V:R executable numbered its own groups 31 to 37. 1.13 has since given
// 31 to 34 to groups of its own (factory, administrative staff, loyal civilians,
// black market) and may add more. V:R's groups therefore sit 100 higher, at 131 to
// 137, which leaves 1.13 the numbers up to 130. Every slot exists already (1.13
// has 255 of them, with one saved flag each), so a higher number costs nothing.
// If 1.13 ever names one of V:R's slots, the lines below stop compiling.
//
// One more group of V:R's kept its old number: 16, the Traconian army, a slot 1.13
// has left without a name.
//
// Only the numbers are here. What the groups do is in VRCivSides (groups that fight
// each other), VRConman (who turns on whom over the conman), VRCivVoices (what
// they say and shout) and VRKingpinFort (the rooms of the fort).
//
// V:R's maps were made with the old numbers. They are converted while a map is
// read: every map older than format 8.0 is taken to use the old numbering, and
// the map editor of this code base writes 8.0 with the new one. MercProfiles.xml
// and CivGroupNames.xml are converted by the data conversion instead.

#include "types.h"
#include "EditorMercs.h"	// 1.13's civilian group list

enum
{
	VR_TRACONIAN_ARMY_GROUP		= UNNAMED_CIV_GROUP_16,		// 16 then and now
	VR_CIA_OPERATIVES_GROUP		= UNNAMED_CIV_GROUP_131,	// was 31
	VR_TRACONA_OPERATIVES_GROUP	= UNNAMED_CIV_GROUP_132,	// was 32
	VR_COCKEYE_THUGS_GROUP		= UNNAMED_CIV_GROUP_133,	// was 33
	VR_CIA_STANLEY_GROUP		= UNNAMED_CIV_GROUP_134,	// was 34
	VR_TRACONA_DRAGON_GROUP		= UNNAMED_CIV_GROUP_135,	// was 35
	// 136 was V:R's unnamed 36
	VR_KINGPIN_FORT_GROUP		= UNNAMED_CIV_GROUP_137,	// was 37
};

// First and last of the old V:R numbers, and how far they moved.
#define VR_OLD_CIV_GROUP_FIRST	31
#define VR_OLD_CIV_GROUP_LAST	37
#define VR_CIV_GROUP_SHIFT		100

// The civilian group of a placement read from a map of the given format version.
UINT8 VRCivGroupFromOldMap( UINT8 ubCivilianGroup, FLOAT dMajorMapVersion );

#endif
