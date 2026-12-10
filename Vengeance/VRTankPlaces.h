#ifndef VR_TANK_PLACES_H
#define VR_TANK_PLACES_H

// Reasonable places for an enemy tank or jeep on a surface map: the rules, shared by the map editor's batch (which
// writes such places into the maps, VRMapBatch) and by the game (which picks one when a garrison's tank or jeep has no
// place on the map left).
//
// Andrzej, 10 December 2026: "I'd prefer written, with dynamic as a fallback."
//
// A tile is a reasonable place when
//   - it can be reached on foot from the map's entry points (north, east, south, west, the centre and the isolated
//     point, as the edge point check spreads out from them);
//   - it is outdoors, on road or open ground (flat ground, road, grass), and so are the eight tiles around it;
//   - a tank's shape (TANK_NW, the hull every bought tank has) and a combat jeep's fit there facing every direction;
//   - no door and no exit grid is within 3 tiles, the visible map goes on for at least 6 tiles in every direction,
//     and no entry point is within 10 tiles (the player's people come in there);
//   - no placement of anyone stands within 2 tiles;
//   - at least one enemy placement (not a tank's) is within 12 tiles: it belongs to the garrison's own ground;
//   - no other tank place (the mappers' or one chosen before) is within 8 tiles.
// Of these the one with the most enemy placements within 12 tiles wins, a road tile counting as 3 more, the nearest
// enemy placement as a tie-break; then the next, at least 8 tiles from the first, and so on.
//
// The places written into the maps are vehicle-only placements: enemy team, class SOLDIER_CLASS_TANK, drawn as TANK_NW,
// no detailed information, no priority existence, orders stationary. The mappers' own tank places are army or elite
// placements drawn as tanks, and 1.13 makes a tank of any soldier put on a placement drawn as a tank: a written place
// of the mappers' kind would have turned a garrison soldier into an extra tank on every visit. 1.13's own soldier
// passes never fill a placement of the tank class; what the game does with them is in VRTankPlaces.cpp.

#include "types.h"
#include <string>

struct SOLDIERINITNODE;

#define VR_TANK_PLACES_MAX		8

// The reasonable places on the loaded map, best first, at most ubWanted of them (no more than VR_TANK_PLACES_MAX);
// the direction each faces (towards the nearest entry point). Returns how many were found.
// The tank places already among the map's placements are kept apart from; so are the tiles in psAlsoApart.
UINT8 VRFindTankPlaces( UINT8 ubWanted, INT32* psPlaces, UINT8* pubDirections, const INT32* psAlsoApart = NULL, UINT8 ubAlsoApart = 0 );

// A placement drawn as a tank (TANK_NW or TANK_NE) of the enemy team; fVehicleOnly: one of the written vehicle-only
// places (class tank or jeep), not one of the mappers' soldier placements.
BOOLEAN VRIsTankPlace( const SOLDIERINITNODE* curr );
BOOLEAN VRIsVehicleOnlyPlace( const SOLDIERINITNODE* curr );

// The map editor's batch: the loaded map gets vehicle-only placements on the places VRFindTankPlaces chooses, until it
// has ubTotal tank places with the mappers' own. Returns how many were added; the places are in psAdded.
UINT8 VRAddTankPlacesToMap( UINT8 ubTotal, INT32* psAdded, UINT8* pubDirections );

// ------------------------------------------------------------------------------------------------------------------
// The game (hooks in Strategic/Queen Command.cpp and Tactical/Soldier Init List.cpp)

// PrepareEnemyForSectorBattle counts the map's enemy placements as the most enemies the map can hold. A vehicle-only
// place counts only while the sector has a tank or jeep to stand on it, so that the written places hold no more
// soldiers than the map did before. Returns the count with the places no vehicle needs taken off.
UINT32 VRMostEnemiesOnMap( UINT32 uiPlacements, INT16 sSectorX, INT16 sSectorY );

// AddSoldierInitListEnemyDefenceSoldiers, after the map's tank places (VRPlaceVehiclesOnMappedTankPlaces): each tank
// and jeep still without a place gets a free enemy placement moved to a reasonable place, instead of 1.13's "any free
// outdoor placement" pass. The numbers go down by what was placed.
void VRPlaceVehiclesOnFoundPlaces( UINT16& usTanks, UINT16& usJeeps, UINT16& usMaxNum );

// AddSoldierInitListEnemyDefenceSoldiers, before 1.13's last passes put whoever is left on any free placement: the
// vehicle-only places still free become plain army placements with a soldier's body, so a soldier put there stands
// there as a soldier, never as a tank.
void VRVehicleOnlyPlacesToSoldierPlaces( void );

// What the placing above did, for the test driver ("garrison" in VRTest.h): one line per tank or jeep; taking it
// empties it. VRTankPlacesNote adds a line (kept short: at most a few thousand characters wait to be taken).
void VRTankPlacesNote( const char* szFormat, ... );
std::string VRTankPlacesTakeReport( void );

#endif
