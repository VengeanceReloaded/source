#ifndef VR_DRIVING_H
#define VR_DRIVING_H

// Who drives, and what a driver is good for.
//
// 1.13 gives every vehicle seats, one of them the driver's, and whoever sits there
// drives. In the tactical view the player seats his people himself. On the map
// screen there are no seats to click, so V:R keeps the best driver at the wheel
// there: whenever someone gets in or out, falls asleep or wakes up, the passenger
// with the Driver trait changes places with whoever has the driver's seat;
// someone asleep drives only if nobody awake can. The old executable had no seats
// and simply named the best one the driver.
//
// The helicopter has no driver's seat. Its driver is the best pilot aboard (the
// Pilot trait, or being Skyrider), chosen at the same moments, on any screen. What
// a pilot does is in VRPilot.h.
//
// The Driver trait (settings in Skills_Settings.ini, VRTraits.h):
//   - A group in a vehicle travels faster while a driver with the trait is at the
//     wheel and awake. How that combines with 1.13's survivalists, who speed up
//     any group, is a setting: the better of the two, both added, or both
//     multiplied. (The old executable's partner for this was the ranger, which
//     1.13 has since turned into the survivalist.)
//   - A vehicle uses less fuel for every awake driver with the trait aboard,
//     whether at the wheel or not.

#include "types.h"

class SOLDIERTYPE;
struct GROUP;

// TRUE if an awake driver with the trait is at the wheel of this group's vehicle.
BOOLEAN VRDriverAtTheWheel( GROUP* pGroup );

// GetSectorMvtTimeForGroup (Strategic/Strategic Movement.cpp): TRUE if this group has
// a reason to travel faster or slower that V:R looks after: a driver at the wheel, a
// survivalist aboard (see VRVehicleTraverseTime), or a passenger's background
// (see VRVehicleTravelBackground).
BOOLEAN VRVehicleBonusAboard( GROUP* pGroup );

// The same function: the background bonus of a group in a vehicle, in per cent, for
// BG_TRAVEL_CAR or BG_TRAVEL_AIR: the best of its passengers', by 1.13's rule (from
// -20 up). 1.13 works this out only for groups on foot and handed a vehicle the
// figure of the last group on foot it timed, or -20, a fifth slower, if it had timed
// none yet.
INT16 VRVehicleTravelBackground( GROUP* pGroup, UINT16 usBackground );

// The survivalists' reduction for this group, in per cent, as VRVehicleTraverseTime
// counts it (for the test driver).
FLOAT VRSurvivalistsPercent( GROUP* pGroup );

// The same function: the time a vehicle group needs for a sector, given the time
// before any reduction. The survivalists counted are the vehicle's own passengers,
// by 1.13's rule (every one aboard, at most MAX_STACKABLE_LESS_TRAVEL_TIME_BONUSES of
// [Survival], with 1.13's diminishing returns). 1.13 itself counts survivalists only
// for groups on foot and hands a vehicle whatever it last counted for some group on
// foot, its own passengers left out.
INT32 VRVehicleTraverseTime( GROUP* pGroup, INT32 iTime );

// GroupArrivedAtSector (the same file): how much fuel a vehicle burns per minute
// of travel, given 1.13's figure.
INT32 VRFuelPerMinute( GROUP* pGroup, INT32 iUsual );

// Someone has got into or out of this vehicle (Tactical/Vehicles.cpp): on the map
// screen, put the best driver at the wheel.
void VRSeatBestDriver( INT32 iVehicleId );

// A merc has fallen asleep or woken up (Strategic/Assignments.cpp): the same, for
// the vehicle he is in.
void VRDriverSleepsOrWakes( SOLDIERTYPE* pSoldier );

// How well a soldier flies: 0 not at all, 1 flyboy, 2 ace. Skyrider is an ace.
UINT8 VRPilotLevel( const SOLDIERTYPE* pSoldier );

#endif
