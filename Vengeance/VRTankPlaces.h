#ifndef VR_TANK_PLACES_H
#define VR_TANK_PLACES_H

// Reasonable places for an enemy tank or jeep on a surface map. The map editor's batch writes them
// into the maps (VRMapBatch); the game picks one when no free place is left.
//
// Written places are of class SOLDIER_CLASS_TANK, which 1.13's soldier passes never fill. The mappers'
// are soldier placements drawn as tanks, and 1.13 makes a tank of any soldier put there.

#include "types.h"
#include <string>

struct SOLDIERINITNODE;

#define VR_TANK_PLACES_MAX		8

// Best first, at most VR_TANK_PLACES_MAX; returns how many. Keeps apart from the map's tank places
// and from psAlsoApart.
UINT8 VRFindTankPlaces( UINT8 ubWanted, INT32* psPlaces, UINT8* pubDirections, const INT32* psAlsoApart = NULL, UINT8 ubAlsoApart = 0 );

// An enemy placement drawn as a tank. fVehicleOnly: only written ones (class tank or jeep).
BOOLEAN VRIsTankPlace( const SOLDIERINITNODE* curr );
BOOLEAN VRIsVehicleOnlyPlace( const SOLDIERINITNODE* curr );

// Fills up to ubTotal tank places, the mappers' included. Returns how many were added.
UINT8 VRAddTankPlacesToMap( UINT8 ubTotal, INT32* psAdded, UINT8* pubDirections );

// The game (hooks in Strategic/Queen Command.cpp and Tactical/Soldier Init List.cpp)

// 1.13 takes the number of placements as the most enemies a map holds; vehicle-only places
// that no vehicle needs are taken off.
UINT32 VRMostEnemiesOnMap( UINT32 uiPlacements, INT16 sSectorX, INT16 sSectorY );

// Instead of 1.13's "any free outdoor placement". Lowers the numbers by what was placed.
void VRPlaceVehiclesOnFoundPlaces( UINT16& usTanks, UINT16& usJeeps, UINT16& usMaxNum );

// Before 1.13's last passes: free vehicle-only places become plain army ones, so a soldier there
// is no tank.
void VRVehicleOnlyPlacesToSoldierPlaces( void );

// For the test step "garrison": a line per vehicle; taking the report empties it.
void VRTankPlacesNote( const char* szFormat, ... );
std::string VRTankPlacesTakeReport( void );

#endif
