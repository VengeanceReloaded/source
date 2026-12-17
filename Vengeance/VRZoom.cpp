#include "VRZoom.h"
#include "VRViewDrag.h"
#include "renderworld.h"
#include "Isometric Utils.h"
#include "sysutil.h"
#include "vsurface.h"
#include "video.h"
#include "local.h"
#include "input.h"
#include "mousesystem.h"
#include "Button System.h"
#include "Interface.h"
#include "Interface Panels.h"
#include "Handle UI.h"
#include "Overhead.h"
#include "PATHAI.H"
#include "Soldier Find.h"
#include "overhead map.h"
#include "Tactical Placement GUI.h"
#include "Sys Globals.h"
#include "Interface Items.h"
#include "english.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <vector>

// See VRZoom.h.

extern INT32	iSMPanelButtons[];			// Tactical/Interface Panels.cpp
extern SGPRect	gClippingRect;				// TileEngine/renderworld.cpp
void GetGridNoScreenXY( INT32 sGridNo, INT16 *pScreenX, INT16 *pScreenY );	// Tactical/Handle UI.cpp

static UINT8	gubVRZoomStep		= 1;		// the step chosen with the wheel
static UINT8	gubVRZoomDrawn		= 1;		// the factor the last render used
static BOOLEAN	gfVRZoomRender		= FALSE;	// inside RenderWorld with the small view
static BOOLEAN	gfVRZoomSaveScaled	= FALSE;	// this render updates the save buffer
static UINT8	gubVRZoomRenderN	= 1;		// the factor of the render in progress
static INT32	giVRZoomUDepth		= 0;		// VRZoomUScope nesting

// While zoomed the world is drawn with a margin of VR_ZOOM_PAD_X by VR_ZOOM_PAD_Y small pixels on the
// right and at the bottom of the small view, and the enlarged picture is taken from it shifted by
// (half the margin + the view's shift): so the view can stand between the places 1.13 allows its
// centre (the middle of a tile, 40 pixels apart across and 20 down) and a drag follows the hand to
// the pixel. The shift, in world pixels, is within half the margin either way.
#define VR_ZOOM_PAD_X	40
#define VR_ZOOM_PAD_Y	20
static INT16	gsVRShiftX			= 0;
static INT16	gsVRShiftY			= 0;

// Andrzej doubted on 17 December 2026 that the renderer needs the centre on a tile's middle ("when I
// zoom in, I can smoothly drag the map pixel by pixel"). Tried: the view itself looks right anywhere,
// but the highlighted tile then wandered among neighbours ("tile cursor can still move between
// tiles"): 1.13's tile drawing has shortcuts that only hold on tile middles, so what is drawn and
// what the mouse picks part by a little. So: while a drag runs at 1x the centre may stand on any
// cell (the highlighted tile stays the grabbed one, VRViewDragGrabbedTile), and when it ends the view
// settles on the nearest tile middle (VRZoomSettle). 0 keeps tile middles during drags too.
#define VR_ZOOM_FREE_CENTRE	1
static BOOLEAN	gfVRFreeAsked		= FALSE;	// VRZoomMoveView is moving the view
static INT16	gsVRAskedX, gsVRAskedY;			// what ApplyScrolling was asked for
static INT16	gsVRBeforeX, gsVRBeforeY;		// and the centre before

// the full view while the small one is in the viewport variables
static INT16	gsFullStartX, gsFullStartY, gsFullEndX, gsFullEndY, gsFullWinStartY, gsFullWinEndY;
static SGPRect	gFullClip;

static INT16 FullStartX( )	{ return( gfVRZoomRender ? gsFullStartX : gsVIEWPORT_START_X ); }
static INT16 FullStartY( )	{ return( gfVRZoomRender ? gsFullStartY : gsVIEWPORT_START_Y ); }
static INT16 FullEndX( )	{ return( gfVRZoomRender ? gsFullEndX : gsVIEWPORT_END_X ); }
static INT16 FullEndY( )	{ return( gfVRZoomRender ? gsFullEndY : gsVIEWPORT_END_Y ); }

