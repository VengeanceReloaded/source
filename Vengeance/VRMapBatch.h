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
// Every map the batch handles gets a line in vr_map_batch.log beside the executable's
// working folder: its name, the format it was read in and whether it was saved.

#include "types.h"

// Ja2/Init.cpp: the editor was started with V:R's switch.
BOOLEAN VRMapBatchSavesEveryMap( void );

// Utils/MapUtility.cpp: this run saves maps (1.13's converting switch or V:R's).
BOOLEAN VRMapBatchSaves( void );

// Utils/MapUtility.cpp, after a map was loaded: whether it is to be saved.
// fCurrentFormat: the map was read in the format this code base writes.
BOOLEAN VRMapBatchSavesThisMap( const char* szFileName, FLOAT dMajorMapVersion, UINT8 ubMinorMapVersion, BOOLEAN fCurrentFormat );

#endif
