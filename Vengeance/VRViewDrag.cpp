#include "VRViewDrag.h"
#include "input.h"
#include "mousesystem.h"
#include "Interface.h"
#include "Handle UI.h"
#include "Overhead.h"
#include "renderworld.h"
#include "Isometric Utils.h"
#include "VRZoom.h"
#include "local.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

// See VRViewDrag.h.

static BOOLEAN	gfVRDragPressed		= FALSE;	// a middle press began over the map and has not been let go
static BOOLEAN	gfVRDragging		= FALSE;	// that press has moved far enough to be a drag
static BOOLEAN	gfVRDragSwallow		= FALSE;	// a drag has ended, but the viewport region has not yet seen the button up
static INT16	gsVRDragPressX, gsVRDragPressY;		// where the hand was when the drag (re)started, on the screen
static INT16	gsVRDragHoldX, gsVRDragHoldY;		// where the press began, on the grabbed spot of the map
static INT16	gsVRDragStartX, gsVRDragStartY;		// the view's centre at the press
static INT16	gsVRDragStartShiftX, gsVRDragStartShiftY;	// and the zoomed picture's shift then
static INT16	gsVRDragSeenX, gsVRDragSeenY;		// where the pointer was after the last frame
static INT16	gsVRDragHandX, gsVRDragHandY;		// the hand: the pointer's moves added up
static INT32	giVRDragTile		= -1;		// the tile under the pointer at the press: the highlighted one during the drag
static INT16	gsVRDragSettledX	= 0;		// how far the view settled when the last drag ended (world pixels),
static INT16	gsVRDragSettledY	= 0;		// for the pointer to follow
static BOOLEAN	gfVRDragJustEnded	= FALSE;
static INT16	gsVRDragAnchorX, gsVRDragAnchorY;	// the view's centre that belongs to the press point
static INT16	gsVRDragShiftX, gsVRDragShiftY;		// and the zoomed picture's shift then (VRZoom.h)

// The game moves the view itself, or will not have it moved: the enemy's turn, a slide to a target.
static BOOLEAN VRViewHeldByGame( )
{
	return( gfIgnoreScrolling == 1 || gCurrentUIMode == LOCKUI_MODE || !TileIsOutOfBounds( gTacticalStatus.sSlideTarget ) );
}

static void VRViewDragMove( INT16 sMouseX, INT16 sMouseY )
{
	// The map follows the hand: the view's middle moves against the mouse, by the mouse's way through
	// the enlarged picture when zoomed. Always measured from the press, so nothing adds up; the view
	// takes the nearest place it can stand (VRZoomMoveView: any pixel while zoomed, the nearest tile
	// middle at 1x).
	const FLOAT dZoom = (FLOAT)VRZoomFactor( );
	const FLOAT dPX = (FLOAT)gsVRDragShiftX + (FLOAT)( gsVRDragPressX - sMouseX ) / dZoom;
	const FLOAT dPY = (FLOAT)gsVRDragShiftY + (FLOAT)( gsVRDragPressY - sMouseY ) / dZoom;
	if ( !VRZoomMoveView( gsVRDragAnchorX, gsVRDragAnchorY, dPX, dPY ) )
	{
		// Held at a map edge: the drag starts again from here, so that the map stays still while the
		// hand pushes on and follows it again as soon as the mouse turns.
		gsVRDragPressX = sMouseX;
		gsVRDragPressY = sMouseY;
		gsVRDragAnchorX = gsRenderCenterX;
		gsVRDragAnchorY = gsRenderCenterY;
		VRZoomShift( &gsVRDragShiftX, &gsVRDragShiftY );
	}
}

