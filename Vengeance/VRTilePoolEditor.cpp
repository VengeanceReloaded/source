#ifdef JA2EDITOR

#include "VRTilePoolEditor.h"
#include "VRTilePool.h"
#include "TileDat.h"
#include "tiledef.h"
#include "Tile Surface.h"
#include "worlddef.h"
#include "WorldDat.h"
#include "selectwin.h"
#include "Font Control.h"
#include "english.h"
#include <vector>
#include <string.h>

extern INT16 iTopWinCutOff;		// Editor/selectwin.cpp: how far the open window is scrolled

// ---- the nine ground buttons

UINT32 VRTerrainButtonType( UINT32 uiButton )
{
	static const UINT16 types[] = { FIRSTTEXTURE, SECONDTEXTURE, THIRDTEXTURE, FOURTHTEXTURE, FIFTHTEXTURE, SIXTHTEXTURE, SEVENTHTEXTURE, REGWATERTEXTURE, DEEPWATERTEXTURE };
	return( uiButton < sizeof( types ) / sizeof( types[ 0 ] ) ? types[ uiButton ] : FIRSTTEXTURE );
}

UINT32 VRTerrainButtonShown( UINT32 uiButton, UINT32 uiChosenType )
{
	// a chosen pool texture shows on the seventh button, pool shallow water on the eighth, pool deep water on the ninth
	if ( uiChosenType <= DEEPWATERTEXTURE && VRTilePoolIsPoolType( uiChosenType ) && gTileSurfaceArray[ uiChosenType ] )
	{
		const INT32 iBase = VRTilePoolBaseType( uiChosenType );
		const UINT32 uiHome = iBase == REGWATERTEXTURE ? 7 : iBase == DEEPWATERTEXTURE ? 8 : 6;
		if ( uiButton == uiHome )
			return( uiChosenType );
	}
	return( VRTerrainButtonType( uiButton ) );
}

INT32 VRTerrainButtonPoolNumber( UINT32 uiButton, UINT32 uiChosenType )
{
	INT32 iNumber = 0;
	const UINT32 uiShown = VRTerrainButtonShown( uiButton, uiChosenType );
	return( VRTilePoolDescribe( uiShown, &iNumber, NULL, NULL ) ? iNumber : 0 );
}

// ---- the selection windows

static INT32		siShownSet = -1;		// the tileset whose pool tiles show; -1: the map's own tiles alone
static DisplaySpec*	spSpecs = NULL;			// what the open window was built from
static UINT16		susSpecs = 0;
static DisplayList**	sppList = NULL;
static SGPPoint*	spUpperLeft = NULL;
static SGPPoint*	spBottomRight = NULL;
static SGPPoint*	spSpacing = NULL;
static UINT16		sfFlags = 0;
static BOOLEAN		sfRebuilding = FALSE;	// TAB is building the window again
static BOOLEAN		sfHasPool = FALSE;		// the open window has pool tiles to step through

// The tileset a pool type shows under. A road picture read from the base tileset shows under the tileset whose road
// pieces it is laid with: the same picture file stands in the pool once for each road it is the picture of.
static INT32 SetOfPoolType( UINT32 uiType )
{
	INT32 iSet = -1;
	if ( !VRTilePoolDescribe( uiType, NULL, &iSet, NULL ) )
		return( -1 );
	const INT32 iPieces = VRTilePoolRoadPieces( uiType );
	if ( iSet == 0 && iPieces >= 0 )
		VRTilePoolDescribe( (UINT32)iPieces, NULL, &iSet, NULL );
	return( iSet );
}

BOOLEAN VRTilePoolEditorHides( UINT32 uiType )
{
	const INT32 iSet = SetOfPoolType( uiType );
	return( iSet >= 0 && iSet != siShownSet );
}

void VRTilePoolEditorRemember( void* pSpecs, UINT16 usCount, void* ppList, void* pUpperLeft, void* pBottomRight, void* pSpacing, UINT16 fFlags )
{
	spSpecs = (DisplaySpec*)pSpecs;
	susSpecs = usCount;
	sppList = (DisplayList**)ppList;
	spUpperLeft = (SGPPoint*)pUpperLeft;
	spBottomRight = (SGPPoint*)pBottomRight;
	spSpacing = (SGPPoint*)pSpacing;
	sfFlags = fFlags;

	// a window that is opened starts with the map's own tiles alone, whatever the last window showed
	if ( !sfRebuilding )
		siShownSet = -1;

	sfHasPool = FALSE;
	for ( UINT16 i = 0; i < susSpecs && !sfHasPool; ++i )
		if ( spSpecs[ i ].ubType == DISPLAY_GRAPHIC && SetOfPoolType( spSpecs[ i ].uiObjIndx ) >= 0 )
			sfHasPool = TRUE;
}

