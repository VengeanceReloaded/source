#ifndef VR_ZOOM_H
#define VR_ZOOM_H

// Tactical zoom in whole steps: 2x from 1024 pixels wide, 3x from 1920. The world is drawn at normal size into
// the top-left 1/N of the view, then each pixel is repeated N times; interface pictures go on top unscaled.
// Coordinates: "real" is the screen, "small" the small view (inside RenderWorld only; real = N * small), "u"
// what 1.13's helpers compute outside the render, at normal size around the full view's centre. Helpers
// returning a screen position turn u into real; those picking under the mouse turn the mouse into u first.

#include "types.h"

// 1 also where zoom does not apply
UINT8 VRZoomFactor( );

UINT8 VRZoomMaxStep( );

// Clamps the step; keeps the world point under the screen point in place.
void VRZoomSet( UINT8 ubStep, INT16 sScreenX, INT16 sScreenY );

// How far the zoomed view stands from a tile middle, in world pixels: at most 20 across, 10 down.
void VRZoomShift( INT16* psShiftX, INT16* psShiftY );
// Centre and shift for a view (dPX, dPY) world pixels from the base centre. fShift: also give the remainder.
// fFine: any cell, else tile middles.
void VRZoomViewFor( INT16 sBaseX, INT16 sBaseY, FLOAT dPX, FLOAT dPY, BOOLEAN fShift, BOOLEAN fFine, INT16* psCentreX, INT16* psCentreY, INT16* psShiftX, INT16* psShiftY );
// Nearest on screen.
void VRZoomNearestTileMiddle( INT16 sX, INT16 sY, INT16* psX, INT16* psY );
// After a drag: go to the nearest tile middle. TRUE if it moved, with the world pixels.
BOOLEAN VRZoomSettle( INT16* psMovedX, INT16* psMovedY );
// Moves the view, sliding along a map edge; FALSE if the edge held it back.
BOOLEAN VRZoomMoveView( INT16 sBaseX, INT16 sBaseY, FLOAT dPX, FLOAT dPY );

// TRUE when used here (zoom, or next merc with Ctrl); FALSE leaves it to 1.13 (Alt, aiming).
BOOLEAN VRZoomWheel( INT32 iWheel );

// Must be the first and last thing in RenderWorld.
void VRZoomRenderBegin( );
void VRZoomRenderEnd( );

// ApplyScrolling: call first thing, then VRZoomCentreFree after its rounding (VR_ZOOM_FREE_CENTRE).
void VRZoomCentreAsked( INT16 sX, INT16 sY );
void VRZoomCentreFree( INT16* psTempX, INT16* psTempY );
void VRZoomCentreKeep( INT16 sTempX, INT16 sTempY );

// Half of what the view shows of the world.
void VRZoomHalfView( INT16* psHalfX, INT16* psHalfY );

// Screen point to world pixels from the view's centre. sExtraY: what 1.13 adds to y.
// fAlways: the point is real even inside the render (the mouse).
void VRZoomScreenOffsets( INT16 sScreenX, INT16 sScreenY, INT16 sExtraY, BOOLEAN fAlways, INT16* psOffsetX, INT16* psOffsetY );

// For picking against 1.13's u rectangles.
void VRZoomRealToU( INT16* psX, INT16* psY );

// For positions computed outside any VRZoomUScope.
void VRZoomOut( INT16* psX, INT16* psY );

// Held by a helper computing a screen position: nested helpers give u, only the outermost Out gives real.
class VRZoomUScope
{
public:
	VRZoomUScope( );
	~VRZoomUScope( );
	void Out( INT16* psX, INT16* psY );
	void Out( INT32* piX, INT32* piY );
	// the point lies sAnchorDX left of its place in the world (centred text)
	void OutAnchored( INT16* psX, INT16* psY, INT16 sAnchorDX );
private:
	BOOLEAN fOuter;
};

// test step "viewzoom"
typedef void ( *VRZoomLog )( const char* format, ... );
void VRZoomTest( const char* szArgs, VRZoomLog Log );

#endif
