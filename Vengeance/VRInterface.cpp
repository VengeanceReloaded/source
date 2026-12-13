#include "VRInterface.h"
#include "Font Control.h"
#include "vobject.h"
#include "FileMan.h"
#include "Soldier Control.h"
#include "Animation Data.h"
#include "sysutil.h"
#include "Utilities.h"
#include "WordWrap.h"
#include "Font.h"
#include "Item Types.h"
#include "Items.h"
#include "GameSettings.h"
#include "jascreens.h"
#include "screenids.h"
#include "MemMan.h"
#include "vobject_blitters.h"
#include "video.h"
#include <string>

extern BOOLEAN gfUseSingleCharWordsForWordWrap;
UINT8 UsingEDBSystem();	// Tactical/Interface Enhanced.h, which needs more headers before it
#include <stdio.h>

UINT8 VRPreBattleColour( UINT8 ubUsual )
{
	if ( ubUsual == FONT_BEIGE || ubUsual == FONT_YELLOW )
		return( FONT_WHITE );
	return( ubUsual );
}

UINT8 VRPreBattleCountColour( void )
{
	return( FONT_RED );
}

// --- a vehicle's picture in the old inventory ---------------------------------------------------------------------

struct VRVehiclePicture
{
	UINT8		ubBodyType;
	const char*	szName;
	UINT32		uiVO[ 2 ];
	BOOLEAN		fLoaded[ 2 ];
};

static VRVehiclePicture gVRVehiclePictures[] =
{
	{ HUMVEE,			"HUMVEE",			{ 0, 0 }, { FALSE, FALSE } },
	{ ELDORADO,			"ELDORADO",			{ 0, 0 }, { FALSE, FALSE } },
	{ ICECREAMTRUCK,	"ICECREAMTRUCK",	{ 0, 0 }, { FALSE, FALSE } },
	{ JEEP,				"JEEP",				{ 0, 0 }, { FALSE, FALSE } },
};

void VRLoadVehicleInventoryPictures( void )
{
	for ( VRVehiclePicture& picture : gVRVehiclePictures )
	{
		for ( int i = 0; i < 2; ++i )
		{
			picture.fLoaded[ i ] = FALSE;

			char szFile[ 128 ];
			sprintf( szFile, "INTERFACE\\inventory_figure_Vehicle_%s%s.sti", picture.szName, i ? "_h" : "" );
			if ( !FileExists( szFile ) )
				continue;

			VOBJECT_DESC VObjectDesc;
			VObjectDesc.fCreateFlags = VOBJECT_CREATE_FROMFILE;
			FilenameForBPP( szFile, VObjectDesc.ImageFile );
			picture.fLoaded[ i ] = AddVideoObject( &VObjectDesc, &picture.uiVO[ i ] );
		}
	}
}

void VRDeleteVehicleInventoryPictures( void )
{
	for ( VRVehiclePicture& picture : gVRVehiclePictures )
	{
		for ( int i = 0; i < 2; ++i )
		{
			if ( picture.fLoaded[ i ] )
				DeleteVideoObjectFromIndex( picture.uiVO[ i ] );
			picture.fLoaded[ i ] = FALSE;
		}
	}
}

// --- item descriptions cut to their box ---------------------------------------------------------------------------

UINT16 VRItemDescriptionLines( OBJECTTYPE* pObject )
{
	if ( guiCurrentScreen == MAP_SCREEN )
		return( UsingEDBSystem() ? 9 : 6 );
	if ( UsingNewInventorySystem() )
		return( 9 );
	if ( pObject && ( Item[ pObject->usItem ].usItemClass & IC_GUN ) )
		return( 3 );
	return( 5 );
}

static WRAPPED_STRING* Wrap( UINT16 usWidth, INT32 iFont, STR16 pString, UINT16* pusWidthUsed )
{
	*pusWidthUsed = usWidth;
	if ( gfUseSingleCharWordsForWordWrap )
		return( LineWrapForSingleCharWords( iFont, usWidth, pusWidthUsed, pString ) );
	return( LineWrap( iFont, usWidth, pusWidthUsed, pString ) );
}

UINT16 VRWrappedLineCount( UINT16 usWidth, INT32 iFont, STR16 pString )
{
	UINT16 usWidthUsed;
	WRAPPED_STRING* pFirst = Wrap( usWidth, iFont, pString, &usWidthUsed );
	return( DeleteWrappedString( pFirst ) );
}

