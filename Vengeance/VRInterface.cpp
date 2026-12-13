#include "VRInterface.h"
#include "Font Control.h"
#include "vobject.h"
#include "FileMan.h"
#include "Soldier Control.h"
#include "Animation Data.h"
#include "sysutil.h"
#include "Utilities.h"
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
