#ifndef VR_COMMON_TILES_H
#define VR_COMMON_TILES_H

// The common tile slots: sandbags and concertina wire on every map.
//
// A map draws from its tileset: a row of about 120 picture files, one per slot of 1.13's tile list. What a merc can
// build in a sector (StructureConstruct.xml) is found by the picture's file name among the slots of the map's
// tileset, and a tileset that has no slot with that file cannot have the thing built. In V:R's data the sandbag
// picture was missing in 1 of 61 tilesets and the concertina wire in 46, and 12 tilesets have no slot left to put
// the wire into (docs/tilesets/megatileset.md, 10 December 2026).
//
// So the tile list gets slots of V:R's own, after the last slot a map can hold (FIRSTSWITCHES) and before 1.13's
// slots for item pictures and the interface: a structure slot and a shadow slot each for the sandbags and for the
// wire (VRCommonTileList.h). No tileset row names them. Their files come from the base tileset's folder,
// TILESETS\0\, for every map, through 1.13's own rule that a slot a tileset leaves empty is the base tileset's.
// 1.13's search by file name then finds the wire and the sandbags in every sector: a tileset that has the picture in
// a slot of its own is found there first, as before, and the others get the common slot. A map made in the editor
// can hold tiles of the common slots like any others.
// Andrzej, 10 December 2026, asked "Build the small common slots for sandbags and wire on every map now?":
// "Yes, build them".
//
// What follows from the slots' place in the list:
//
//   - 1.13's slots after them (item pictures, cursors, and so on) have numbers higher by the count of common slots
//     than in 1.13. Nothing in the data may notice that, so the two places where such numbers are written keep
//     1.13's numbers: the tileset table Ja2Set.dat.xml (VRTilesetTableSlot) and the map files (VRTileTypeFromMapFile,
//     VRTileTypeToMapFile). In a map file a common slot is written as 240 and up, far past 1.13's last slot, in the
//     order of the list; a map saved before this, and any tool that reads maps with 1.13's numbers, sees no change.
//   - Every common slot must have its file: the tile list has no gaps, and a slot that is not loaded would move every
//     tile after it. The game does not start a map without the files, as with any file of the base tileset.
//   - The wooden wall of StructureConstruct.xml (build_06.sti) is not here: it sits in a wall slot, and a wall gets
//     its behaviour from the place of its slot among the wall slots.

#include "types.h"

// TileEngine/WorldDat.cpp, after the tileset table is read: the base tileset's row gets the common slots' files.
void VRNameCommonTileFiles( void );

// TileEngine/XML_TileSet.hpp: the slot a number of the tileset table means. The table counts in 1.13's numbers.
INT32 VRTilesetTableSlot( INT32 iTableIndex );

// TileEngine/worlddef.cpp, LoadWorld and SaveWorld: the slot a type byte of a map file means, and the byte a slot is
// written as.
UINT8 VRTileTypeFromMapFile( UINT8 ubFileType );
UINT8 VRTileTypeToMapFile( UINT32 uiType );

// The map editor (Editor/selectwin.cpp, Editor/edit_sys.cpp). The common structures are in the list of the
// terrain toolbar's "2" button (other junk), after 1.13's twelve, and the eraser of the three object buttons takes
// them away like other objects. VRCommonStructSlot: the structure slot of the list's pair, -1 past the last.
INT32 VRCommonStructSlot( INT32 iPair );
void VRRemoveCommonStructs( INT32 sGridNo );

// For tests (VRTest.h: the step commontiles), with the test's log. For each pair of the list: where the loaded
// map's tileset has the picture, which slot the game's search by file name finds, and then the merc builds the
// thing on a free tile near him through the game's own BuildFortification with the item StructureConstruct.xml
// names, the tile is written out, and he takes it down again with the tool of StructureDeconstruct.xml
// (fKeep: he leaves it standing, for a picture).
typedef void ( *VRCommonTilesLog )( const char* format, ... );
void VRCommonTilesTest( UINT16 usProfile, BOOLEAN fKeep, VRCommonTilesLog Log );

#endif
