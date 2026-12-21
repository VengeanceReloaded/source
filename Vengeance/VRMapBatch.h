#ifndef VR_MAP_BATCH_H
#define VR_MAP_BATCH_H

// The map editor's batch modes: started with a switch, it goes through all maps and closes
// (Utils/MapUtility.cpp). 1.13 has -DOMAPS (radar maps) and -DOMAPSCNV (also saves maps in old formats).
//
// -VRRESAVEALL loads and saves every map, to check that a resave changes nothing.
// Saving modes load in edit mode: otherwise the loaders roll items' chances and drop placements and
// lights, and the saved map would lose them for good.
//
// Each map gets a line in vr_map_batch.log; maps already in it are skipped, so a run can be started
// again. Below 700 megabytes of free address space it writes "RESTART" and closes.

// -VREDGEPOINTS saves nothing; logs to vr_edgepoints.log the edge points that cannot be reached from
// their side's entry point (the map's centre if none): arriving groups would be stuck there. Takes only
// the maps in vr_edgepoints_maps.txt if that exists.

// -VREDGEPOINTSSAVE saves the maps in that list, which makes their edge points anew; the old ones go to
// the log. Without the list it does nothing.

// -VRTANKPLACES saves nothing; logs to vr_tankplaces.log the tank places it would add to surface maps
// with enemies, and 2 spares. -VRTANKPLACESSAVE adds them, only to maps in vr_tankplaces_maps.txt
// ("<map file> <number>" a line). See VRTankPlaces.h.

// -VRTILEDUMP logs a fingerprint of each map's tiles, structures, ground and step costs to
// vr_tiledump.log. It does not depend on tile numbers, so two builds can be compared; what follows the
// "|" is not part of it. Maps in vr_tiledump_detail.txt are also written out in words; the one in
// vr_tiledump_place.txt tests pool tiles through a save and a load, as VRPOOL_<map>.

#include "types.h"

// Started with one of V:R's switches.
BOOLEAN VRMapBatchRuns( void );
BOOLEAN VRMapBatchSavesEveryMap( void );		// -VRRESAVEALL
BOOLEAN VRMapBatchChecksEdgepoints( void );	// -VREDGEPOINTS
BOOLEAN VRMapBatchSavesEdgepoints( void );	// -VREDGEPOINTSSAVE
BOOLEAN VRMapBatchFindsTankPlaces( void );	// -VRTANKPLACES
BOOLEAN VRMapBatchWritesTankPlaces( void );	// -VRTANKPLACESSAVE
BOOLEAN VRMapBatchDumpsTiles( void );		// -VRTILEDUMP

// 1.13's converting switch or V:R's.
BOOLEAN VRMapBatchSaves( void );

// In edit mode: saving runs, and the one that finds tank places.
BOOLEAN VRMapBatchLoadsAsEditor( void );

// Handled by an earlier start, or this start is closing for want of memory.
BOOLEAN VRMapBatchSkipsThisMap( const char* szFileName );

// fCurrentFormat: read in the format this code base writes.
BOOLEAN VRMapBatchSavesThisMap( const char* szFileName, FLOAT dMajorMapVersion, UINT8 ubMinorMapVersion, BOOLEAN fCurrentFormat );

#endif