static INT16 Down( INT32 iValue, UINT8 n )	{ return( (INT16)( iValue / n ) ); }
static INT16 Up( INT32 iValue, UINT8 n )	{ return( (INT16)( ( iValue + n - 1 ) / n ) ); }

// the centres 1.13 uses: ( END - START ) / 2, of the full view and of the small one
static INT16 FullCX( )			{ return( (INT16)( ( FullEndX( ) - FullStartX( ) ) / 2 ) ); }
static INT16 FullCY( )			{ return( (INT16)( ( FullEndY( ) - FullStartY( ) ) / 2 ) ); }
static INT16 SmallCX( UINT8 n )	{ return( (INT16)( ( Up( FullEndX( ), n ) - Down( FullStartX( ), n ) ) / 2 ) ); }
static INT16 SmallCY( UINT8 n )	{ return( (INT16)( ( Up( FullEndY( ), n ) - Down( FullStartY( ), n ) ) / 2 ) ); }

UINT8 VRZoomMaxStep( )
{
	if ( SCREEN_WIDTH >= 1920 )
		return( 3 );
	if ( SCREEN_WIDTH >= 1024 )
		return( 2 );
	return( 1 );
}

UINT8 VRZoomFactor( )
{
	if ( gfEditMode || gfTacticalPlacementGUIActive || InOverheadMap( ) )
		return( 1 );
	return( min( gubVRZoomStep, VRZoomMaxStep( ) ) );
}

// u to real, without asking whether it applies
static void UToReal( UINT8 n, INT16* psX, INT16* psY )
{
	*psX = (INT16)( ( SmallCX( n ) + *psX - FullCX( ) - gsVRShiftX ) * n );
	*psY = (INT16)( ( SmallCY( n ) + *psY - FullCY( ) - gsVRShiftY ) * n );
}

void VRZoomOut( INT16* psX, INT16* psY )
{
	const UINT8 n = VRZoomFactor( );
	if ( n <= 1 || gfVRZoomRender || giVRZoomUDepth != 0 )
		return;
	UToReal( n, psX, psY );
}

VRZoomUScope::VRZoomUScope( )
{
	fOuter = ( giVRZoomUDepth == 0 ) ? TRUE : FALSE;
	++giVRZoomUDepth;
}

VRZoomUScope::~VRZoomUScope( )
{
	--giVRZoomUDepth;
}

void VRZoomUScope::Out( INT16* psX, INT16* psY )
{
	const UINT8 n = VRZoomFactor( );
	if ( !fOuter || n <= 1 || gfVRZoomRender )
		return;
	UToReal( n, psX, psY );
}

void VRZoomUScope::Out( INT32* piX, INT32* piY )
{
	INT16 sX = (INT16)*piX, sY = (INT16)*piY;
	Out( &sX, &sY );
	*piX = sX;
	*piY = sY;
}

void VRZoomUScope::OutAnchored( INT16* psX, INT16* psY, INT16 sAnchorDX )
{
	INT16 sX = (INT16)( *psX + sAnchorDX );
	INT16 sY = *psY;
	Out( &sX, &sY );
	*psX = (INT16)( sX - sAnchorDX );
	*psY = sY;
}

void VRZoomHalfView( INT16* psHalfX, INT16* psHalfY )
{
	const UINT8 n = VRZoomFactor( );
	if ( n <= 1 || gfVRZoomRender )
		return;
	*psHalfX = SmallCX( n );
	*psHalfY = SmallCY( n );
}

void VRZoomScreenOffsets( INT16 sScreenX, INT16 sScreenY, INT16 sExtraY, BOOLEAN fAlways, INT16* psOffsetX, INT16* psOffsetY )
{
	const UINT8 n = gfVRZoomRender ? gubVRZoomRenderN : VRZoomFactor( );
	if ( n <= 1 || ( gfVRZoomRender && !fAlways ) )
		return;
	*psOffsetX = (INT16)( Down( sScreenX, n ) + gsVRShiftX - SmallCX( n ) );
	*psOffsetY = (INT16)( Down( sScreenY, n ) + gsVRShiftY - SmallCY( n ) + sExtraY );
}