BOOLEAN VRViewDragFrame( INT16 sPointerX, INT16 sPointerY, BOOLEAN fHeld, BOOLEAN fPressOnView, BOOLEAN fViewReleased )
{
	// The hand's way is the pointer's moves added up: while a drag holds the pointer at the press
	// (VRViewDragOwnsMiddleButton puts it back each frame), the hand goes on.
	if ( gfVRDragPressed )
	{
		gsVRDragHandX = (INT16)( gsVRDragHandX + sPointerX - gsVRDragSeenX );
		gsVRDragHandY = (INT16)( gsVRDragHandY + sPointerY - gsVRDragSeenY );
		gsVRDragSeenX = sPointerX;
		gsVRDragSeenY = sPointerY;
	}
	const INT16 sMouseX = gfVRDragPressed ? gsVRDragHandX : sPointerX;
	const INT16 sMouseY = gfVRDragPressed ? gsVRDragHandY : sPointerY;

	if ( gfVRDragPressed )
	{
		if ( !fHeld )
		{
			gfVRDragPressed = FALSE;
			if ( !gfVRDragging )
				return( FALSE );	// a click: 1.13's middle-button action follows

			gfVRDragging = FALSE;
			gfVRDragSwallow = !fViewReleased;
			// the view settles on the nearest tile middle, where what is drawn and what is picked agree
			VRZoomSettle( &gsVRDragSettledX, &gsVRDragSettledY );
			gfVRDragJustEnded = TRUE;
			return( TRUE );
		}

		if ( !gfVRDragging && !VRViewHeldByGame( ) &&
			( abs( sMouseX - gsVRDragPressX ) > VR_VIEW_DRAG_THRESHOLD || abs( sMouseY - gsVRDragPressY ) > VR_VIEW_DRAG_THRESHOLD ) )
		{
			gfVRDragging = TRUE;
		}

		if ( !gfVRDragging )
			return( FALSE );

		if ( !VRViewHeldByGame( ) )
			VRViewDragMove( sMouseX, sMouseY );
		return( TRUE );
	}

	if ( gfVRDragSwallow )
	{
		// the release happened where the viewport region did not see it; its old "down" must not
		// become a click once the mouse is back over the map
		if ( !fViewReleased )
			return( TRUE );
		gfVRDragSwallow = FALSE;
	}

	if ( fHeld && fPressOnView )
	{
		gfVRDragPressed = TRUE;
		gfVRDragging = FALSE;
		gsVRDragPressX = gsVRDragHoldX = gsVRDragSeenX = gsVRDragHandX = sMouseX;
		gsVRDragPressY = gsVRDragHoldY = gsVRDragSeenY = gsVRDragHandY = sMouseY;
		INT32 iTile;
		giVRDragTile = GetMouseMapPos( &iTile ) ? iTile : -1;
		gsVRDragAnchorX = gsVRDragStartX = gsRenderCenterX;
		gsVRDragAnchorY = gsVRDragStartY = gsRenderCenterY;
		VRZoomShift( &gsVRDragShiftX, &gsVRDragShiftY );
		gsVRDragStartShiftX = gsVRDragShiftX;
		gsVRDragStartShiftY = gsVRDragShiftY;
	}
	return( FALSE );
}

