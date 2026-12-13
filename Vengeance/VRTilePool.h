#ifndef VR_TILE_POOL_H
#define VR_TILE_POOL_H

// The tile pool, V:R's "megatileset": every graphic of every tileset, usable on every map.
//
// Andrzej, 10 December 2026: "Is it possible to create a megatileset, that contains unique tiles from other tilesest?"
// and, on 11 December, after the findings (docs/tilesets/megatileset.md, design C): "Let's implement the megatileset."
// It also carries what he had approved the day before ("Yes, build them"): sandbags and concertina wire on every
// map, which were four slots of their own for one day (VRCommonTiles, commit 6872fd11b) and are pool types now.
//
// What it is.
// - A map keeps its tileset, and the tileset its 120 slots, exactly as before. Nothing an existing map draws changes.
// - 1.13's list of tile types (enum TileTypeDefines, TileEngine/TileDat.h) is a list of runs: four walls, four
//   doors, eight objects and so on, and the game tells a wall from a roof by asking whether a type lies inside the
//   walls' run. The pool adds types INSIDE each run, right before the run's last 1.13 type: a block of pool walls
//   before FOURTHWALL, a block of pool doors before FOURTHDOOR. Every test for a run written with the run's first
//   and last name, or with one of the LAST... names, covers them without being touched.
// - A pool type is one graphic: the file of one tileset's slot (TILESETS\<set>\<file>, its structure file beside
//   it), found by Vengeance/tools/tile_pool_make.py going through every slot of every tileset and keeping each
//   different graphic once (docs/tilesets/pool.tsv). It behaves like the slot it was found in, its base type: as
//   many tiles, the same terrain as that tileset gives that slot, and for a structure whose slot has a shadow slot,
//   the shadow that tileset shows with it, which is a pool type of its own among the shadows.
// - The pool is the same on every map and is loaded once: to the loader a pool type is a slot of the base tileset
//   (tileset 0) that no other tileset fills, and 1.13 keeps the base tileset's graphics loaded from map to map.
//
// What had to be watched (each of these is one function here and a one-line hook in 1.13's file).
// - 1.13 builds its table of tiles without gaps and finds its own tiles (cursors, items) by fixed numbers (enum
//   TileDefines). So every type of the list has to have its graphic loaded, and the lists of types and of tiles get
//   the pool's blocks at matching places (VR_POOL_TYPES, VR_POOL_TILES in TileDat.h, sized by the generated
//   VRTilePoolList.h). VRTilePoolCheckDatabase checks after every load that the two still agree.
// - 1.13's types after a block have a higher number than in 1.13. Everything written to a file keeps 1.13's
//   numbers: the tileset table Ja2Set.dat.xml (VRTilesetTableSlot), the map files (below), saved games
//   (VRTileTypeToSave). 1.13's tables with one entry a type, written in 1.13's order (tiles per type, the types'
//   names), are spread to the new order once at the start (VRTilePoolInit) instead of being edited.
// - A map file names a tile by one byte for its type, and stays that way: a pool tile is written with the type byte
//   255, and the pool types' own numbers follow at the very end of the file, in the order the tiles were written
//   (VRTilePoolMapSaveEnd). Every part of the file keeps its size and place, so whatever reads a map without drawing
//   it (the editor's summary, auto resolve, the tools) needs no change. A map without pool tiles is byte for byte
//   what 1.13 writes. A pool type's own number never changes (pool.tsv), whatever is added to the pool later.
// - Shadows, door animations, roads: what 1.13 ties to fixed slots is given to the pool types by VRTilePoolSetValues
//   and by longer door lists, from each pool type's base type.
//
// Fences, roads and water, 12 December 2026. Andrzej: "Yes, I'd like to have access to multiple roads, fences, etc. on a
// single map." and, to the question whether to build fences, roads and water into the pool: "Yes, build them".
// - 1.13 knows each of these by one slot, not by a run, so each has a block of its own right before its slot:
//   fences before FENCESTRUCT with their shadows before FENCESHADOW, shallow water before REGWATERTEXTURE, deep water
//   before DEEPWATERTEXTURE, road pieces before ROADPIECES. 1.13's lines that name the one slot (all of them in the
//   map editor) are widened to "the block and the slot". The game itself tells water by its terrain, a fence by its
//   structure file and a road by its terrain, which the pool types already take from their base type.
// - A road is two slots: the pictures of whole road shapes (FIRSTROAD), which the editor's road window shows, and
//   the single tiles a picked shape is laid out of (ROADPIECES). A pool road picture is one tileset's picture file
//   together with the pieces that tileset lays it with (VRTilePoolRoadPieces); the pictures stand after FIRSTROAD,
//   inside the roads' run, in the block named by the type that follows it (DEBRISROCKS).
//
// Not in the pool (docs/tilesets/megatileset.md, section 8, lists them): cliffs, which are one graphic in every
// tileset, and the single slots whose kind the game knows only by one fixed type.