void VRZoomRealToU( INT16* psX, INT16* psY )
{
	const UINT8 n = gfVRZoomRender ? gubVRZoomRenderN : VRZoomFactor( );
	if ( n <= 1 )
		return;
	if ( gfVRZoomRender )
	{
		*psX = (INT16)( Down( *psX, n ) + VR_ZOOM_PAD_X / 2 + gsVRShiftX );
		*psY = (INT16)( Down( *psY, n ) + VR_ZOOM_PAD_Y / 2 + gsVRShiftY );
		return;
	}
	*psX = (INT16)( FullCX( ) + Down( *psX, n ) + gsVRShiftX - SmallCX( n ) );
	*psY = (INT16)( FullCY( ) + Down( *psY, n ) + gsVRShiftY - SmallCY( n ) );
}

// The offset of a screen point from the view's centre (the render centre), in world pixels, at factor n.
static void OffsetAt( UINT8 n, INT16 sX, INT16 sY, FLOAT* pdOX, FLOAT* pdOY )
{
	if ( n <= 1 )
	{
		*pdOX = (FLOAT)( sX - FullCX( ) );
		*pdOY = (FLOAT)( sY - FullCY( ) );
		return;
	}
	*pdOX = (FLOAT)( Down( sX, n ) - SmallCX( n ) + gsVRShiftX );
	*pdOY = (FLOAT)( Down( sY, n ) - SmallCY( n ) + gsVRShiftY );
}

void VRZoomShift( INT16* psShiftX, INT16* psShiftY )
{
	*psShiftX = gsVRShiftX;
	*psShiftY = gsVRShiftY;
}

void VRZoomCentreAsked( INT16 sX, INT16 sY )
{
	gsVRAskedX = sX;
	gsVRAskedY = sY;
	gsVRBeforeX = gsRenderCenterX;
	gsVRBeforeY = gsRenderCenterY;
}

// a move of ours asked for it, or the centre is only applied again (RenderWorld)
static BOOLEAN FreeWanted( )
{
	return( ( gfVRFreeAsked || ( gsVRAskedX == gsVRBeforeX && gsVRAskedY == gsVRBeforeY ) ) ? TRUE : FALSE );
}

void VRZoomCentreFree( INT16* psTempX, INT16* psTempY )
{
#if VR_ZOOM_FREE_CENTRE
	// the edges are tested where the centre was asked to be, not at its tile's middle: a straight edge
	// stays straight to slide along
	if ( !FreeWanted( ) )
		return;
	*psTempX = gsVRAskedX;
	*psTempY = gsVRAskedY;
#endif
}

void VRZoomCentreKeep( INT16 sTempX, INT16 sTempY )
{
#if VR_ZOOM_FREE_CENTRE
	// kept only if no map edge moved it
	if ( !FreeWanted( ) )
		return;
	if ( sTempX != gsVRAskedX || sTempY != gsVRAskedY )
		return;
	gsRenderCenterX = gsVRAskedX;
	gsRenderCenterY = gsVRAskedY;
#endif
}