BOOLEAN VRViewDragOwnsMiddleButton( )
{
	const BOOLEAN fInView = ( gViewportRegion.uiFlags & MSYS_MOUSE_IN_AREA ) ? TRUE : FALSE;
	const BOOLEAN fViewDown = ( gViewportRegion.ButtonState & MSYS_MIDDLE_BUTTON ) ? TRUE : FALSE;

	// the pointer as Windows has it now (gusMouseXPos follows only when the move is reported, so a
	// pointer put back would be counted twice)
	SGPPoint pt;
	GetMousePos( &pt );
	const BOOLEAN fOwned = VRViewDragFrame( (INT16)pt.iX, (INT16)pt.iY, gfMiddleButtonState, fInView && fViewDown, fInView && !fViewDown );

	// Andrzej, 17 December 2026: "Hold the cursor", then "Cursor should be held in place, but in relation
	// to the map, not the view." The pointer stays on the grabbed spot of the map: where the view's move
	// since the press puts that spot. Mostly that is where the hand put the pointer anyway; at a map edge
	// the view stops, and the pointer is put back on the spot while the hand's moves still count.
	if ( gfVRDragging )
	{
		const INT32 n = VRZoomFactor( );
		INT16 sShiftX, sShiftY;
		VRZoomShift( &sShiftX, &sShiftY );
		const INT32 iDX = gsRenderCenterX - gsVRDragStartX, iDY = gsRenderCenterY - gsVRDragStartY;
		const INT32 iMovedX = 2 * ( iDX - iDY ) + ( ( n > 1 ) ? sShiftX - gsVRDragStartShiftX : 0 );
		const INT32 iMovedY = iDX + iDY + ( ( n > 1 ) ? sShiftY - gsVRDragStartShiftY : 0 );
		// When the spot leaves the screen the pointer waits at its edge, VR_VIEW_DRAG_EDGE pixels in, and
		// is put back there each frame, so the hand can go on (Andrzej, 17 December 2026: "we should be
		// able to move the cursor outside the screen (and keep dragging)").
		const INT32 iSpotX = max( VR_VIEW_DRAG_EDGE, min( (INT32)SCREEN_WIDTH - 1 - VR_VIEW_DRAG_EDGE, gsVRDragHoldX - n * iMovedX ) );
		const INT32 iSpotY = max( VR_VIEW_DRAG_EDGE, min( (INT32)SCREEN_HEIGHT - 1 - VR_VIEW_DRAG_EDGE, gsVRDragHoldY - n * iMovedY ) );
		const INT32 iTolerance = max( 3, n + 1 );	// the view stands only on whole steps: no twitching for that
		if ( abs( iSpotX - pt.iX ) > iTolerance || abs( iSpotY - pt.iY ) > iTolerance )
		{
			const INT32 iX = iSpotX;
			const INT32 iY = iSpotY;
			SimulateMouseMovement( (UINT32)iX, (UINT32)iY );
			gsVRDragSeenX = (INT16)iX;
			gsVRDragSeenY = (INT16)iY;
		}
	}
	// the drag has ended and the view settled a little: the pointer goes along, staying on its spot
	if ( gfVRDragJustEnded )
	{
		gfVRDragJustEnded = FALSE;
		const INT32 n = VRZoomFactor( );
		if ( gsVRDragSettledX != 0 || gsVRDragSettledY != 0 )
		{
			const INT32 iX = max( 0, min( (INT32)SCREEN_WIDTH - 1, pt.iX - n * gsVRDragSettledX ) );
			const INT32 iY = max( 0, min( (INT32)SCREEN_HEIGHT - 1, pt.iY - n * gsVRDragSettledY ) );
			SimulateMouseMovement( (UINT32)iX, (UINT32)iY );
		}
	}
	return( fOwned );
}

BOOLEAN VRViewDragGrabbedTile( INT32* piMapPos )
{
	if ( !gfVRDragging || giVRDragTile < 0 )
		return( FALSE );
	*piMapPos = giVRDragTile;
	return( TRUE );
}

BOOLEAN VRViewDragActive( )
{
	return( gfVRDragging );
}