#include "types.h"
#include "VRTilePoolList.h"

// Once, before anything reads the per-type tables (hooked into SetNumberOfTiles, TileEngine/TileDat.cpp).
void VRTilePoolInit( void );

// The tileset table counts in 1.13's numbers: 1.13's type number -> the type here (TileEngine/XML_TileSet.hpp).
INT32 VRTilesetTableSlot( INT32 iTableIndex );

// After the tileset table is read: the pool types' file names go into the base tileset's row and out of every
// other row (TileEngine/WorldDat.cpp, InitEngineTilesets).
void VRTilePoolNameFiles( void );

// The tileset folder a type's graphic is read from: the pool type's own tileset, else iTilesetID
// (AddTileSurface in TileEngine/worlddef.cpp, the overview's small tiles in TileEngine/overhead map.cpp).
INT32 VRTilePoolFolder( UINT32 uiType, INT32 iTilesetID );
// The file name the type has on a map of that tileset: a pool type's own, whatever the tileset; otherwise the name in
// the tileset's row (empty where the tileset leaves the slot to the base tileset, as 1.13 has it).
const char* VRTilePoolFileName( UINT32 uiType, INT32 iTilesetID );
// TRUE for a pool type whose graphic is loaded: it is the same file on every map, so it is loaded once and kept,
// also when a map of the base tileset is loaded (1.13 reads every slot the map's tileset names again).
BOOLEAN VRTilePoolKeepsSurface( UINT32 uiType );
// The name a type's saved shade tables go by (the ShadeTables folder of the player's profile): the type's file name
// as 1.13 has it, and "VRPOOL<number>.sti" for a pool type. 1.13 keeps them by file name alone, and the pool holds
// files of one name from different tilesets that are different graphics with different colours.
const char* VRTilePoolShadeName( UINT32 uiType );

// After a tileset's terrain routine has run: the pool types' terrain, each as its own tileset gives its base type
// (LoadMapTileset, TileEngine/worlddef.cpp).
void VRTilePoolSetTerrain( void );

// While the table of tiles is built (SetSpecificDatabaseValues, TileEngine/TileDat.cpp): a pool tile's shadow
// partner and what 1.13 gives its base type by name. pTileElement is a TILE_ELEMENT*.
void VRTilePoolSetValues( UINT16 usType, UINT16 usTile, void* pTileElement );

// The place in 1.13's gFullBaseTileValues for a ground texture's tile, a pool texture reading its base type's.
INT32 VRTilePoolFullnessIndex( UINT16 usType, UINT16 usTile );

// A tile number as 1.13 counts it (HeliSites.xml, ENEMYHELI_BASE_PARK_TILEINDEX, a script's tile number) to the
// tile it is in this build: the pool's tiles stand between 1.13's. Negative numbers pass through.
INT32 VRTileFrom113( INT32 iTile );

