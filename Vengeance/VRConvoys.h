#ifndef VR_CONVOYS_H
#define VR_CONVOYS_H

// Enemy supply convoys: 1.13's strategic transport groups, with these differences.
// - They leave from the first base the enemy holds in STRATEGIC_TRANSPORT_GROUPS_BASES (Ja2_Options.ini):
// Burton Airport (N3), then Burton (P3). Empty: 1.13's headquarters. Not N16: it has no land route out.
// - They return to the base they left from (ubCreatedSectorID), or the next one held, and end there.
// - Outward or homeward goes by GROUPFLAG_TRANSPORT_ENROUTE; 1.13 compared row and column with the
// headquarters', and a convoy reaching Doran's oil rig (I3) counted as home.
// - They never turn aside to attack a neighbouring sector.

#include "types.h"

struct GROUP;

void VRLoadConvoyBases( void );

// First base the enemy holds; 255: none, no convoy leaves.
UINT8 VRConvoyDepartureSector( void );

UINT8 VRConvoyHomeSector( GROUP* pGroup );

// Still on its way to its town, not yet called home.
BOOLEAN VRConvoyOutbound( GROUP* pGroup );

// Home reached. TRUE if the enemy lost it: sent on or broken up, nothing paid.
BOOLEAN VRConvoyHomeLost( GROUP** ppGroup );

// Taken off the map where it stands, in place of SendGroupToPool.
void VRConvoyEnds( GROUP** ppGroup );

// StrategicAILookForAdjacentGroups: a convoy never turns aside to attack.
BOOLEAN VRConvoyKeepsToRoute( GROUP* pGroup );

// Progress the loot is chosen by: the player's, unless a test has set one (not saved).
UINT8 VRConvoyLootProgress( void );
void VRConvoySetTestLootProgress( UINT8 ubProgress );	// 255: the player's own again

// for tests
UINT8 VRConvoyBaseCount( void );
UINT8 VRConvoyBase( UINT8 ubIndex );

#endif
