#ifndef VR_MAP_BATCH_H
#define VR_MAP_BATCH_H

// The map editor's batch modes: the editor started with a switch goes through every
// map of the game's folders by itself and closes (Utils/MapUtility.cpp).
//
// 1.13 has two: -DOMAPS loads every map and makes its radar map; -DOMAPSCNV also
// saves every map that is not in the current format (8.0), which is how V:R's 97
// oldest maps were converted on 26 November 2026.
//
// V:R adds -VRRESAVEALL: every map is loaded and saved, also one that is in the
// current format already. It is for checking the editor itself: a map saved by this
// code base, read back by it and saved again must come out the same, byte for byte
// (stock-test\tools\roundtrip_maps.ps1 runs it twice and compares). A converting run
// skips maps of the current format, so it never reads its own work back.
//
// Both saving modes load and save in edit mode, as the editor does when a map is
// opened by hand: outside it the loaders apply the game's rules (each item's chance
// not to exist is rolled, absent characters' placements and lights of another time
// of day are left out), and a saved map would have lost all of that for good.
//
// Every map the batch handles gets a line in vr_map_batch.log in the executable's
// working folder: its name, the format it was read in, whether it was saved, and the
// megabytes of address space the editor could still take at that moment.
//
// V:R's switch can be started again and goes on where it stopped: a map that has its
// line in the log is passed over. A run that is down to 700 megabytes writes a line
// "RESTART" and closes (until 5 December 2026 the editor lost 3.7 megabytes with
// every map, to shade tables of the overview's colour variant that were never
// freed, and the first run died at its 212th map; since the fix in
// TileEngine/overhead map.cpp one start goes through all maps); the script roundtrip_maps.ps1 in stock-test/tools starts it again.

// V:R's -VREDGEPOINTS loads every map and saves none. For each side it spreads out from that side's entry point (the
// map's centre where the side has none) as a walker would, and writes to vr_edgepoints.log every edge point of the
// side that cannot be reached: the editor makes the edge points by spreading out from the entry points, so such a point
// is left from an older state of the map, and a soldier or vehicle of a group that arrives there has no way into the
// map (9 December 2026: an enemy robot stood on such a point of A9's east edge, tile 1203, through a whole fight).
// It skips maps already in vr_map_batch.log and restarts as the saving switch does.

#include "types.h"

// Ja2/Init.cpp: the editor was started with one of V:R's switches.
BOOLEAN VRMapBatchRuns( void );
BOOLEAN VRMapBatchSavesEveryMap( void );		// -VRRESAVEALL
BOOLEAN VRMapBatchChecksEdgepoints( void );	// -VREDGEPOINTS

// Utils/MapUtility.cpp: this run saves maps (1.13's converting switch or V:R's).
BOOLEAN VRMapBatchSaves( void );

// Utils/MapUtility.cpp, before a map is loaded: it was handled by an earlier start of
// this run, or this start is closing for want of memory.
BOOLEAN VRMapBatchSkipsThisMap( const char* szFileName );

// Utils/MapUtility.cpp, after a map was loaded: whether it is to be saved.
// fCurrentFormat: the map was read in the format this code base writes.
BOOLEAN VRMapBatchSavesThisMap( const char* szFileName, FLOAT dMajorMapVersion, UINT8 ubMinorMapVersion, BOOLEAN fCurrentFormat );

#endif