UINT16 VRDisplayItemDescription( UINT16 usPosX, UINT16 usPosY, UINT16 usWidth, UINT8 ubGap, INT32 iFont, UINT8 ubColor, STR16 pString, UINT8 ubBackGroundColor, BOOLEAN fDirty, UINT32 uiFlags, OBJECTTYPE* pObject )
{
	const UINT16 usMaxLines = VRItemDescriptionLines( pObject );
	if ( !pString || VRWrappedLineCount( usWidth, iFont, pString ) <= usMaxLines )
		return( DisplayWrappedString( usPosX, usPosY, usWidth, ubGap, iFont, ubColor, pString, ubBackGroundColor, fDirty, uiFlags ) );

	UINT16 usWidthUsed;
	WRAPPED_STRING* pFirst = Wrap( usWidth, iFont, pString, &usWidthUsed );
	const UINT16 usHeight = WFGetFontHeight( iFont );
	UINT16 usLines = 0;

	for ( WRAPPED_STRING* pLine = pFirst; pLine && usLines < usMaxLines; pLine = pLine->pNextWrappedString, ++usLines )
	{
		if ( usLines + 1 < usMaxLines )
		{
			DrawTextToScreen( pLine->sString, usPosX, usPosY, usWidthUsed, iFont, ubColor, ubBackGroundColor, fDirty, uiFlags );
		}
		else
		{
			// the last line that fits: shortened until it fits with "..." after it, a word at a time while it can
			std::wstring line( pLine->sString );
			while ( !line.empty() && ( line.back() == L' ' || line.back() == L'.' || line.back() == L',' ) )
				line.pop_back();
			while ( !line.empty() && WFStringPixLength( ( line + L"..." ).c_str(), iFont ) > usWidthUsed )
			{
				const size_t space = line.find_last_of( L' ' );
				line.erase( space == std::wstring::npos ? line.size() - 1 : space );
				while ( !line.empty() && ( line.back() == L' ' || line.back() == L',' ) )
					line.pop_back();
			}
			line += L"...";
			DrawTextToScreen( line.c_str(), usPosX, usPosY, usWidthUsed, iFont, ubColor, ubBackGroundColor, fDirty, uiFlags );
		}
		usPosY += usHeight + ubGap;
	}

	DeleteWrappedString( pFirst );
	return( usLines * ( usHeight + ubGap ) );
}

// --- the laptop's frame -----------------------------------------------------------------------------------------------

STR VRLaptopFrameFile( void )
{
	static CHAR8 szPNG[] = "LAPTOP\\laptop3.png";
	static CHAR8 szSTI[] = "LAPTOP\\laptop3.sti";
	return( FileExists( szPNG ) ? szPNG : szSTI );
}

BOOLEAN VRDrawLaptopFrame( UINT32 uiLaptopObject )
{
	HVOBJECT hObject;
	if ( !GetVideoObject( &hObject, uiLaptopObject ) || hObject->ubBitDepth != 32 || !hObject->p16BPPObject )
		return( FALSE );

	const INT32 iWidth = hObject->p16BPPObject[ 0 ].usWidth;
	const INT32 iHeight = hObject->p16BPPObject[ 0 ].usHeight;

	// cut to the screen, whatever else clipping is set
	SGPRect ClipRect = { 0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1 };
	SGPRect OldClipRect;
	GetClippingRect( &OldClipRect );
	SetClippingRect( &ClipRect );
	BltVideoObject( FRAME_BUFFER, hObject, 0, ( SCREEN_WIDTH - iWidth ) / 2, ( SCREEN_HEIGHT - iHeight ) / 2, VO_BLT_SRCTRANSPARENCY | VO_BLT_CLIP, NULL );
	SetClippingRect( &OldClipRect );
	return( TRUE );
}

BOOLEAN VRDrawVehicleInventoryPicture( SOLDIERTYPE* pSoldier, INT8 bSubImageIndex, INT16 sX, INT16 sY )
{
	if ( !pSoldier || bSubImageIndex < 0 || bSubImageIndex > 1 )
		return( FALSE );

	for ( const VRVehiclePicture& picture : gVRVehiclePictures )
	{
		if ( picture.ubBodyType == pSoldier->ubBodyType && picture.fLoaded[ bSubImageIndex ] )
		{
			BltVideoObjectFromIndex( guiSAVEBUFFER, picture.uiVO[ bSubImageIndex ], 0, sX, sY, VO_BLT_SRCTRANSPARENCY, NULL );
			return( TRUE );
		}
	}
	return( FALSE );
}