void VRViewDragTest( const char* szArgs, VRViewDragLog Log )
{
	int dx = 0, dy = 0, dx2 = 0, dy2 = 0;
	const int iRead = sscanf( szArgs, "%d %d %d %d", &dx, &dy, &dx2, &dy2 );
	if ( iRead != 2 && iRead != 4 )
	{
		Log( "  viewdrag: give dx dy, or dx dy dx2 dy2" );
		return;
	}
	if ( iRead == 2 )
	{
		dx2 = dx;
		dy2 = dy;
	}

	const INT16 sX0 = (INT16)( SCREEN_WIDTH / 2 );
	const INT16 sY0 = (INT16)( ( gsVIEWPORT_WINDOW_START_Y + gsVIEWPORT_WINDOW_END_Y ) / 2 );
	const INT16 sBeforeX = gsRenderCenterX;
	const INT16 sBeforeY = gsRenderCenterY;
	INT16 sBeforeShiftX, sBeforeShiftY;
	VRZoomShift( &sBeforeShiftX, &sBeforeShiftY );

	BOOLEAN fOwned = VRViewDragFrame( sX0, sY0, TRUE, TRUE, FALSE );
	const BOOLEAN fOwnedAtPress = fOwned;
	for ( int i = 1; i <= 10; ++i )
		fOwned |= VRViewDragFrame( (INT16)( sX0 + dx * i / 10 ), (INT16)( sY0 + dy * i / 10 ), TRUE, TRUE, FALSE );
	const INT16 sTurnX = gsRenderCenterX;
	const INT16 sTurnY = gsRenderCenterY;
	if ( iRead == 4 )
		for ( int i = 1; i <= 10; ++i )
			fOwned |= VRViewDragFrame( (INT16)( sX0 + dx + ( dx2 - dx ) * i / 10 ), (INT16)( sY0 + dy + ( dy2 - dy ) * i / 10 ), TRUE, TRUE, FALSE );
	const BOOLEAN fDrag = VRViewDragFrame( (INT16)( sX0 + dx2 ), (INT16)( sY0 + dy2 ), FALSE, FALSE, TRUE );

	// where the view would stand without the map's edges: the same rule as the drag, from the start
	const FLOAT dZoom = (FLOAT)VRZoomFactor( );
	INT16 sFreeX, sFreeY, sFreeShiftX, sFreeShiftY;
	VRZoomViewFor( sBeforeX, sBeforeY, (FLOAT)sBeforeShiftX - (FLOAT)dx2 / dZoom, (FLOAT)sBeforeShiftY - (FLOAT)dy2 / dZoom,
		( dZoom > 1.0f ) ? TRUE : FALSE, ( dZoom > 1.0f ) ? FALSE : TRUE, &sFreeX, &sFreeY, &sFreeShiftX, &sFreeShiftY );
	if ( fDrag )
		VRZoomNearestTileMiddle( sFreeX, sFreeY, &sFreeX, &sFreeY );	// where the view settles at the release
	INT16 sShiftX, sShiftY;
	VRZoomShift( &sShiftX, &sShiftY );

	if ( iRead == 4 )
		Log( "  VIEWDRAG %d %d then %d %d: centre before %d,%d at the turn %d,%d after %d,%d shift %d,%d, without the map's edges %d,%d shift %d,%d (%s); drag %s, owned at the press %s, during %s; Look follows %s",
			dx, dy, dx2, dy2, sBeforeX, sBeforeY, sTurnX, sTurnY, gsRenderCenterX, gsRenderCenterY, sShiftX, sShiftY, sFreeX, sFreeY, sFreeShiftX, sFreeShiftY,
			( sFreeX == gsRenderCenterX && sFreeY == gsRenderCenterY && sFreeShiftX == sShiftX && sFreeShiftY == sShiftY ) ? "same" : "an edge held it",
			fDrag ? "yes" : "no", fOwnedAtPress ? "yes" : "no", fOwned ? "yes" : "no", fDrag ? "no" : "yes" );
	else
		Log( "  VIEWDRAG %d %d: centre before %d,%d after %d,%d shift %d,%d, without the map's edges %d,%d shift %d,%d (%s); drag %s, owned at the press %s, during %s; Look follows %s",
			dx, dy, sBeforeX, sBeforeY, gsRenderCenterX, gsRenderCenterY, sShiftX, sShiftY, sFreeX, sFreeY, sFreeShiftX, sFreeShiftY,
			( sFreeX == gsRenderCenterX && sFreeY == gsRenderCenterY && sFreeShiftX == sShiftX && sFreeShiftY == sShiftY ) ? "same" : "an edge held it",
			fDrag ? "yes" : "no", fOwnedAtPress ? "yes" : "no", fOwned ? "yes" : "no", fDrag ? "no" : "yes" );
}
