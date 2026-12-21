#ifndef VR_ARRIVAL_H
#define VR_ARRIVAL_H

// Hired mercs arrive by parachute, scattered around the drop point; Skyrider's passengers and enemy
// troops keep 1.13's helicopter and rope. Without V:R's pictures in the data everybody uses the rope.
// Not saved: a game loaded in the middle of a drop shows the rope for the rest of it.

#include "types.h"
#include "Overhead Types.h"

class SOLDIERTYPE;

// AddMercToHeli: a soldier takes a seat for the next drop.
void VRSeatedForDrop( SoldierID ubID );

// HandleHeliDrop: a parachutist's own landing tile; the drop point for anyone else.
INT32 VRLandingTile( SoldierID ubID, INT32 sDropPoint );

BOOLEAN VRDropIsByParachute( void );

// DetermineSoldierAnimationSurface: the parachute's picture in place of the rope's.
UINT16 VRArrivalSurface( SOLDIERTYPE* pSoldier, UINT16 usAnimState, UINT16 usAnimSurface );

// RenderTiles: a parachutist is one picture, not 1.13's layers.
BOOLEAN VRDrawnWhole( SOLDIERTYPE* pSoldier );

// The aircraft's picture for a parachute drop; NULL: the helicopter's.
const char* VRDropAircraftPicture( void );

// Starts the aircraft's sound for a parachute drop; NO_SAMPLE: the helicopter's.
UINT32 VRDropAircraftSound( void );

// HireMerc: gives the used parachute.
void VRMercHired( SoldierID ubID );

// For tests.
typedef void ( *VRArrivalLog )( const char* format, ... );
void VRArrivalTestWrite( const char* szLabel, VRArrivalLog Log );

#endif
