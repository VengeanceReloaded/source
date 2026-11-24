#include "VRProfileLists.h"
#include "soldier profile type.h"
#include "Soldier Control.h"

ProfileID VRListedProfileFromData( INT32 iValue )
{
	if ( iValue < 0 || iValue == 255 || iValue == NO_PROFILE || iValue >= NUM_PROFILES )
		return( NO_PROFILE );

	return( (ProfileID)iValue );
}

INT32 VRListedProfileToData( ProfileID usProfile )
{
	if ( usProfile == NO_PROFILE || usProfile >= NUM_PROFILES )
		return( -1 );

	return( usProfile );
}
