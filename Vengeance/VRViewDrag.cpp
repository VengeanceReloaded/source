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
static INT16	gsVRDragPressX, gsVRDragPressY;		// where the press began, on the screen
static INT16	gsVRDragAnchorX, gsVRDragAnchorY;	// the view's centre that belongs to the press point
static INT16	gsVRDragLastX, gsVRDragLastY;		// the centre asked for last

// The game moves the view itself, or will not have it moved: the enemy's turn, a slide to a target.
static BOOLEAN VRViewHeldByGame( )
{
	return( gfIgnoreScrolling == 1 || gCurrentUIMode == LOCKUI_MODE || !TileIsOutOfBounds( gTacticalStatus.sSlideTarget ) );
}

static void VRViewDragMove( INT16 sMouseX, INT16 sMouseY )
{
	// the map follows the hand: the centre moves against the mouse, by the mouse's way through the
	// enlarged picture when zoomed (VRZoom.h)
	const FLOAT dZoom = (FLOAT)VRZoomFactor( );
	FLOAT dCellX, dCellY;
	FloatFromScreenToCellCoordinates( (FLOAT)( gsVRDragPressX - sMouseX ) / dZoom, (FLOAT)( gsVRDragPressY - sMouseY ) / dZoom, &dCellX, &dCellY );
	const INT16 sX = (INT16)( gsVRDragAnchorX + (INT16)floor( dCellX + 0.5f ) );
	const INT16 sY = (INT16)( gsVRDragAnchorY + (INT16)floor( dCellY + 0.5f ) );
	if ( sX == gsVRDragLastX && sY == gsVRDragLastY )
		return;

	SetRenderCenter( sX, sY );

	// Held at a map edge: the anchor moves by what the edge kept back, so that the map follows the
	// hand again as soon as the mouse turns, not only once it is back where the edge was reached.
	gsVRDragAnchorX = (INT16)( gsVRDragAnchorX + gsRenderCenterX - sX );
	gsVRDragAnchorY = (INT16)( gsVRDragAnchorY + gsRenderCenterY - sY );
	gsVRDragLastX = gsRenderCenterX;
	gsVRDragLastY = gsRenderCenterY;
}

BOOLEAN VRViewDragFrame( INT16 sMouseX, INT16 sMouseY, BOOLEAN fHeld, BOOLEAN fPressOnView, BOOLEAN fViewReleased )
{
	if ( gfVRDragPressed )
	{
		if ( !fHeld )
		{
			gfVRDragPressed = FALSE;
			if ( !gfVRDragging )
				return( FALSE );	// a click: 1.13's middle-button action follows

			gfVRDragging = FALSE;
			gfVRDragSwallow = !fViewReleased;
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
		gsVRDragPressX = sMouseX;
		gsVRDragPressY = sMouseY;
		gsVRDragAnchorX = gsVRDragLastX = gsRenderCenterX;
		gsVRDragAnchorY = gsVRDragLastY = gsRenderCenterY;
	}
	return( FALSE );
}

BOOLEAN VRViewDragOwnsMiddleButton( )
{
	const BOOLEAN fInView = ( gViewportRegion.uiFlags & MSYS_MOUSE_IN_AREA ) ? TRUE : FALSE;
	const BOOLEAN fViewDown = ( gViewportRegion.ButtonState & MSYS_MIDDLE_BUTTON ) ? TRUE : FALSE;
	return( VRViewDragFrame( gusMouseXPos, gusMouseYPos, gfMiddleButtonState, fInView && fViewDown, fInView && !fViewDown ) );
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

	FLOAT dCellX, dCellY;
	const FLOAT dZoom = (FLOAT)VRZoomFactor( );
	FloatFromScreenToCellCoordinates( (FLOAT)-dx2 / dZoom, (FLOAT)-dy2 / dZoom, &dCellX, &dCellY );
	const INT16 sFreeX = (INT16)( sBeforeX + (INT16)floor( dCellX + 0.5f ) );
	const INT16 sFreeY = (INT16)( sBeforeY + (INT16)floor( dCellY + 0.5f ) );

	if ( iRead == 4 )
		Log( "  VIEWDRAG %d %d then %d %d: centre before %d,%d at the turn %d,%d after %d,%d, without the map's edges %d,%d (%s); drag %s, owned at the press %s, during %s; Look follows %s",
			dx, dy, dx2, dy2, sBeforeX, sBeforeY, sTurnX, sTurnY, gsRenderCenterX, gsRenderCenterY, sFreeX, sFreeY,
			( sFreeX == gsRenderCenterX && sFreeY == gsRenderCenterY ) ? "same" : "an edge held it",
			fDrag ? "yes" : "no", fOwnedAtPress ? "yes" : "no", fOwned ? "yes" : "no", fDrag ? "no" : "yes" );
	else
		Log( "  VIEWDRAG %d %d: centre before %d,%d after %d,%d, without the map's edges %d,%d (%s); drag %s, owned at the press %s, during %s; Look follows %s",
			dx, dy, sBeforeX, sBeforeY, gsRenderCenterX, gsRenderCenterY, sFreeX, sFreeY,
			( sFreeX == gsRenderCenterX && sFreeY == gsRenderCenterY ) ? "same" : "an edge held it",
			fDrag ? "yes" : "no", fOwnedAtPress ? "yes" : "no", fOwned ? "yes" : "no", fDrag ? "no" : "yes" );
}