void VRZoomViewFor( INT16 sBaseX, INT16 sBaseY, FLOAT dPX, FLOAT dPY, BOOLEAN fShift, BOOLEAN fFine, INT16* psCentreX, INT16* psCentreY, INT16* psShiftX, INT16* psShiftY )
{
	// The places the centre can take lie, seen from the base centre, at ( 2 u k, u r ) world pixels
	// with k and r both even or both odd: rows u pixels apart, each row's places 4 u apart and half a
	// step along from the next row's. u is 10 where the centre must be a tile's middle (zoomed: the
	// shift makes up the rest), 1 where it may be any cell (fFine: a drag at 1x). A mostly sideways
	// move keeps its row and takes the nearest place in it; a mostly up-and-down move keeps its column.
	const INT32 u = fFine ? 1 : CELL_X_SIZE;
	const FLOAT dK = dPX / (FLOAT)( 2 * u ), dR = dPY / (FLOAT)u;
	INT32 k, r;
	if ( fabs( dPX ) >= 2.0f * fabs( dPY ) )
	{
		r = (INT32)floor( dR + 0.5f );
		k = 2 * (INT32)floor( ( dK - (FLOAT)r ) / 2.0f + 0.5f ) + r;
	}
	else
	{
		k = (INT32)floor( dK + 0.5f );
		r = 2 * (INT32)floor( ( dR - (FLOAT)k ) / 2.0f + 0.5f ) + k;
	}
	*psCentreX = (INT16)( sBaseX + u * ( r + k ) / 2 );
	*psCentreY = (INT16)( sBaseY + u * ( r - k ) / 2 );
	*psShiftX = 0;
	*psShiftY = 0;
	if ( !fShift )
		return;

	// what is left over, in world pixels, is the shift of the enlarged picture
	*psShiftX = (INT16)max( -VR_ZOOM_PAD_X / 2, min( VR_ZOOM_PAD_X / 2, (INT32)floor( dPX - (FLOAT)( 2 * u * k ) + 0.5f ) ) );
	*psShiftY = (INT16)max( -VR_ZOOM_PAD_Y / 2, min( VR_ZOOM_PAD_Y / 2, (INT32)floor( dPY - (FLOAT)( u * r ) + 0.5f ) ) );
}

// 1.13 would take a centre there (ApplyScrolling's own test, without moving anything)
static BOOLEAN CentreAllowed( INT16 sX, INT16 sY )
{
	if ( sX == gsRenderCenterX && sY == gsRenderCenterY )
		return( TRUE );
	gfVRFreeAsked = TRUE;
	const BOOLEAN fAllowed = ApplyScrolling( sX, sY, FALSE, TRUE );
	gfVRFreeAsked = FALSE;
	return( fAllowed );
}

// From the view's middle at dFrom (allowed) towards dTo, both world pixels from the base centre:
// as far as 1.13 allows, found by halving.
static void Reach( INT16 sBaseX, INT16 sBaseY, BOOLEAN fShift, BOOLEAN fFine, FLOAT dFromX, FLOAT dFromY, FLOAT dToX, FLOAT dToY, FLOAT* pdX, FLOAT* pdY )
{
	INT16 sCX, sCY, sSX, sSY;
	VRZoomViewFor( sBaseX, sBaseY, dToX, dToY, fShift, fFine, &sCX, &sCY, &sSX, &sSY );
	if ( CentreAllowed( sCX, sCY ) )
	{
		*pdX = dToX;
		*pdY = dToY;
		return;
	}
	FLOAT dLo = 0.0f, dHi = 1.0f;
	for ( int i = 0; i < 10; ++i )
	{
		const FLOAT dMid = ( dLo + dHi ) / 2.0f;
		VRZoomViewFor( sBaseX, sBaseY, dFromX + ( dToX - dFromX ) * dMid, dFromY + ( dToY - dFromY ) * dMid, fShift, fFine, &sCX, &sCY, &sSX, &sSY );
		if ( CentreAllowed( sCX, sCY ) )
			dLo = dMid;
		else
			dHi = dMid;
	}
	*pdX = dFromX + ( dToX - dFromX ) * dLo;
	*pdY = dFromY + ( dToY - dFromY ) * dLo;
}

