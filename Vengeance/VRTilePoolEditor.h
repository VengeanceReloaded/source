#pragma once
#include "types.h"
#include "VRTilePool.h"

// The tile pool in the map editor (VRTilePool.h says what the pool is). 11 December 2026.
//
// The editor's selection windows are filled run by run ("every wall type from the first to the last"), so the pool
// types, which stand inside the runs, are in them without more: walls, doors, windows, roofs, floors, decals,
// decorations, furniture, debris and trees. The pool's other objects (sandbags, wire, barrels, rocks, vehicles ...)
// are added to the third object window by one line in Editor/selectwin.cpp. The erasers remove by the same runs.
//
// A window with every tileset's tiles in it is too long to use. So a window shows the map's own tiles alone, as in
// 1.13, until TAB is pressed: TAB steps through the tilesets the pool has tiles of this kind from, one tileset at a
// time, SHIFT+TAB steps back, and after the last tileset the map's own tiles show alone again. The text line at the
// top names the tileset. Tiles chosen stay chosen while another tileset is shown. (Cancel puts the list back as it
// was at the last TAB, not as it was when the window opened.)
//
// Ground textures have no window in 1.13: nine buttons, one per texture slot, and SHIFT+LEFT / SHIFT+RIGHT to step.
// The buttons stay 1.13's nine slots. SHIFT+RIGHT from the sixth now steps through the pool's textures before it
// reaches the seventh; while a pool texture is chosen the seventh button shows it, with "P" and its pool number.
//
// Fences, roads and water (12 December 2026; VRTilePool.h has his words).
// - Fences: 1.13 places them from the bank window (the river button of the Terrain tab). The pool's fences are in
//   that window, under TAB like every other pool tile, and are erased with 1.13's own.
// - Roads: the road window shows the 32 road shapes of the map's own road; TAB steps through the pool's roads, and a
//   shape picked from one is laid with that road's pieces. The text line under the cursor names the pieces. The
//   bank window, which in 1.13 places a road picture whole, has the pool's road pictures too (each file once), the
//   caves' mine tracks among them.
// - Water: SHIFT+RIGHT from the seventh ground button steps through the pool's shallow waters before it reaches the
//   eighth, and through the pool's deep waters before the ninth; the button of the kind shows the chosen one with
//   "P" and its pool number. Deep water goes on shallow water only, as in 1.13, and any shallow water will do.
//
// Not built yet, see docs/tilesets/megatileset.md: a pool texture as the background texture, a window for the pool's
// ground textures.
//
// Seen on screen on 12 December 2026 (README, "Seen working on 12 December 2026: the tile pool in the map editor").
// From that look: an opened window always starts with the map's own tiles; in a long window TAB scrolls to the
// tileset's first pool tile; the text line stands at the window's right edge and counts chosen tiles that do not
// show; the ground buttons are drawn again after SHIFT+LEFT / SHIFT+RIGHT.

// --- the nine ground buttons (Editor/EditorTerrain.cpp, Editor/editscreen.cpp)

// The texture type button 0..8 stands for: the seven texture slots and the two waters, whatever their numbers.
UINT32	VRTerrainButtonType( UINT32 uiButton );
// The type whose picture the button shows: as above, but the seventh button shows the chosen pool texture, the
// eighth the chosen pool shallow water, the ninth the chosen pool deep water.
UINT32	VRTerrainButtonShown( UINT32 uiButton, UINT32 uiChosenType );
// The pool number to write on the button, 0 for none.
INT32	VRTerrainButtonPoolNumber( UINT32 uiButton, UINT32 uiChosenType );

// --- roads and fences (Editor/selectwin.cpp, Editor/edit_sys.cpp, Editor/Road Smoothing.cpp)

// Fills the bank window's and the road window's lists behind 1.13's own entries (DisplaySpec arrays with that many
// places left) with the pool's fences and road pictures.
void	VRTilePoolEditorBanksAndRoads( void* pBanks, INT32 iBanks, void* pRoads, INT32 iRoads );
// The road picture a road shape was picked from: the map's own FIRSTROAD or a pool road picture.
void	VRRoadChoose( UINT32 uiPictureType );
// The type of the road pieces the next road shape is laid with.
UINT32	VRRoadPieces( void );

// --- the selection windows (Editor/selectwin.cpp, Editor/editscreen.cpp)

// TRUE for a pool type the window does not show now.
BOOLEAN	VRTilePoolEditorHides( UINT32 uiType );
// Called by the window's builder with what it was asked to build, so that TAB can build it again.
void	VRTilePoolEditorRemember( void* pSpecs, UINT16 usCount, void* ppList, void* pUpperLeft, void* pBottomRight, void* pSpacing, UINT16 fFlags );
// A key pressed while a selection window is open.
void	VRTilePoolEditorKey( UINT32 uiKey );
// The text line for the picture under the cursor; TRUE if it was a pool type and the line is written.
BOOLEAN	VRTilePoolEditorInfoLine( UINT32 uiType, UINT32 uiPicture );
// The text naming the tileset whose tiles show, with the keys and the count of chosen tiles that do not show now;
// FALSE (nothing written) for a window that has no pool tiles.
BOOLEAN	VRTilePoolEditorFilterLine( INT32 iX, INT32 iY );
