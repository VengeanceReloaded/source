#ifndef VR_ARRIVAL_H
#define VR_ARRIVAL_H

// Hired mercs arrive by parachute.
//
// Old V:R had no code for this. It replaced four of the game's files: the three
// pictures of a body sliding down the helicopter's rope (a parachute descent in
// their place), the helicopter's picture (an empty one) and its sound; and it put a
// used parachute (item 3001) into the pack of every merc it hired. Every arrival by
// "helicopter" was therefore a parachute drop.
//
// 1.13 has since got real helicopter arrivals of its own: Skyrider setting a squad
// down in a hostile sector, and the enemy's helicopters landing troops. Andrzej,
// 5 December 2026: "I think we could still use this for new arrivals, while using
// the heli one for actual helicopter arrivals. The idea is that when hired, they're
// being dropped from a plane, especially for inital arrival in Omerta at the start
// of the game."
//
// So V:R's four files have names of their own now (the data session renames them,
// which lets the game's own show again):
//   ANIMS\S_MERC\S_PARADRP.STI, ANIMS\M_MERC\M_PARADRP.STI, ANIMS\F_MERC\F_PARADRP.STI
//   TILECACHE\VR_PLANE.STI      the aircraft over the drop (V:R's is empty)
//   SOUNDS\VR_PLANE.WAV         its sound
// and the code picks, for each run of the drop sequence (Tactical/Merc Entering.cpp):
//   - a merc of the player's who is set down by Skyrider (SOLDIER_AIRDROP when he
//     takes his seat) and every soldier of the enemy's: the helicopter and the rope;
//   - any other merc of the player's, which is a hired one arriving: the parachute.
// A parachutist is drawn whole, from V:R's one picture, not from the layers 1.13 puts
// together for a merc (head, torso, legs, gear): those exist for the rope only.
// If V:R's pictures are not in the data, everybody comes down the rope.
//
// Parachutists come down scattered (Andrzej, 5 December 2026, on seeing the first
// drop: "Can we drop them around the sector? I think it's highly unlikely a whole
// squad would be able to land in such a small radius when using parachutes?"). The
// rope sets everyone down at the drop point. A parachutist gets a tile of his own,
// picked at random within VR_DROP_SCATTER tiles of the drop point (a quarter of the
// map's width; "Make it wider", he said of the first try's 20): one a person can
// walk to from the drop point, on the ground, not in water, not under a roof or in a
// room, and at least VR_DROP_APART tiles from every other landing of the same drop.
// As most of them come down out of sight of the drop point, the view goes to the
// first of every group of three that leaves the aircraft.
//
// Not kept in a saved game: a game loaded while mercs are in the air shows the rope
// for the rest of that drop.

#include "types.h"
#include "Overhead Types.h"

class SOLDIERTYPE;

// AddMercToHeli (Tactical/Merc Entering.cpp): a soldier takes a seat for the next drop.
void VRSeatedForDrop( SoldierID ubID );

// HandleHeliDrop (Merc Entering.cpp), where a soldier leaving the aircraft is given
// the tile he is put down at: a parachutist's own tile; the drop point for anyone else.
INT32 VRLandingTile( SoldierID ubID, INT32 sDropPoint );

// The drop being set up or running is a parachute drop.
BOOLEAN VRDropIsByParachute( void );

// DetermineSoldierAnimationSurface (Tactical/Animation Control.cpp): the picture a
// soldier's animation is drawn from; the parachute's in place of the rope's.
UINT16 VRArrivalSurface( SOLDIERTYPE* pSoldier, UINT16 usAnimState, UINT16 usAnimSurface );

// RenderTiles (TileEngine/renderworld.cpp): this soldier is drawn whole, not in layers.
BOOLEAN VRDrawnWhole( SOLDIERTYPE* pSoldier );

// Merc Entering.cpp, where the helicopter's picture is chosen: the aircraft's picture
// for a parachute drop, or NULL for the helicopter's own.
const char* VRDropAircraftPicture( void );

// StartHelicopterRun (Merc Entering.cpp): starts the aircraft's sound for a parachute
// drop and gives its handle; NO_SAMPLE for the helicopter's own.
UINT32 VRDropAircraftSound( void );

// HireMerc (Tactical/Merc Hiring.cpp): a merc has been hired and gets what a new
// arrival carries: the used parachute.
void VRMercHired( SoldierID ubID );

// For tests (VRTest.h: the step arrival), with the test's log: what kind of drop is set up, whether V:R's
// pictures are in the data, and for every merc of the player's his animation, the picture it is drawn from,
// whether he is a parachutist and how many used parachutes he carries.
typedef void ( *VRArrivalLog )( const char* format, ... );
void VRArrivalTestWrite( const char* szLabel, VRArrivalLog Log );

#endif
