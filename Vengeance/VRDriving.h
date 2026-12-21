#ifndef VR_DRIVING_H
#define VR_DRIVING_H

// Who drives, and what the Driver trait does. The map screen has no seats to click, so V:R puts the best
// driver at the wheel there; a helicopter's driver is the best pilot aboard (VRPilot.h), on any screen.
// The trait makes a vehicle faster (driver at the wheel, awake) and saves fuel (every awake one aboard).
// How it combines with survivalists is a setting in Skills_Settings.ini.

#include "types.h"

class SOLDIERTYPE;
struct GROUP;

BOOLEAN VRDriverAtTheWheel( GROUP* pGroup );

// GetSectorMvtTimeForGroup: a driver, a survivalist or a passenger's background changes the travel time.
BOOLEAN VRVehicleBonusAboard( GROUP* pGroup );

// In per cent: the best of the passengers', from -20 up (BG_TRAVEL_CAR or BG_TRAVEL_AIR). 1.13 gives a
// vehicle the figure of the last group on foot it timed.
INT16 VRVehicleTravelBackground( GROUP* pGroup, UINT16 usBackground );

// Reduction in per cent; for tests.
FLOAT VRSurvivalistsPercent( GROUP* pGroup );

// Time for a sector, iTime being before any reduction. Counts the vehicle's own survivalists; 1.13 hands
// it whatever it last counted for a group on foot.
INT32 VRVehicleTraverseTime( GROUP* pGroup, INT32 iTime );

// GroupArrivedAtSector: fuel per minute, given 1.13's figure.
INT32 VRFuelPerMinute( GROUP* pGroup, INT32 iUsual );

// Someone got in or out: on the map screen, seat the best driver.
void VRSeatBestDriver( INT32 iVehicleId );

// The same, for the vehicle he is in.
void VRDriverSleepsOrWakes( SOLDIERTYPE* pSoldier );

// 0 not at all, 1 flyboy, 2 ace (also Skyrider).
UINT8 VRPilotLevel( const SOLDIERTYPE* pSoldier );

#endif