BOOLEAN VRZoomMoveView( INT16 sBaseX, INT16 sBaseY, FLOAT dPX, FLOAT dPY )
{
	const BOOLEAN fShift = ( VRZoomFactor( ) > 1 ) ? TRUE : FALSE;
	const BOOLEAN fFine = ( VR_ZOOM_FREE_CENTRE && !fShift && VRViewDragActive( ) ) ? TRUE : FALSE;

	// where the view's middle is now, seen from the base centre
	const INT32 iDX = gsRenderCenterX - sBaseX, iDY = gsRenderCenterY - sBaseY;
	const FLOAT dNowX = (FLOAT)( 2 * ( iDX - iDY ) + ( fShift ? gsVRShiftX : 0 ) );
	const FLOAT dNowY = (FLOAT)( iDX + iDY + ( fShift ? gsVRShiftY : 0 ) );

	// as far as the map allows, then along the edge: across, and up or down
	FLOAT dX, dY;
	Reach( sBaseX, sBaseY, fShift, fFine, dNowX, dNowY, dPX, dPY, &dX, &dY );
	BOOLEAN fHeld = ( dX != dPX || dY != dPY ) ? TRUE : FALSE;
	if ( fHeld )
	{
		Reach( sBaseX, sBaseY, fShift, fFine, dX, dY, dPX, dY, &dX, &dY );
		Reach( sBaseX, sBaseY, fShift, fFine, dX, dY, dX, dPY, &dX, &dY );
	}

	INT16 sCentreX, sCentreY, sShiftX, sShiftY;
	VRZoomViewFor( sBaseX, sBaseY, dX, dY, fShift, fFine, &sCentreX, &sCentreY, &sShiftX, &sShiftY );
	const BOOLEAN fShiftChanged = ( sShiftX != gsVRShiftX || sShiftY != gsVRShiftY ) ? TRUE : FALSE;
	gsVRShiftX = sShiftX;
	gsVRShiftY = sShiftY;
	if ( sCentreX != gsRenderCenterX || sCentreY != gsRenderCenterY )
	{
		gfVRFreeAsked = TRUE;
		SetRenderCenter( sCentreX, sCentreY );
		gfVRFreeAsked = FALSE;
	}
	else if ( fShiftChanged )
	{
		SetRenderFlags( RENDER_FLAG_FULL );
		guiForceRefreshMousePositionCalculation = TRUE;
	}
	return( !fHeld );
}

void VRZoomNearestTileMiddle( INT16 sX, INT16 sY, INT16* psX, INT16* psY )
{
	// of the four tile middles around, the nearest on the screen
	const INT16 sX0 = (INT16)( ( ( sX - CELL_X_SIZE / 2 ) / CELL_X_SIZE ) * CELL_X_SIZE + CELL_X_SIZE / 2 );
	const INT16 sY0 = (INT16)( ( ( sY - CELL_Y_SIZE / 2 ) / CELL_Y_SIZE ) * CELL_Y_SIZE + CELL_Y_SIZE / 2 );
	INT32 iBest = -1;
	*psX = sX0;
	*psY = sY0;
	for ( int i = 0; i < 4; ++i )
	{
		const INT16 sCX = (INT16)( sX0 + ( ( i & 1 ) ? CELL_X_SIZE : 0 ) );
		const INT16 sCY = (INT16)( sY0 + ( ( i & 2 ) ? CELL_Y_SIZE : 0 ) );
		const INT32 iDX = sCX - sX, iDY = sCY - sY;
		const INT32 iSX = 2 * ( iDX - iDY ), iSY = iDX + iDY;
		const INT32 iDist = iSX * iSX + iSY * iSY;
		if ( iBest < 0 || iDist < iBest )
		{
			iBest = iDist;
			*psX = sCX;
			*psY = sCY;
		}
	}
}

BOOLEAN VRZoomSettle( INT16* psMovedX, INT16* psMovedY )
{
	*psMovedX = 0;
	*psMovedY = 0;
	INT16 sX, sY;
	VRZoomNearestTileMiddle( gsRenderCenterX, gsRenderCenterY, &sX, &sY );
	if ( sX == gsRenderCenterX && sY == gsRenderCenterY )
		return( FALSE );
	const INT32 iDX = sX - gsRenderCenterX, iDY = sY - gsRenderCenterY;
	SetRenderCenter( sX, sY );
	if ( gsRenderCenterX != sX || gsRenderCenterY != sY )
		return( FALSE );
	*psMovedX = (INT16)( 2 * ( iDX - iDY ) );
	*psMovedY = (INT16)( iDX + iDY );
	return( TRUE );
}

