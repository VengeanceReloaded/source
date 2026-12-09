#ifndef VR_VEHICLE_ARRIVAL_H
#define VR_VEHICLE_ARRIVAL_H

// Where an enemy tank or jeep that arrives with a group stands on the map.
//
// A group that comes into a sector during a fight, or through "Go to sector" on the pre-battle panel, enters at
// the map's edge points, the soldiers given the direction into the map. For a vehicle, 1.13
// (FindGridNoFromSweetSpotWithStructDataUsingGivenDirectionFirst in Tactical/Soldier Add.cpp) takes the tile nearest
// the edge point, within 12, where the vehicle's shape fits facing any direction, and it does not ask whether the
// vehicle can turn or drive from there; if no tile fits it puts the vehicle on the edge point as it is. On 9 December
// the test enemy_vehicles.txt saw an enemy jeep come in on A9's east edge, on the last tile of the map, facing out of
// it: the game found no path from there, and the jeep never moved, turned or fired in five turns (the tank of the same
// group, eight tiles away, drove and fought).
//
// Here, for an enemy tank or jeep of an arriving group (not one of a map's own placements), the nearest tile within 12
// of the edge point is taken where it is reachable from there, the vehicle fits facing into the map (the direction the
// game gave it), and it still fits one and two tiles further in that direction, so it can drive into the map, and
// turn its weapon where it stands. If no tile within 12 fits, the search goes
// on within 24, then 40 (a second run the same day saw a tank left on an edge tile of A9 that fitted no direction,
// where 1.13 had found nothing within 12 either). Only if none of these finds a tile does 1.13's own choice stand.

#include "types.h"

struct SOLDIERTYPE;

// The hook in Tactical/Soldier Add.cpp: TRUE when it chose the tile and the direction, so that 1.13's search is skipped.
BOOLEAN VRVehicleArrivalSpot( SOLDIERTYPE* pSoldier, INT32* psGridNo, UINT8* pubDirection );

// Whether the vehicle's shape fits on a tile facing a direction (for the test driver).
BOOLEAN VRVehicleFitsFacing( SOLDIERTYPE* pSoldier, INT32 sGridNo, UINT8 ubDirection );

#endif
