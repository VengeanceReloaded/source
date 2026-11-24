#include "VRCivGroups.h"

static_assert( VR_CIA_OPERATIVES_GROUP == VR_OLD_CIV_GROUP_FIRST + VR_CIV_GROUP_SHIFT, "V:R's civilian groups are not where VRCivGroupFromOldMap puts them" );
static_assert( VR_KINGPIN_FORT_GROUP == VR_OLD_CIV_GROUP_LAST + VR_CIV_GROUP_SHIFT, "V:R's civilian groups are not where VRCivGroupFromOldMap puts them" );

UINT8 VRCivGroupFromOldMap( UINT8 ubCivilianGroup, FLOAT dMajorMapVersion )
{
	// maps of format 8.0 and later were saved by this code base and use the new numbers
	if ( dMajorMapVersion >= 8.0f )
		return( ubCivilianGroup );

	if ( ubCivilianGroup >= VR_OLD_CIV_GROUP_FIRST && ubCivilianGroup <= VR_OLD_CIV_GROUP_LAST )
		return( (UINT8)( ubCivilianGroup + VR_CIV_GROUP_SHIFT ) );

	return( ubCivilianGroup );
}
