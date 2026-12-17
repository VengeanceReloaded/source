#ifndef VR_ZOOM_H
#define VR_ZOOM_H

// Zoom of the tactical view (the battle map), in whole steps.
//
// Andrzej, 17 December 2026 (decision log, "The mouse wheel and zoom on the battle map"):
// - the plain wheel zooms, merc selection moves to Ctrl + wheel ("Yes.");
// - "No in-between, only integer scaling", the steps by resolution: none below 1024 pixels
//   wide, 1x and 2x from 1024 ("Let's allow 2x from 1024."), 1x, 2x and 3x from 1920, never more;
// - no overhead map when scrolling out past normal size ("it might cause a lot of accidental
//   map openings"): the wheel stops at 1x;
// - "Start here." (the build).
//
// How it works. At zoom N the world is drawn at its normal size into the top-left 1/N of the
// view, with a margin of 40 by 20 pixels (the "small view": 1.13's viewport variables and clipping
// rectangle shrunk for the length of RenderWorld), then each pixel is repeated N times across and
// down to fill the view, taken from the small view at an offset that lets the view stand between
// tile middles (VRZoomShift),
// in the frame buffer and in the save buffer, so that everything 1.13 draws on top afterwards
// (names, bars, cursors' texts, menus, the panel) sits on the enlarged picture. While zoomed every
// frame is a full render (the small view costs 1/N^2 of a normal one) and the scrolling that moves
// the old picture (ScrollBackground) is off.
//
// Three kinds of coordinates:
// - real: the screen, where the mouse is and where interface pictures are drawn;
// - small: the small view, where the world is drawn (inside RenderWorld only); real = N * small;
// - "u": what 1.13's helpers compute outside the render with the full viewport, the world at its
//   normal size around the full view's centre. The helpers that give a screen position for
//   something in the world (a soldier, a tile) turn u into real as they return it; the ones that
//   pick something under the mouse turn the mouse into u first.
// Hooks marked "// VR:" in: renderworld.cpp (RenderWorld, ApplyScrolling, ScrollBackground),
// Isometric Utils.cpp, Soldier Find.cpp, Handle UI.cpp, Interface.cpp, Interface Control.cpp,
// Handle Items.cpp, Spread Burst.cpp, Interactive Tiles.cpp, UI Cursors.cpp, SoldierTooltips.cpp,
// Radar Screen.cpp, and the two wheel functions in Turn Based Input.cpp and Real Time Input.cpp.
//
// Not zoomed: the map editor, the overhead map, the placement of mercs before a battle. The zoom
// is not saved; it lasts while the game runs.

#include "types.h"

// The zoom in use now: 1 when not zoomed or where zoom does not apply.
UINT8 VRZoomFactor( );

// The largest step this screen allows (1, 2 or 3).
UINT8 VRZoomMaxStep( );

// Set the step (held to 1..VRZoomMaxStep), keeping the world point under the screen point
// (sScreenX, sScreenY) where it is.
void VRZoomSet( UINT8 ubStep, INT16 sScreenX, INT16 sScreenY );

// Where the view stands between the centres 1.13 allows (the middle of a tile: 1.13's ApplyScrolling
// moves any centre there, so the view moves 40 world pixels across and 20 down at a time). While
// zoomed, the enlarged picture is shifted by what is left over (the "shift", world pixels, at most
// 20 across and 10 down either way), so the view can stand anywhere; at 1x it cannot, and the view
// takes the nearest tile middle.
void VRZoomShift( INT16* psShiftX, INT16* psShiftY );
// The centre and shift for a view whose middle lies (dPX, dPY) world pixels from where the centre
// (sBaseX, sBaseY) puts it: the nearest tile middle in the nearest row, and with fShift what is
// left over.
// fFine: any cell (a drag at 1x), else tile middles.
void VRZoomViewFor( INT16 sBaseX, INT16 sBaseY, FLOAT dPX, FLOAT dPY, BOOLEAN fShift, BOOLEAN fFine, INT16* psCentreX, INT16* psCentreY, INT16* psShiftX, INT16* psShiftY );
// The tile middle nearest to a centre, on the screen.
void VRZoomNearestTileMiddle( INT16 sX, INT16 sY, INT16* psX, INT16* psY );
// After a drag: the view settles on the nearest tile middle, where 1.13 draws and picks tiles alike.
// TRUE if it moved, with how far in world pixels.
BOOLEAN VRZoomSettle( INT16* psMovedX, INT16* psMovedY );
// Move the view's middle there (the shift only while zoomed), or as far towards it as the map allows
// and then along the edge: FALSE if the edge held it back.
BOOLEAN VRZoomMoveView( INT16 sBaseX, INT16 sBaseY, FLOAT dPX, FLOAT dPY );

// The mouse wheel over the tactical view (after 1.13's "invert wheel" option): TRUE when used
// here (zoom; with Ctrl the next or previous merc), FALSE to leave it to 1.13 (Alt: stance;
// while aiming: aim or burst length).
BOOLEAN VRZoomWheel( INT32 iWheel );

// RenderWorld: the first and the last thing it does.
void VRZoomRenderBegin( );
void VRZoomRenderEnd( );

// ApplyScrolling: what it was asked for (first thing), and after it has put the centre on a tile's
// middle, the trial of a centre between tile middles (VR_ZOOM_FREE_CENTRE in VRZoom.cpp).
void VRZoomCentreAsked( INT16 sX, INT16 sY );
void VRZoomCentreFree( INT16* psTempX, INT16* psTempY );	// after its own rounding: test the centre where asked
void VRZoomCentreKeep( INT16 sTempX, INT16 sTempY );

// ApplyScrolling and the radar: half the width and height of what the view shows of the world.
void VRZoomHalfView( INT16* psHalfX, INT16* psHalfY );

// Screen point to its offset from the view's centre in world pixels (the start of 1.13's
// screen-to-world conversions). sExtraY is what 1.13 adds to the y offset (GetMouseWorldCoords: 10).
// fAlways: the point is real even inside the render (the mouse); otherwise inside the render the
// point is already small and nothing changes.
void VRZoomScreenOffsets( INT16 sScreenX, INT16 sScreenY, INT16 sExtraY, BOOLEAN fAlways, INT16* psOffsetX, INT16* psOffsetY );

// A real point (the mouse) to u, for picking against 1.13's u rectangles.
void VRZoomRealToU( INT16* psX, INT16* psY );

// A u point to real, for a screen position computed outside any VRZoomUScope.
void VRZoomOut( INT16* psX, INT16* psY );

// Held by a helper that computes a screen position from the world: helpers it calls give u,
// and Out turns the helper's own result into real only if it is the outermost.
class VRZoomUScope
{
public:
	VRZoomUScope( );
	~VRZoomUScope( );
	void Out( INT16* psX, INT16* psY );
	void Out( INT32* piX, INT32* piY );
	// the point lies sAnchorDX left of the place that belongs to the world (a text centred over it)
	void OutAnchored( INT16* psX, INT16* psY, INT16 sAnchorDX );
private:
	BOOLEAN fOuter;
};

// The test step "viewzoom" (VRTest.h).
typedef void ( *VRZoomLog )( const char* format, ... );
void VRZoomTest( const char* szArgs, VRZoomLog Log );

#endif
