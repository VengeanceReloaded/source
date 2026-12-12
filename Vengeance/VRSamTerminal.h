#ifndef VR_SAM_TERMINAL_H
#define VR_SAM_TERMINAL_H

// The control terminal of a SAM site on a map whose tileset has no terminal graphic.
//
// V:R's fifth SAM stands in N16 (the Airfield). No map ever had its control terminal: N16's tileset (48, QUEEN'S
// AIRPORT) keeps other furniture in the slot where the SAM tilesets keep control.sti, so the SAM could be captured
// and never sabotaged. Andrzej, 28 November 2026: "Yes, leave it for now"; 12 December, asked again with the tile
// pool built: "N16 - yeah, we could."; asked where it stands, the north building or by the launchers:
// "North building".
//
// The terminal on N16's map is a tile of the tile pool (VRTilePool.h): pool type 404, control.sti of tileset 24
// (its structure data turns the working terminal into the damaged one, as on the other SAM maps; the copy of
// tileset 47, pool type 543, turns into rubble). It is put on the map by Vengeance/tools/map_pool_place.py.
//
// 1.13 changes the damaged terminal back into the working one when the SAM is repaired (UpdateSAMDoneRepair,
// TileEngine/Explosion Control.cpp), and names the graphic by the fixed slot EIGHTISTRUCT. That is the one place
// where the game has to know which type the terminal is; the damage itself goes by the tiles of SamSites.xml and by
// the graphic's own structure data, whatever its type.

#include "types.h"

// The tile type of the control terminal on the map of this surface sector: EIGHTISTRUCT where the map's tileset has
// control.sti in that slot (the base tileset's row counted where the tileset leaves the slot empty), else the tile
// pool's terminal. The tileset is the loaded one if the sector is loaded, else it is read from the head of the
// sector's map file. Hooked into UpdateSAMDoneRepair.
UINT32 VRSamTerminalType( INT16 sSectorX, INT16 sSectorY );

// ---- for tests (VRTest.h: the step samterminal)
typedef void ( *VRSamTerminalLog )( const char* format, ... );
// szWhat "": every SAM's sector, tileset and terminal type; for the loaded sector's SAM what stands on its two
//            tiles (the working or the damaged graphic, the structure) and the SAM's condition.
// "look":    the view goes to the terminal and its room is shown without the roof (for a picture).
// "blast":   the explosive iItem goes off on the terminal's tile.
// "repair":  the SAM's condition is set to 100 and the game's own repair step is called.
void VRSamTerminalTest( const char* szWhat, INT32 iItem, VRSamTerminalLog Log );

#endif
