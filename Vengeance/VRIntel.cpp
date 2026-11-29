#include "VRIntel.h"
#include "VRSpecialEnemies.h"
#include "Soldier Profile.h"

ProfileID VRWantedManForIntel( INT32 iPlace, ProfileID usProfile113 )
{
	if ( iPlace == 0 )
		return( SLAY );

	// the other wanted men of V:R's list, Slay left out, in the list's order
	INT32 iOthers = 0;
	ProfileID usProfile;
	for ( INT32 i = 0; VRBossListEntry( 0, i, &usProfile ); ++i )
	{
		if ( usProfile == SLAY )
			continue;

		if ( ++iOthers == iPlace )
			return( usProfile );
	}

	return( usProfile113 );
}
