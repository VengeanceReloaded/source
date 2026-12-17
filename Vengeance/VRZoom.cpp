#include "VRZoom.h"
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
	*psX = (INT16)( ( SmallCX( n ) + *psX - FullCX( ) ) * n );
	*psY = (INT16)( ( SmallCY( n ) + *psY - FullCY( ) ) * n );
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
	*psOffsetX = (INT16)( Down( sScreenX, n ) - SmallCX( n ) );
	*psOffsetY = (INT16)( Down( sScreenY, n ) - SmallCY( n ) + sExtraY );
}

void VRZoomRealToU( INT16* psX, INT16* psY )
{
	const UINT8 n = gfVRZoomRender ? gubVRZoomRenderN : VRZoomFactor( );
	if ( n <= 1 )
		return;
	if ( gfVRZoomRender )
	{
		*psX = Down( *psX, n );
		*psY = Down( *psY, n );
		return;
	}
	*psX = (INT16)( FullCX( ) + Down( *psX, n ) - SmallCX( n ) );
	*psY = (INT16)( FullCY( ) + Down( *psY, n ) - SmallCY( n ) );
}

// the offset of a screen point from the centre, in world pixels, at factor n
static void OffsetAt( UINT8 n, INT16 sX, INT16 sY, INT16* psOX, INT16* psOY )
{
	if ( n <= 1 )
	{
		*psOX = (INT16)( sX - FullCX( ) );
		*psOY = (INT16)( sY - FullCY( ) );
		return;
	}
	*psOX = (INT16)( Down( sX, n ) - SmallCX( n ) );
	*psOY = (INT16)( Down( sY, n ) - SmallCY( n ) );
}

void VRZoomSet( UINT8 ubStep, INT16 sScreenX, INT16 sScreenY )
{
	const UINT8 ubMax = VRZoomMaxStep( );
	if ( ubStep < 1 )
		ubStep = 1;
	if ( ubStep > ubMax )
		ubStep = ubMax;

	const UINT8 nOld = VRZoomFactor( );
	gubVRZoomStep = ubStep;
	const UINT8 nNew = VRZoomFactor( );
	if ( nOld == nNew )
		return;

	// the world point under the screen point stays there
	INT16 sOldX, sOldY, sNewX, sNewY;
	OffsetAt( nOld, sScreenX, sScreenY, &sOldX, &sOldY );
	OffsetAt( nNew, sScreenX, sScreenY, &sNewX, &sNewY );
	FLOAT dCellX, dCellY;
	FloatFromScreenToCellCoordinates( (FLOAT)( sOldX - sNewX ), (FLOAT)( sOldY - sNewY ), &dCellX, &dCellY );
	SetRenderCenter( (INT16)( gsRenderCenterX + (INT16)floor( dCellX + 0.5f ) ), (INT16)( gsRenderCenterY + (INT16)floor( dCellY + 0.5f ) ) );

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
	gsVIEWPORT_END_X			= Up( gsFullEndX, n );
	gsVIEWPORT_END_Y			= Up( gsFullEndY, n );
	gsVIEWPORT_WINDOW_START_Y	= Down( gsFullWinStartY, n );
	gsVIEWPORT_WINDOW_END_Y		= Up( gsFullWinEndY, n );
	gClippingRect.iLeft			= Down( gFullClip.iLeft, n );
	gClippingRect.iTop			= Down( gFullClip.iTop, n );
	gClippingRect.iRight		= Up( gFullClip.iRight, n );
	gClippingRect.iBottom		= Up( gFullClip.iBottom, n );

	gubVRZoomRenderN = n;
	gfVRZoomRender = TRUE;
}

// Each pixel of the small view repeated n times across and down, in place: from the last pixel
// backwards, a pixel is read before anything is written over it.
static void Enlarge( UINT32 uiBuffer, UINT8 n, INT32 iX0, INT32 iY0, INT32 iX1, INT32 iY1 )
{
	UINT32 uiPitchBytes;
	UINT8* pBytes = LockVideoSurface( uiBuffer, &uiPitchBytes );
	if ( pBytes == NULL )
		return;
	UINT16* pPixels = (UINT16*)pBytes;
	const UINT32 uiRow = uiPitchBytes / 2;
	for ( INT32 y = iY1 - 1; y >= iY0; --y )
	{
		UINT16* pDst = pPixels + y * uiRow;
		const UINT16* pSrc = pPixels + ( y / n ) * uiRow;
		for ( INT32 x = iX1 - 1; x >= iX0; --x )
			pDst[ x ] = pSrc[ x / n ];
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
	Enlarge( guiRENDERBUFFER, n, gsFullStartX, gsFullWinStartY, gsFullEndX, gsFullWinEndY );
	if ( gfVRZoomSaveScaled )
		Enlarge( guiSAVEBUFFER, n, gsFullStartX, gsFullWinStartY, gsFullEndX, gsFullWinEndY );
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
	Log( "  VIEWZOOM %d: factor %d (this screen allows up to %d), centre before %d,%d after %d,%d; the world shown from %d,%d to %d,%d (%d by %d)",
		iValue, VRZoomFactor( ), VRZoomMaxStep( ), sBeforeX, sBeforeY, gsRenderCenterX, gsRenderCenterY,
		gsTopLeftWorldX, gsTopLeftWorldY, gsBottomRightWorldX, gsBottomRightWorldY,
		gsBottomRightWorldX - gsTopLeftWorldX, gsBottomRightWorldY - gsTopLeftWorldY );
}
