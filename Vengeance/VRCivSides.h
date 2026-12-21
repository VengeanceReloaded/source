#ifndef VR_CIV_SIDES_H
#define VR_CIV_SIDES_H

// Civilian groups that fight each other, such as the CIA's and Tracona's operatives. 1.13 can give a group
// its own side (CivGroupNames.xml), but often takes one team for comrades without looking at sides.
// Only a side above the team numbers splits a team; 1.13's ordinary civilian sides still ignore each other.
// Rival groups share the civilian turn, so they cannot interrupt each other. Sightings: VRSightingLists.h.

#include "types.h"

class SOLDIERTYPE;

// TRUE for a civilian group's own side, not a team's.
BOOLEAN VRIsOwnSide( INT8 bSide );

// Same team and not rival groups. Replaces 1.13's "bTeam == bTeam" where that means comrades.
BOOLEAN VRAreTeamMates( const SOLDIERTYPE* pMe, const SOLDIERTYPE* pThem );

// TRUE if members of this team in the sector can be each other's opponents.
BOOLEAN VRTeamHasOwnSides( INT8 bTeam );

// MakeCivHostile: a leader's group takes its operatives with it, not the other way round.
void VRCivGroupMemberTurnedHostile( const SOLDIERTYPE* pSoldier );

// Makes a hostile group neutral again, in the sector and for later visits.
void VRMakeCivGroupFriendly( UINT8 ubCivilianGroup );

#endif
