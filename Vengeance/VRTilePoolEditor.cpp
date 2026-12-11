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

extern INT16 iTopWinCutOff;		// Editor/selectwin.cpp: how far the open window is scrolled

// ---- the nine ground buttons

UINT32 VRTerrainButtonType( UINT32 uiButton )
{
	static const UINT16 types[] = { FIRSTTEXTURE, SECONDTEXTURE, THIRDTEXTURE, FOURTHTEXTURE, FIFTHTEXTURE, SIXTHTEXTURE, SEVENTHTEXTURE, REGWATERTEXTURE, DEEPWATERTEXTURE };
	return( uiButton < sizeof( types ) / sizeof( types[ 0 ] ) ? types[ uiButton ] : FIRSTTEXTURE );
}

UINT32 VRTerrainButtonShown( UINT32 uiButton, UINT32 uiChosenType )
{
	if ( uiButton == 6 && uiChosenType < SEVENTHTEXTURE && VRTilePoolIsPoolType( uiChosenType ) && gTileSurfaceArray[ uiChosenType ] )
		return( uiChosenType );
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

static INT32 SetOfPoolType( UINT32 uiType )
{
	INT32 iSet = -1;
	return( VRTilePoolDescribe( uiType, NULL, &iSet, NULL ) ? iSet : -1 );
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
	BuildDisplayWindow( spSpecs, susSpecs, sppList, spUpperLeft, spBottomRight, spSpacing, sfFlags );
}

BOOLEAN VRTilePoolEditorInfoLine( UINT32 uiType, UINT32 uiPicture )
{
	INT32 iNumber = 0, iSet = 0;
	const char* szFile = "";
	if ( !VRTilePoolDescribe( uiType, &iNumber, &iSet, &szFile ) )
		return( FALSE );
	mprintf( 2, 2, L"%S[%d] from tileset %d %s, pool tile %d (%d, like %S)", szFile, uiPicture, iSet, gTilesets[ iSet ].zName, iNumber,
			 (INT32)( gTileTypeStartIndex[ uiType ] + uiPicture ), gTileSurfaceName[ VRTilePoolBaseType( uiType ) ] );
	return( TRUE );
}

BOOLEAN VRTilePoolEditorFilterLine( INT32 iX, INT32 iY )
{
	if ( siShownSet < 0 || siShownSet >= MAX_TILESETS )
		return( FALSE );
	mprintf( iX, iY, L"Pool: tileset %d %s (TAB, SHIFT+TAB)", siShownSet, gTilesets[ siShownSet ].zName );
	return( TRUE );
}

#endif