void VRTilePoolEditorKey( UINT32 uiKey )
{
	if ( ( uiKey != TAB && uiKey != SHIFT_TAB ) || !spSpecs || !sppList )
		return;

	// the tilesets this window has pool tiles from, in rising order
	std::vector<INT32> sets;
	for ( UINT16 i = 0; i < susSpecs; ++i )
	{
		if ( spSpecs[ i ].ubType != DISPLAY_GRAPHIC )
			continue;
		const INT32 iSet = SetOfPoolType( spSpecs[ i ].uiObjIndx );
		if ( iSet < 0 )
			continue;
		size_t at = 0;
		while ( at < sets.size() && sets[ at ] < iSet )
			++at;
		if ( at == sets.size() || sets[ at ] != iSet )
			sets.insert( sets.begin() + at, iSet );
	}
	if ( sets.empty() )
		return;

	// the next one, or the one before; past either end: the map's own tiles alone
	INT32 iNew = -1;
	if ( uiKey == TAB )
	{
		for ( size_t i = 0; i < sets.size() && iNew < 0; ++i )
			if ( sets[ i ] > siShownSet )
				iNew = sets[ i ];
	}
	else
	{
		if ( siShownSet < 0 )
			iNew = sets.back();
		else
			for ( size_t i = sets.size(); i > 0 && iNew < 0; --i )
				if ( sets[ i - 1 ] < siShownSet )
					iNew = sets[ i - 1 ];
	}
	siShownSet = iNew;

	// build the window again, from its top
	if ( *sppList )
		*sppList = TrashList( *sppList );
	iTopWinCutOff = (INT16)spUpperLeft->iY;
	sfRebuilding = TRUE;
	BuildDisplayWindow( spSpecs, susSpecs, sppList, spUpperLeft, spBottomRight, spSpacing, sfFlags );
	sfRebuilding = FALSE;

	// A long window (the objects) has the pool's tiles far below the map's own: where the first of them does not
	// show whole in the window as it opens, scroll to its row. A short window (the walls) stays at its top.
	if ( siShownSet >= 0 )
	{
		const DisplayList* pFirst = NULL;
		for ( const DisplayList* pNode = *sppList; pNode; pNode = pNode->pNext )
			if ( SetOfPoolType( pNode->uiObjIndx ) == siShownSet && ( !pFirst || pNode->iY < pFirst->iY ) )
				pFirst = pNode;
		if ( pFirst && pFirst->iY + pFirst->iHeight > spBottomRight->iY )
			iTopWinCutOff = pFirst->iY;
	}
}

BOOLEAN VRTilePoolEditorInfoLine( UINT32 uiType, UINT32 uiPicture )
{
	INT32 iNumber = 0, iSet = 0;
	const char* szFile = "";
	if ( !VRTilePoolDescribe( uiType, &iNumber, &iSet, &szFile ) )
		return( FALSE );
	INT32 iPiecesSet = 0;
	const char* szPieces = "";
	const INT32 iPieces = VRTilePoolRoadPieces( uiType );
	if ( iPieces >= 0 && VRTilePoolDescribe( (UINT32)iPieces, NULL, &iPiecesSet, &szPieces ) )
		mprintf( 2, 2, L"%S[%d] from tileset %d %s, pool tile %d (%d), road pieces %S of tileset %d", szFile, uiPicture, iSet, gTilesets[ iSet ].zName, iNumber,
				 (INT32)( gTileTypeStartIndex[ uiType ] + uiPicture ), szPieces, iPiecesSet );
	else
		mprintf( 2, 2, L"%S[%d] from tileset %d %s, pool tile %d (%d, like %S)", szFile, uiPicture, iSet, gTilesets[ iSet ].zName, iNumber,
				 (INT32)( gTileTypeStartIndex[ uiType ] + uiPicture ), gTileSurfaceName[ VRTilePoolBaseType( uiType ) ] );
	return( TRUE );
}

// ---- roads and fences

static UINT32 suiRoadPieces = ROADPIECES;	// what a road shape is laid with

void VRRoadChoose( UINT32 uiPictureType )
{
	const INT32 iPieces = VRTilePoolRoadPieces( uiPictureType );
	suiRoadPieces = ( iPieces >= 0 && gTileSurfaceArray[ iPieces ] ) ? (UINT32)iPieces : ROADPIECES;
}