void VRZoomSet( UINT8 ubStep, INT16 sScreenX, INT16 sScreenY )
{
	const UINT8 ubMax = VRZoomMaxStep( );
	if ( ubStep < 1 )
		ubStep = 1;
	if ( ubStep > ubMax )
		ubStep = ubMax;

	const UINT8 nOld = VRZoomFactor( );
	FLOAT dOldX, dOldY;
	OffsetAt( nOld, sScreenX, sScreenY, &dOldX, &dOldY );
	gubVRZoomStep = ubStep;
	const UINT8 nNew = VRZoomFactor( );
	if ( nOld == nNew )
		return;

	// the world point under the screen point stays there: the view's centre goes where that
	// point's offset at the new factor puts it, between tile middles through the shift
	const INT16 sShiftX = gsVRShiftX, sShiftY = gsVRShiftY;
	gsVRShiftX = gsVRShiftY = 0;
	FLOAT dNewX, dNewY;
	OffsetAt( nNew, sScreenX, sScreenY, &dNewX, &dNewY );
	gsVRShiftX = sShiftX;
	gsVRShiftY = sShiftY;
	VRZoomMoveView( gsRenderCenterX, gsRenderCenterY, dOldX - dNewX, dOldY - dNewY );

	SetRenderFlags( RENDER_FLAG_FULL | RENDER_FLAG_CHECKZ );
	guiForceRefreshMousePositionCalculation = TRUE;
}

// Ctrl + wheel: what the plain wheel did in 1.13 (Turn Based Input.cpp, HandleMouseTBWheel)
static void VRZoomNextMerc( INT32 iWheel )
{
	if ( gpItemPointer != NULL || gusSelectedSoldier == NOBODY )
		return;
	if ( gTacticalStatus.uiFlags & ENGAGED_IN_CONV )
		return;
	if ( gsCurInterfacePanel == SM_PANEL && !( ButtonList[ iSMPanelButtons[ NEXTMERC_BUTTON ] ]->uiFlags & BUTTON_ENABLED ) )
		return;

	SoldierID id;
	if ( iWheel > 0 )
		id = FindPrevActiveAndAliveMerc( gusSelectedSoldier, TRUE, TRUE );
	else
		id = FindNextMercInTeamPanel( gusSelectedSoldier, FALSE, FALSE );
	HandleLocateSelectMerc( id, LOCATEANDSELECT_MERC );
	ErasePath( TRUE );
	gfPlotNewMovement = TRUE;
	LocateSoldier( gusSelectedSoldier, SETLOCATOR );
}

BOOLEAN VRZoomWheel( INT32 iWheel )
{
	if ( iWheel == 0 || !( gViewportRegion.uiFlags & MSYS_MOUSE_IN_AREA ) )
		return( FALSE );
	if ( _KeyDown( ALT ) || gCurrentUIMode == CONFIRM_ACTION_MODE )
		return( FALSE );

	if ( _KeyDown( CTRL ) )
	{
		VRZoomNextMerc( iWheel );
		return( TRUE );
	}

	if ( gfEditMode || gfTacticalPlacementGUIActive || InOverheadMap( ) )
		return( FALSE );

	const INT32 iStep = (INT32)gubVRZoomStep + ( iWheel > 0 ? 1 : -1 );
	if ( iStep >= 1 && iStep <= VRZoomMaxStep( ) )
		VRZoomSet( (UINT8)iStep, gusMouseXPos, gusMouseYPos );
	return( TRUE );
}

