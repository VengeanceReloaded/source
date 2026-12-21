#ifndef VR_VEHICLE_ARRIVAL_H
#define VR_VEHICLE_ARRIVAL_H

// Where an enemy tank or jeep arriving with a group stands. 1.13 takes the nearest tile where it fits in any
// direction, even if it cannot drive from there. Here it must be reachable from the edge point and leave room
// to drive inward; radius 12, then 24, then 40, then 1.13's own choice.

#include "types.h"

struct SOLDIERTYPE;

// Hook in Soldier Add.cpp: TRUE when it chose, skipping 1.13's search.
BOOLEAN VRVehicleArrivalSpot( SOLDIERTYPE* pSoldier, INT32* psGridNo, UINT8* pubDirection );

// Puts a garrison's bought tanks, then jeeps, on free tank places. V:R's maps draw these as army or elite
// soldiers, so 1.13 would fill them with soldiers. Must run after placements are counted and before any is
// filled; lowers the numbers by what was placed.
void VRPlaceVehiclesOnMappedTankPlaces( UINT16& usTanks, UINT16& usJeeps, UINT16& usMaxNum );

BOOLEAN VRVehicleFitsFacing( SOLDIERTYPE* pSoldier, INT32 sGridNo, UINT8 ubDirection );

#endif
