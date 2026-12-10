#ifndef VR_COMMON_TILE_LIST_H
#define VR_COMMON_TILE_LIST_H

// The common tile slots: tiles that are the same on every map, whatever its tileset. What they are and why is in
// VRCommonTiles.h. This file is only the list, in a form TileEngine/TileDat.h and TileDat.cpp can take with one line
// each; it must not include anything.
//
// A line of the list is one pair of slots, a structure and its shadow:
//   the structure's slot, the shadow's slot, the picture file, the shadow's file, the tiles each of the two holds.
// The files are read from the base tileset's folder, TILESETS\0\ (the small pictures of the overview map from
// TILESETS\0\T\). A file with fewer pictures than the slot holds is padded, one with more is cut, as 1.13 does.
//
// New pairs go at the end. A map file names a common slot by its place in this list (VRTileTypeToMapFile), so a
// pair must not be taken out or moved once maps have been saved with it.
#define VR_COMMON_SLOTS( X ) \
	X( VRSANDBAG,	VRSANDBAGSHADOW,	"sandbag.sti",	"sandbags.sti",	10 ) \
	X( VRWIRE,		VRWIRESHADOW,		"spot_1.sti",	"spot_1s.sti",	10 )

// TileDat.h, the list of slots (enum TileTypeDefines), after the last slot a map can hold.
#define VR_X_SLOT_NAMES( s, sh, f, fs, n )		s, sh,
#define VR_COMMON_TILE_TYPES					VR_COMMON_SLOTS( VR_X_SLOT_NAMES )

// TileDat.h, the list of tiles (enum TileDefines), at the same place: the first and the last tile of each slot.
#define VR_X_TILE_NAMES( s, sh, f, fs, n )		s##1, s##LAST = s##1 + ( n ) - 1, sh##1, sh##LAST = sh##1 + ( n ) - 1,
#define VR_COMMON_TILE_DEFINES					VR_COMMON_SLOTS( VR_X_TILE_NAMES )

// TileDat.cpp, the slots' names in words (gTileSurfaceName) and the tiles each holds (gNumTilesPerType).
#define VR_X_SLOT_WORDS( s, sh, f, fs, n )		#s, #sh,
#define VR_COMMON_TILE_TYPE_NAMES				VR_COMMON_SLOTS( VR_X_SLOT_WORDS )
#define VR_X_SLOT_SIZES( s, sh, f, fs, n )		( n ), ( n ),
#define VR_COMMON_TILE_TYPE_SIZES				VR_COMMON_SLOTS( VR_X_SLOT_SIZES )

// TileDat.cpp, the shadow partners: from a shadow back to its structure (gReverseShadowBuddys), and from a structure
// to its shadow (gForwardShadowBuddys).
#define VR_X_SHADOW_BACK( s, sh, f, fs, n )		sh, sh##1, s##1,
#define VR_COMMON_REVERSE_SHADOW_BUDDYS			VR_COMMON_SLOTS( VR_X_SHADOW_BACK )
#define VR_X_SHADOW_FORWARD( s, sh, f, fs, n )	s, s##1, sh##1,
#define VR_COMMON_FORWARD_SHADOW_BUDDYS			VR_COMMON_SLOTS( VR_X_SHADOW_FORWARD )

// How many slots the list adds (two a pair).
#define VR_X_SLOT_COUNT( s, sh, f, fs, n )		+ 2
#define VR_COMMON_TILE_TYPE_COUNT				( 0 VR_COMMON_SLOTS( VR_X_SLOT_COUNT ) )

#endif