void VRZoomRenderBegin( )
{
	const UINT8 n = VRZoomFactor( );
	if ( n != gubVRZoomDrawn )
	{
		SetRenderFlags( RENDER_FLAG_FULL | RENDER_FLAG_CHECKZ );
		gubVRZoomDrawn = n;
	}
	if ( n <= 1 )
		return;

	// every frame a full render: the picture of the last frame is enlarged and cannot be patched
	SetRenderFlags( RENDER_FLAG_FULL );
	gfVRZoomSaveScaled = ( gRenderFlags & RENDER_FLAG_SAVEOFF ) ? FALSE : TRUE;

	gsFullStartX	= gsVIEWPORT_START_X;
	gsFullStartY	= gsVIEWPORT_START_Y;
	gsFullEndX		= gsVIEWPORT_END_X;
	gsFullEndY		= gsVIEWPORT_END_Y;
	gsFullWinStartY	= gsVIEWPORT_WINDOW_START_Y;
	gsFullWinEndY	= gsVIEWPORT_WINDOW_END_Y;
	gFullClip		= gClippingRect;

	gsVIEWPORT_START_X			= Down( gsFullStartX, n );
	gsVIEWPORT_START_Y			= Down( gsFullStartY, n );
	gsVIEWPORT_END_X			= Up( gsFullEndX, n ) + VR_ZOOM_PAD_X;
	gsVIEWPORT_END_Y			= Up( gsFullEndY, n ) + VR_ZOOM_PAD_Y;
	gsVIEWPORT_WINDOW_START_Y	= Down( gsFullWinStartY, n );
	gsVIEWPORT_WINDOW_END_Y		= Up( gsFullWinEndY, n ) + VR_ZOOM_PAD_Y;
	gClippingRect.iLeft			= Down( gFullClip.iLeft, n );
	gClippingRect.iTop			= Down( gFullClip.iTop, n );
	gClippingRect.iRight		= Up( gFullClip.iRight, n ) + VR_ZOOM_PAD_X;
	gClippingRect.iBottom		= Up( gFullClip.iBottom, n ) + VR_ZOOM_PAD_Y;

	gubVRZoomRenderN = n;
	gfVRZoomRender = TRUE;
}

// Each pixel of the small view repeated n times across and down, the picture taken from the small
// view at ( iOffX, iOffY ): the small view, margin included, is copied aside first.
static std::vector<UINT16> gVRZoomCopy;

static void Enlarge( UINT32 uiBuffer, UINT8 n, INT32 iOffX, INT32 iOffY, INT32 iSmallW, INT32 iSmallH, INT32 iX0, INT32 iY0, INT32 iX1, INT32 iY1 )
{
	UINT32 uiPitchBytes;
	UINT8* pBytes = LockVideoSurface( uiBuffer, &uiPitchBytes );
	if ( pBytes == NULL )
		return;
	UINT16* pPixels = (UINT16*)pBytes;
	const UINT32 uiRow = uiPitchBytes / 2;

	gVRZoomCopy.resize( (size_t)iSmallW * iSmallH );
	for ( INT32 y = 0; y < iSmallH; ++y )
		memcpy( &gVRZoomCopy[ (size_t)y * iSmallW ], pPixels + y * uiRow, (size_t)iSmallW * sizeof( UINT16 ) );

	for ( INT32 y = iY0; y < iY1; ++y )
	{
		INT32 iSrcY = y / n + iOffY;
		if ( iSrcY < 0 ) iSrcY = 0;
		if ( iSrcY >= iSmallH ) iSrcY = iSmallH - 1;
		UINT16* pDst = pPixels + y * uiRow;
		const UINT16* pSrc = &gVRZoomCopy[ (size_t)iSrcY * iSmallW ];
		for ( INT32 x = iX0; x < iX1; ++x )
		{
			INT32 iSrcX = x / n + iOffX;
			if ( iSrcX >= iSmallW ) iSrcX = iSmallW - 1;
			pDst[ x ] = pSrc[ iSrcX ];
		}
	}
	UnLockVideoSurface( uiBuffer );
}

