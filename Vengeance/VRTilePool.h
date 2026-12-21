#ifndef VR_TILE_POOL_H
#define VR_TILE_POOL_H

// The tile pool: every graphic of every tileset, usable on every map.
//
// 1.13 tells a wall from a roof by runs of types, so pool types stand inside each run, in a block right
// before its last 1.13 type. Each behaves like its base type, the slot its file was found in.
// To the loader they are slots of tileset 0, loaded once and kept.
// - The type and tile lists must match (VR_POOL_TYPES, VR_POOL_TILES in TileDat.h);
//   VRTilePoolCheckDatabase checks it.
// - Types after a block have higher numbers than in 1.13; files keep 1.13's numbers.
// - In a map file a pool tile has type byte 255, its number follows at the file's end. Without pool
//   tiles the file is 1.13's, byte for byte. A pool number never changes (pool.tsv).
// - Fences, water and road pieces are single slots in 1.13; their blocks stand right before the slot.
//   Road pictures stand after FIRSTROAD, in the block named after DEBRISROCKS.

#include "types.h"
#include "VRTilePoolList.h"

// Before anything reads the per-type tables (SetNumberOfTiles).
void VRTilePoolInit( void );

// 1.13's type number -> the type here (XML_TileSet.hpp).
INT32 VRTilesetTableSlot( INT32 iTableIndex );

// After the tileset table is read: pool file names into the base tileset's row only.
void VRTilePoolNameFiles( void );

// Folder the graphic is read from: a pool type's own tileset, else iTilesetID.
INT32 VRTilePoolFolder( UINT32 uiType, INT32 iTilesetID );
// Empty where the tileset leaves the slot to the base tileset, as in 1.13.
const char* VRTilePoolFileName( UINT32 uiType, INT32 iTilesetID );
// TRUE for a loaded pool type: never read again, not even for a map of the base tileset.
BOOLEAN VRTilePoolKeepsSurface( UINT32 uiType );
// Key of the saved shade tables. "VRPOOL<number>.sti" for pool types: 1.13 goes by file name alone,
// and the pool has different graphics of one name.
const char* VRTilePoolShadeName( UINT32 uiType );

// After a tileset's terrain routine has run (LoadMapTileset).
void VRTilePoolSetTerrain( void );

// Shadow partner and by-name values, while the tile table is built. pTileElement is a TILE_ELEMENT*.
void VRTilePoolSetValues( UINT16 usType, UINT16 usTile, void* pTileElement );

// Place in gFullBaseTileValues; a pool texture uses its base type's.
INT32 VRTilePoolFullnessIndex( UINT16 usType, UINT16 usTile );

// 1.13's tile number (HeliSites.xml, ini, scripts) -> the tile here. Negative numbers pass through.
INT32 VRTileFrom113( INT32 iTile );

// After the tile table is built; writes vr_tilepool.log, FALSE if fixed tile numbers are off.
BOOLEAN VRTilePoolCheckDatabase( void );

// ---- map files (SaveWorld and LoadWorld)
void	VRTilePoolMapSaveBegin( void );
UINT8	VRTileTypeToMapFile( UINT32 uiType );			// 255 for a pool tile
void	VRTilePoolMapSaveEnd( UINT32 hFile );			// pool numbers, after everything else
void	VRTilePoolMapLoadBegin( const void* pFile, UINT32 uiSize );
UINT32	VRTileTypeFromMapFile( UINT8 ubFileType );		// for 255 the next pool number

// ---- saved games: 1.13's number, or 1000 + a pool type's own number
UINT16	VRTileTypeToSave( UINT32 uiType );
UINT32	VRTileTypeFromSave( UINT16 usSaved );

// ---- what a pool type is
BOOLEAN	VRTilePoolIsPoolType( UINT32 uiType );
BOOLEAN	VRTilePoolIsShadow( UINT32 uiType );
INT32	VRTilePoolBaseType( UINT32 uiType );			// uiType itself for a 1.13 type
// Type of the pieces a road picture is laid with; -1: not a road picture.
INT32	VRTilePoolRoadPieces( UINT32 uiType );
INT32	VRTilePoolCount( void );
INT32	VRTilePoolTypeAt( INT32 iIndex );				// list order; -1 past the end
// FALSE for a 1.13 type
BOOLEAN	VRTilePoolDescribe( UINT32 uiType, INT32* piNumber, INT32* piTileset, const char** pszFile );
// Prefers the map's tileset, then the base tileset, then the first. -1: none.
INT32	VRTilePoolTypeByFile( INT32 iTilesetID, const char* szFile );
// TRUE if the loaded map's tileset has a slot with this file name. 1.13's searches by file name take
// the first match, so they skip such pool types.
BOOLEAN	VRTilePoolOwnSlotHasName( UINT32 uiType );

// ---- for tests
typedef void ( *VRTilePoolLog )( const char* format, ... );
// The merc builds sandbags and wire near him and takes them down again (fKeep: leaves them).
void VRTilePoolTest( UINT16 usProfile, BOOLEAN fKeep, VRTilePoolLog Log );

// A structure casts a shadow under open sky, as in old V:R; 1.13's GridNoIndoors asks for a floor, so
// a fence on an outdoor floor had none. Adding and removing a shadow must use the same test.
BOOLEAN VRGridNoIndoorsForShadows( INT32 iMapIndex );

#endif