UINT32 VRRoadPieces( void )
{
	return( suiRoadPieces );
}

static void AddSpec( DisplaySpec* pSpec, UINT32 uiType )
{
	pSpec->ubType = DISPLAY_GRAPHIC;
	pSpec->hVObject = gTileDatabase[ gTileTypeStartIndex[ uiType ] ].hTileSurface;
	pSpec->usStart = DISPLAY_ALL_OBJECTS;
	pSpec->usEnd = 0;
	pSpec->uiObjIndx = uiType;
}

void VRTilePoolEditorBanksAndRoads( void* pBanks, INT32 iBanks, void* pRoads, INT32 iRoads )
{
	DisplaySpec* pBank = (DisplaySpec*)pBanks;
	DisplaySpec* pRoad = (DisplaySpec*)pRoads;
	memset( pBank, 0, sizeof( DisplaySpec ) * iBanks );		// a place left empty is no picture and no text: the window passes it by
	memset( pRoad, 0, sizeof( DisplaySpec ) * iRoads );
	INT32 iBank = 0, iRoadAt = 0;

	// the bank window: every pool fence, and each road picture file once (it places the whole picture, as 1.13's
	// bank window does with the map's own, so the road pieces do not matter there)
	for ( UINT32 uiType = VRPOOL_FENCESTRUCT; uiType < FENCESTRUCT && iBank < iBanks; ++uiType )
		if ( gTileSurfaceArray[ uiType ] )
			AddSpec( &pBank[ iBank++ ], uiType );
	for ( UINT32 uiType = VRPOOL_DEBRISROCKS; uiType < DEBRISROCKS; ++uiType )
	{
		if ( !gTileSurfaceArray[ uiType ] )
			continue;
		INT32 iSet = 0, iOtherSet = 0;
		const char* szFile = "";
		const char* szOther = "";
		VRTilePoolDescribe( uiType, NULL, &iSet, &szFile );
		BOOLEAN fSeen = FALSE;
		for ( UINT32 uiOther = VRPOOL_DEBRISROCKS; uiOther < uiType && !fSeen; ++uiOther )
			fSeen = ( VRTilePoolDescribe( uiOther, NULL, &iOtherSet, &szOther ) && iOtherSet == iSet && _stricmp( szOther, szFile ) == 0 );
		if ( !fSeen && iBank < iBanks )
			AddSpec( &pBank[ iBank++ ], uiType );

		// the road window: the road pictures that are the 32 road shapes (the caves' six pictures of mine tracks stand
		// in the road slot too; they are not road shapes)
		if ( gTileDatabase[ gTileTypeStartIndex[ uiType ] ].hTileSurface->usNumberOfObjects >= 32 && iRoadAt < iRoads )
			AddSpec( &pRoad[ iRoadAt++ ], uiType );
	}
}

BOOLEAN VRTilePoolEditorFilterLine( INT32 iX, INT32 iY )
{
	if ( !sfHasPool || siShownSet >= MAX_TILESETS )
		return( FALSE );

	// chosen pool tiles of tilesets that do not show now: they stay chosen, so say that they are there
	INT32 iHidden = 0;
	if ( pSelList && pNumSelList )
		for ( INT32 i = 0; i < *pNumSelList; ++i )
			if ( VRTilePoolEditorHides( pSelList[ i ].uiObject ) )
				++iHidden;

	CHAR16 szLine[ 200 ], szHidden[ 60 ] = L"";
	if ( iHidden )
		swprintf( szHidden, 60, L", %d chosen not shown", iHidden );
	if ( siShownSet < 0 )
		swprintf( szLine, 200, L"Tileset: %s (TAB: tile pool)%s", gTilesets[ giCurrentTilesetID ].zName, szHidden );
	else
		swprintf( szLine, 200, L"Pool: tileset %d %s (TAB, SHIFT+TAB)%s", siShownSet, gTilesets[ siShownSet ].zName, szHidden );

	// at the window's right edge, clear of the line for the picture under the cursor; never left of where 1.13 puts it
	INT32 iAt = iX;
	if ( spBottomRight )
	{
		const INT32 iRight = (INT32)spBottomRight->iX - StringPixLength( szLine, FONT12POINT1 ) - 4;
		if ( iRight > iAt )
			iAt = iRight;
	}
	mprintf( iAt, iY, L"%s", szLine );
	return( TRUE );
}

#endif