void VRZoomRenderEnd( )
{
	if ( !gfVRZoomRender )
		return;

	gsVIEWPORT_START_X			= gsFullStartX;
	gsVIEWPORT_START_Y			= gsFullStartY;
	gsVIEWPORT_END_X			= gsFullEndX;
	gsVIEWPORT_END_Y			= gsFullEndY;
	gsVIEWPORT_WINDOW_START_Y	= gsFullWinStartY;
	gsVIEWPORT_WINDOW_END_Y		= gsFullWinEndY;
	gClippingRect				= gFullClip;
	gfVRZoomRender = FALSE;

	const UINT8 n = gubVRZoomRenderN;
	const INT32 iOffX = VR_ZOOM_PAD_X / 2 + gsVRShiftX;
	const INT32 iOffY = VR_ZOOM_PAD_Y / 2 + gsVRShiftY;
	const INT32 iSmallW = min( (INT32)SCREEN_WIDTH, (INT32)Up( gsFullEndX, n ) + VR_ZOOM_PAD_X );
	const INT32 iSmallH = min( (INT32)SCREEN_HEIGHT, (INT32)Up( gsFullEndY, n ) + VR_ZOOM_PAD_Y );
	Enlarge( guiRENDERBUFFER, n, iOffX, iOffY, iSmallW, iSmallH, gsFullStartX, gsFullWinStartY, gsFullEndX, gsFullWinEndY );
	if ( gfVRZoomSaveScaled )
		Enlarge( guiSAVEBUFFER, n, iOffX, iOffY, iSmallW, iSmallH, gsFullStartX, gsFullWinStartY, gsFullEndX, gsFullWinEndY );
	InvalidateRegion( gsFullStartX, gsFullWinStartY, gsFullEndX, gsFullWinEndY );
}

// ---- test step "viewzoom" ------------------------------------------------------------------

void VRZoomTest( const char* szArgs, VRZoomLog Log )
{
	char szWord[ 32 ] = "";
	int iValue = 0;
	if ( sscanf( szArgs, "%31s", szWord ) != 1 )
	{
		Log( "  viewzoom: give a step (1 to 3) or \"check\"" );
		return;
	}

	if ( strcmp( szWord, "check" ) == 0 )
	{
		// The selected merc: his tile's screen position as 1.13's helper gives it (real), the tile
		// found back at that screen point, and his own screen position, each from the view's centre.
		if ( gusSelectedSoldier == NOBODY )
		{
			Log( "  viewzoom check: no merc selected" );
			return;
		}
		SOLDIERTYPE* pSoldier = gusSelectedSoldier;
		INT16 sTileX, sTileY, sMercX, sMercY;
		GetGridNoScreenXY( pSoldier->sGridNo, &sTileX, &sTileY );
		INT32 iBack = NOWHERE;
		GetScreenXYGridNo( sTileX, (INT16)( sTileY + 10 * VRZoomFactor( ) ), &iBack );
		GetSoldierScreenPos( pSoldier, &sMercX, &sMercY );
		const INT16 sCX = FullCX( ), sCY = FullCY( );
		Log( "  VIEWZOOM check at %d: merc %d on tile %d; the tile's screen point %d,%d (from the centre %d,%d) gives back tile %d (%s); the merc's screen point %d,%d (from the centre %d,%d)",
			VRZoomFactor( ), pSoldier->ubProfile, pSoldier->sGridNo, sTileX, sTileY, sTileX - sCX, sTileY - sCY,
			iBack, ( iBack == pSoldier->sGridNo ) ? "same" : "OTHER", sMercX, sMercY, sMercX - sCX, sMercY - sCY );
		return;
	}

	iValue = atoi( szWord );
	const INT16 sBeforeX = gsRenderCenterX, sBeforeY = gsRenderCenterY;
	VRZoomSet( (UINT8)max( 0, min( 255, iValue ) ), FullCX( ), FullCY( ) );
	Log( "  VIEWZOOM %d: factor %d (this screen allows up to %d), centre before %d,%d after %d,%d, shift %d,%d; the world shown from %d,%d to %d,%d (%d by %d)",
		iValue, VRZoomFactor( ), VRZoomMaxStep( ), sBeforeX, sBeforeY, gsRenderCenterX, gsRenderCenterY, gsVRShiftX, gsVRShiftY,
		gsTopLeftWorldX, gsTopLeftWorldY, gsBottomRightWorldX, gsBottomRightWorldY,
		gsBottomRightWorldX - gsTopLeftWorldX, gsBottomRightWorldY - gsTopLeftWorldY );
}
