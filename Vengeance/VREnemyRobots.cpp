#include "VREnemyRobots.h"
#include "GameSettings.h"
#include "ASD.h"

extern INT32 gASDResource[ASD_RESOURCE_MAX];
extern INT32 gASDResource_Ordered[ASD_RESOURCE_MAX];
extern UINT32 gASD_Flags;

BOOLEAN VREnemyRobotsAllowed( void )
{
	return( gGameOptions.ubGameStyle == STYLE_SCIFI );
}

// Robots already in garrisons and groups stay until killed: taking them out of a group or sector could break the
// counts of a battle going on there.
void VREnemyRobotsDropStock( void )
{
	if ( VREnemyRobotsAllowed() )
		return;

	gASD_Flags &= ~ASDFACT_ROBOT_UNLOCKED;
	gASDResource[ ASD_ROBOT ] = 0;
	gASDResource_Ordered[ ASD_ROBOT ] = 0;
}
