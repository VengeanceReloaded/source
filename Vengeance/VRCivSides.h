#ifndef VR_CIV_SIDES_H
#define VR_CIV_SIDES_H

// Civilian groups that fight each other.
//
// Every soldier has a team (player, army, creatures, militia, civilians) and a side.
// Who shoots whom is decided by the side; 1.13 already lets a civilian group have a
// side of its own (<Side> and <CustomSide> in CivGroupNames.xml). But in many places
// 1.13 takes two soldiers of one team to be comrades without looking at their sides:
// they do not look for each other, do not interrupt each other, do not hear each
// other. So two hostile civilian groups with different sides stood next to each
// other and never fought.
//
// V:R's Conman affair needs exactly that fight: the CIA's operatives against
// Tracona's, both on the civilian team. The old V:R executable changed the checks in
// the visibility code; this is that change, with three gaps closed that it left open
// (opponent counts when a soldier turns hostile or neutral, noise, and the "most
// threatening opponent" of the AI).
//
// Only a side above the team numbers splits a team. Civilians on 1.13's ordinary
// sides (hostile civilians on side 1 next to hostile rebels on side 2) go on ignoring
// each other, as they always have.
//
// Each such side also has its own list of sighted opponents, so that what one group
// sees the other does not know: VRSightingLists.h.
//
// What rival groups still share is the team's turn: they move in the same turn of
// turn-based combat, so one cannot interrupt the other.
//
// Which groups have a side of their own is data: CivGroupNames.xml. The CIA's
// operatives (131) and their leader Stanley's group (134) share one side, Tracona's
// operatives (132) and their leader Dragon's group (135) another.

#include "types.h"

class SOLDIERTYPE;

// TRUE if the side is one a civilian group has for itself (not the side of a team).
BOOLEAN VRIsOwnSide( INT8 bSide );

// TRUE if the two soldiers are on the same team and not in rival groups of it.
// Replaces 1.13's test "bTeam == bTeam" wherever that test means "these two are comrades".
BOOLEAN VRAreTeamMates( const SOLDIERTYPE* pMe, const SOLDIERTYPE* pThem );

// TRUE if soldiers with a side of their own are in the sector on this team, so that
// members of the team can be each other's opponents.
BOOLEAN VRTeamHasOwnSides( INT8 bTeam );

// Called when a civilian is made hostile (MakeCivHostile in Tactical/Overhead.cpp):
// a leader's group takes its operatives with it. One way only: operatives turning
// hostile do not turn their leader.
void VRCivGroupMemberTurnedHostile( const SOLDIERTYPE* pSoldier );

// Makes a hostile civilian group neutral again, in the sector and for later visits.
void VRMakeCivGroupFriendly( UINT8 ubCivilianGroup );

#endif
