#ifndef VR_SIGHTING_LISTS_H
#define VR_SIGHTING_LISTS_H

// A sighting list for every civilian group with its own side (VRCivSides.h); in 1.13 rivals share the
// team's public list. gbPublicOpplist and its fellow arrays have rows after the first MAXTEAMS, one
// per side. UpdatePublic, RadioSightings and TeamNoLongerSeesMan take a list number, not a team.
// bAwareOfOpposition stays per team. The extra rows are saved in V:R's own block (VRSaveGame.h).

#include "types.h"

// Must come before "Overhead Types.h", which says struct: the first declaration sets the link name.
class SOLDIERTYPE;

#include "Overhead Types.h"

// Sides up to LAST_TEAM belong to the teams; a side is a signed byte.
#define VR_FIRST_OWN_SIDE		( LAST_TEAM + 1 )
#define VR_LAST_OWN_SIDE		127
#define VR_OWN_SIDE_LISTS		( VR_LAST_OWN_SIDE - VR_FIRST_OWN_SIDE + 1 )

// Rows in gbPublicOpplist and its fellow arrays.
#define VR_SIGHTING_LISTS		( MAXTEAMS + VR_OWN_SIDE_LISTS )

// His team's list, or his side's if his civilian group has one.
UINT8 VRSightingList( const SOLDIERTYPE* pSoldier );

UINT8 VRSightingListTeam( UINT8 ubList );

BOOLEAN VRUsesSightingList( const SOLDIERTYPE* pSoldier, UINT8 ubList );

// Who radioed last on this soldier's list; for a team's list 1.13's ubLastMercToRadio.
SoldierID& VRLastMercToRadio( const SOLDIERTYPE* pSoldier );

// InitOpponentKnowledgeSystem; 1.13 empties the teams' lists itself.
void VRResetOwnSideLists( void );

// DecayPublicOpplist, start of the team's turn: ages the lists of its sides present in the sector.
void VRDecayOwnSideLists( INT8 bTeam );

// Only the lists that hold something.
BOOLEAN VRSaveSightingLists( HWFILE hFile );
BOOLEAN VRLoadSightingLists( CHAR8** ppBuffer );

#endif
