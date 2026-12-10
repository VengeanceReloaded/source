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

// A garrison's bought tanks (and jeeps) on the map's tank places. When the enemies of a sector are put on the map
// (AddSoldierInitListEnemyDefenceSoldiers in Tactical/Soldier Init List.cpp), 1.13 puts a tank on a placement of the
// class tank, and V:R's maps have none: their 58 tanks are placements of army or elite soldiers drawn as tanks, which
// the garrison's soldiers fill. A bought tank went to any free outdoor place. Andrzej, 9 December: "yes, they should
// prioritse what mappers gave them". So before any other placement is filled, each tank the sector has takes a free
// enemy placement drawn as a tank (keeping its hull, north-west or north-east), and each jeep a free one left after the
// tanks (my choice: the mapper made room for a vehicle there). What is left of those places is filled as before.
// After the mappers' places come the vehicle-only places the map editor's batch wrote into the maps (VRTankPlaces.h,
// 10 December 2026); a tank or jeep left without either stands on a place the game finds by the same rules.
// The hook: called after the placements are counted and before the first of them is filled; the numbers go down by
// what was placed.
void VRPlaceVehiclesOnMappedTankPlaces( UINT16& usTanks, UINT16& usJeeps, UINT16& usMaxNum );

// Whether the vehicle's shape fits on a tile facing a direction (for the test driver).
BOOLEAN VRVehicleFitsFacing( SOLDIERTYPE* pSoldier, INT32 sGridNo, UINT8 ubDirection );

#endif
