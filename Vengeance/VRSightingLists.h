#ifndef VR_SIGHTING_LISTS_H
#define VR_SIGHTING_LISTS_H

// A sighting list of its own for every civilian group that has a side of its own.
//
// Besides what each soldier knows himself, 1.13 keeps one "public" list per team of
// the opponents that team knows about: gbPublicOpplist and the arrays beside it in
// Tactical/opplist.cpp (where each opponent was last seen, the loudest noise heard).
// What one member radios in, every member can use.
//
// Rival civilian groups (VRCivSides.h) are on one team, so they shared that list:
// what the CIA's men saw of the player, Tracona's men knew as well.
//
// Now each side of its own has its own list. The arrays are simply longer: the first
// MAXTEAMS rows are the teams' lists, exactly as before, and the rows after them
// belong to the sides above the team numbers, one row per side. A row is named by its
// number, and wherever 1.13 took that number from a soldier ("my team's list") it now
// asks VRSightingList( pSoldier ). For every soldier who is not in such a group that
// is his team number, so nothing changes for him.
//
// The functions of opplist.cpp that take a team number to name a list (UpdatePublic,
// RadioSightings, TeamNoLongerSeesMan) take a list number now. Where they need the
// team itself, to walk through its members, they use VRSightingListTeam and skip the
// members who use another list.
//
// Kept per list as well: who radioed last (the AI moves to help that soldier).
// Left per team on purpose: the flag "this team knows the enemy is here"
// (bAwareOfOpposition). For civilians it only changes how likely a soldier's first
// radio call is.
//
// 1.13 saves only the teams' rows; the rows of the sides are saved in a block of
// V:R's own (VRSaveGame.h).

#include "types.h"

// Before "Overhead Types.h", which announces it as a struct: the compiler builds a
// function's link name from the first announcement it sees, and the others say "class".
class SOLDIERTYPE;

#include "Overhead Types.h"

// A side is a signed byte and the sides up to LAST_TEAM belong to the teams, so
// these are all the sides a civilian group can have for itself.
#define VR_FIRST_OWN_SIDE		( LAST_TEAM + 1 )
#define VR_LAST_OWN_SIDE		127
#define VR_OWN_SIDE_LISTS		( VR_LAST_OWN_SIDE - VR_FIRST_OWN_SIDE + 1 )

// Number of rows in gbPublicOpplist and the arrays beside it.
#define VR_SIGHTING_LISTS		( MAXTEAMS + VR_OWN_SIDE_LISTS )

// The list this soldier reports to and reads: his team's, or his side's if he is in
// a civilian group with a side of its own.
UINT8 VRSightingList( const SOLDIERTYPE* pSoldier );

// The team whose members use this list.
UINT8 VRSightingListTeam( UINT8 ubList );

// TRUE if this is the list the soldier uses.
BOOLEAN VRUsesSightingList( const SOLDIERTYPE* pSoldier, UINT8 ubList );

// The soldier who radioed last among those who share this soldier's list. For a team's
// own list this is 1.13's gTacticalStatus.Team[].ubLastMercToRadio.
SoldierID& VRLastMercToRadio( const SOLDIERTYPE* pSoldier );

// InitOpponentKnowledgeSystem (Tactical/opplist.cpp): empties the lists of the sides.
// 1.13's own loop there empties the teams' lists.
void VRResetOwnSideLists( void );

// DecayPublicOpplist (Tactical/opplist.cpp), which ages one team's list at the start
// of its turn: ages the lists of the sides that have members of this team in the sector.
void VRDecayOwnSideLists( INT8 bTeam );

// The lists of the sides, in V:R's part of a saved game. Only the lists that hold
// something are written.
BOOLEAN VRSaveSightingLists( HWFILE hFile );
BOOLEAN VRLoadSightingLists( CHAR8** ppBuffer );

#endif
