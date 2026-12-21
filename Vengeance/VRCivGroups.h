#ifndef VR_CIV_GROUPS_H
#define VR_CIV_GROUPS_H

// V:R's civilian groups. Old V:R's 31 to 37 are now 131 to 137, as 1.13 took 31 to 34 for its own; the
// Traconian army keeps 16. Maps older than format 8.0 use the old numbers and are converted while read.
// If 1.13 ever names one of these slots, the lines below stop compiling.

#include "types.h"
#include "EditorMercs.h"	// 1.13's civilian group list

enum
{
	VR_TRACONIAN_ARMY_GROUP		= UNNAMED_CIV_GROUP_16,		// unchanged
	VR_CIA_OPERATIVES_GROUP		= UNNAMED_CIV_GROUP_131,	// was 31
	VR_TRACONA_OPERATIVES_GROUP	= UNNAMED_CIV_GROUP_132,	// was 32
	VR_COCKEYE_THUGS_GROUP		= UNNAMED_CIV_GROUP_133,	// was 33
	VR_CIA_STANLEY_GROUP		= UNNAMED_CIV_GROUP_134,	// was 34
	VR_TRACONA_DRAGON_GROUP		= UNNAMED_CIV_GROUP_135,	// was 35
	// 136 was V:R's unnamed 36
	VR_KINGPIN_FORT_GROUP		= UNNAMED_CIV_GROUP_137,	// was 37
};

// The old V:R numbers, and how far they moved.
#define VR_OLD_CIV_GROUP_FIRST	31
#define VR_OLD_CIV_GROUP_LAST	37
#define VR_CIV_GROUP_SHIFT		100

// The group of a placement read from a map of this format version.
UINT8 VRCivGroupFromOldMap( UINT8 ubCivilianGroup, FLOAT dMajorMapVersion );

#endif
