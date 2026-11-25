#include "VRGordon.h"
#include "VRProfiles.h"
#include "Soldier Profile.h"
#include "Strategic Town Loyalty.h"
#include "strategicmap.h"

#define GORDON_DIED_LOYALTY_PENALTY		LOYALTY_PENALTY_JOEY_KILLED

void VRGordonPenalizeTownLoyalty( ProfileID ubTargetNPC )
{
	if ( ubTargetNPC != VR_LARISSA )
		return;

	// the town the nurse's profile names
	INT8 bTown = gMercProfiles[ VR_LARISSA ].bTown;
	if ( bTown != BLANK_SECTOR )
		DecrementTownLoyalty( bTown, GORDON_DIED_LOYALTY_PENALTY );
}
