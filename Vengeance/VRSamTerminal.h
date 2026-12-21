#ifndef VR_SAM_TERMINAL_H
#define VR_SAM_TERMINAL_H

// Control terminal of a SAM site whose tileset has no control.sti: N16 (the Airfield, tileset 48).
// Its terminal is tile pool type 404 (VRTilePool.h), control.sti of tileset 24; tileset 47's copy
// (543) would turn to rubble when damaged. Only 1.13's repair needs the type: it assumes EIGHTISTRUCT.

#include "types.h"

// EIGHTISTRUCT where the sector's tileset has control.sti there, else the pool's terminal.
// For UpdateSAMDoneRepair; an unloaded sector's tileset is read from its map file.
UINT32 VRSamTerminalType( INT16 sSectorX, INT16 sSectorY );

// --- for tests
typedef void ( *VRSamTerminalLog )( const char* format, ... );
// "": every SAM's sector, tileset, terminal type; the loaded SAM's tiles and condition. "look": show the
// terminal without the roof. "blast": set off explosive iItem on it. "repair": condition 100, then repair.
void VRSamTerminalTest( const char* szWhat, INT32 iItem, VRSamTerminalLog Log );

#endif
