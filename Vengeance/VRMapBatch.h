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
// With vr_edgepoints_maps.txt in the working folder (a map file name a line, # begins a comment) it loads only those.

// V:R's -VREDGEPOINTSSAVE makes a map's edge points anew (14 December 2026, A7: its west and east points were all
// above the cliff that cuts the map in two, because 1.13 spread every side's points from the north entry; see
// GenerateMapEdgepoints in TileEngine/Map Edgepoints.cpp). It loads only the maps named in vr_edgepoints_maps.txt,
// writes their edge points as they were to vr_edgepoints.log, and saves them, which makes the points anew. Without
// the list it loads and saves nothing. Runner: stock-test\tools\edge_points_save.ps1, which puts only the edge point
// block of the editor's save into the map's original bytes (a resave is not byte-stable: VRTankPlaces.h).

// V:R's -VRTANKPLACES and -VRTANKPLACESSAVE give the surface maps reasonable places for enemy tanks and jeeps
// (VRTankPlaces.h; Andrzej, 10 December 2026: "I'd prefer written, with dynamic as a fallback").
// -VRTANKPLACES saves no map. For every surface map with enemy placements it writes to vr_tankplaces.log the places it
// would add, so that the map has 2 tank places with the mappers' own, and 2 spare places besides, with the map's enemy
// placements, its mappers' tank places and its entry points, for pictures (stock-test\tools\tank_places.py).
// -VRTANKPLACESSAVE adds the places as vehicle-only placements and saves the map, only for the maps listed in
// vr_tankplaces_maps.txt in the working folder ("<map file> <tank places it is to have>" a line); without that file it
// saves nothing. With the file, the finding run too takes its numbers and passes over the maps not in it.
// Both load the maps in edit mode, as the saving switches do, so both see the same placements and choose the same
// places. Runner: stock-test\tools\tank_places.ps1.

// V:R's -VRTILEDUMP loads every map and saves none (11 December 2026, for the tile pool: VRTilePool.h).
// For each map it writes a line to vr_tiledump.log: the tileset, and for each of the six tile layers the number of
// tiles and a fingerprint of them, then fingerprints of the structures standing in the map, of the ground under every
// tile and of the cost of every step. A tile goes into the fingerprint as the name of its slot in the tile list, its
// place in the slot, the file the slot was loaded from, its picture's properties, its structure data and its shadow
// partner, never as a number of the list: two builds whose lists differ must give the same line for the same map,
// and a line that differs means the map is drawn or built differently. After a "|" the line has what is not part of
// the fingerprint: milliseconds since the map before, tiles in the list, megabytes of address space still free.
// A map named in vr_tiledump_detail.txt (a file name a line) also gets vr_tiledump_<map>.txt with every tile in words.
// The map named in vr_tiledump_place.txt (one file name) also gets pool tiles put in (the first pool type of every
// base type, the sandbags and the wire), as the editor's paste does, is saved as VRPOOL_<map> into the write profile,
// read back and dumped in words: the tile pool through a save and a load of a map file.
// Compare two runs with Vengeance\tools\tile_dump_compare.py; runner: Vengeance\tools\tile_dump.ps1.

#include "types.h"

// Ja2/Init.cpp: the editor was started with one of V:R's switches.
BOOLEAN VRMapBatchRuns( void );
BOOLEAN VRMapBatchSavesEveryMap( void );		// -VRRESAVEALL
BOOLEAN VRMapBatchChecksEdgepoints( void );	// -VREDGEPOINTS
BOOLEAN VRMapBatchSavesEdgepoints( void );	// -VREDGEPOINTSSAVE
BOOLEAN VRMapBatchFindsTankPlaces( void );	// -VRTANKPLACES
BOOLEAN VRMapBatchWritesTankPlaces( void );	// -VRTANKPLACESSAVE
BOOLEAN VRMapBatchDumpsTiles( void );		// -VRTILEDUMP

// Utils/MapUtility.cpp: this run saves maps (1.13's converting switch or V:R's).
BOOLEAN VRMapBatchSaves( void );

// Utils/MapUtility.cpp: this run loads the maps in edit mode (it saves them, or it finds tank places).
BOOLEAN VRMapBatchLoadsAsEditor( void );

// Utils/MapUtility.cpp, before a map is loaded: it was handled by an earlier start of
// this run, or this start is closing for want of memory.
BOOLEAN VRMapBatchSkipsThisMap( const char* szFileName );

// Utils/MapUtility.cpp, after a map was loaded: whether it is to be saved.
// fCurrentFormat: the map was read in the format this code base writes.
BOOLEAN VRMapBatchSavesThisMap( const char* szFileName, FLOAT dMajorMapVersion, UINT8 ubMinorMapVersion, BOOLEAN fCurrentFormat );

#endif
