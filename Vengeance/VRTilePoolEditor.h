#pragma once
#include "types.h"
#include "VRTilePool.h"

// The tile pool (VRTilePool.h) in the map editor.
//
// Selection windows open with the map's own tiles alone; TAB and SHIFT+TAB step through the tilesets the
// pool has such tiles from. Chosen tiles stay chosen. Cancel goes back to the last TAB, not to the opening.
// Ground: SHIFT+LEFT / SHIFT+RIGHT step through pool textures before the seventh button, shallow waters
// before the eighth, deep waters before the ninth; the button shows "P" and the pool number.
// Fences are in the bank window; a road shape is laid with the pieces of the road it was picked from.

// --- the nine ground buttons

// Type that button 0..8 stands for.
UINT32	VRTerrainButtonType( UINT32 uiButton );
// The same, or the chosen pool type on buttons seven to nine.
UINT32	VRTerrainButtonShown( UINT32 uiButton, UINT32 uiChosenType );
// 0: none.
INT32	VRTerrainButtonPoolNumber( UINT32 uiButton, UINT32 uiChosenType );

// --- roads and fences

// Appends the pool's entries behind 1.13's (DisplaySpec arrays with that many places left).
void	VRTilePoolEditorBanksAndRoads( void* pBanks, INT32 iBanks, void* pRoads, INT32 iRoads );
// FIRSTROAD or a pool road picture.
void	VRRoadChoose( UINT32 uiPictureType );
// Pieces the next road shape is laid with.
UINT32	VRRoadPieces( void );

// --- the selection windows

// TRUE for a pool type not shown now.
BOOLEAN	VRTilePoolEditorHides( UINT32 uiType );
// Keeps the builder's arguments, so that TAB can build the window again.
void	VRTilePoolEditorRemember( void* pSpecs, UINT16 usCount, void* ppList, void* pUpperLeft, void* pBottomRight, void* pSpacing, UINT16 fFlags );
void	VRTilePoolEditorKey( UINT32 uiKey );
// TRUE if it was a pool type and the line is written.
BOOLEAN	VRTilePoolEditorInfoLine( UINT32 uiType, UINT32 uiPicture );
// FALSE for a window without pool tiles.
BOOLEAN	VRTilePoolEditorFilterLine( INT32 iX, INT32 iY );