// After the table of tiles is built: 1.13's fixed tile numbers still point at the right tiles. Writes
// vr_tilepool.log and returns FALSE if not.
BOOLEAN VRTilePoolCheckDatabase( void );

// ---- map files (SaveWorld and LoadWorld, TileEngine/worlddef.cpp)
void	VRTilePoolMapSaveBegin( void );
UINT8	VRTileTypeToMapFile( UINT32 uiType );			// the byte to write; 255 for a pool tile, whose number is kept for the end
void	VRTilePoolMapSaveEnd( UINT32 hFile );			// the pool tiles' numbers, after everything else
void	VRTilePoolMapLoadBegin( const void* pFile, UINT32 uiSize );
UINT32	VRTileTypeFromMapFile( UINT8 ubFileType );		// the type here; for 255 the next pool number from the file's end

// ---- saved games and whatever else must outlive a change of the pool: 1.13's number for a 1.13 type,
// 1000 + its own number for a pool type
UINT16	VRTileTypeToSave( UINT32 uiType );
UINT32	VRTileTypeFromSave( UINT16 usSaved );

// ---- what a pool type is
BOOLEAN	VRTilePoolIsPoolType( UINT32 uiType );
BOOLEAN	VRTilePoolIsShadow( UINT32 uiType );			// a pool type that is the shadow of a pool structure
INT32	VRTilePoolBaseType( UINT32 uiType );			// the 1.13 type it behaves like; uiType itself for a 1.13 type
// The type of the single road tiles a road picture is laid out of: ROADPIECES for 1.13's FIRSTROAD, a pool road
// picture's own pool road pieces; -1 for a type that is not a road picture.
INT32	VRTilePoolRoadPieces( UINT32 uiType );
INT32	VRTilePoolCount( void );						// how many pool types there are
INT32	VRTilePoolTypeAt( INT32 iIndex );				// the pool types in the order of the list; -1 past the end
// its own number, the tileset and file it is read from; FALSE for a 1.13 type
BOOLEAN	VRTilePoolDescribe( UINT32 uiType, INT32* piNumber, INT32* piTileset, const char** pszFile );
// A pool type whose file has this name, for the game's search by file name once the map's own slots have none:
// the one of the map's tileset if it has one, else the base tileset's, else the first. -1: none.
INT32	VRTilePoolTypeByFile( INT32 iTilesetID, const char* szFile );
// TRUE for a pool type whose file name the loaded map's tileset has in a slot of its own (the base tileset's row
// counted for the slots it leaves empty). 1.13's searches for a type by file name (Tactical/Handle Items.cpp: what
// to build, what a thing on the map is) take the first type with the name; they pass such a pool type by, so that
// they find what they found without the pool, also where the tileset's file of that name is another graphic.
BOOLEAN	VRTilePoolOwnSlotHasName( UINT32 uiType );

// ---- for tests (VRTest.h: the step commontiles)
typedef void ( *VRTilePoolLog )( const char* format, ... );
// What the game's search by file name finds for the sandbags and the concertina wire in the loaded sector; then the
// merc with this profile builds each on a free tile near him with the item StructureConstruct.xml names, the tile
// is written out, and he takes it down again with the tool of StructureDeconstruct.xml (fKeep: he leaves it
// standing, for a picture).
void VRTilePoolTest( UINT16 usProfile, BOOLEAN fKeep, VRTilePoolLog Log );

// Shadows of structures (not the pool's own matter, but the tiles'): a structure with a
// shadow buddy casts its shadow where there is open sky above, as in old V:R (368f726).
// 1.13 asks whether there is a floor (GridNoIndoors), so a fence or a wall standing on
// a floor tile out in the open (a yard, a platform) had no shadow. Asked by the ten
// places in TileEngine/worldman.cpp and Tactical/Handle Items.cpp that add or remove a
// structure's shadow, so that a shadow added is always removed by the same test.
BOOLEAN VRGridNoIndoorsForShadows( INT32 iMapIndex );

#endif
