#include "types.h"
#include "VRGunPictures.h"
#include "VRGameOptions.h"
#include "Item Types.h"
#include "Items.h"
#include "FileMan.h"
#include "vobject.h"
#include "vobject_blitters.h"
#include "video.h"
#include <map>
#include <sstream>
#include <stdio.h>
#include <stdlib.h>

// --- the pictures, loaded once ---------------------------------------------------------------------------------------

// file name (as asked) -> video object; -1: no such file
static std::map<std::string, INT32> gVRGunPictureFiles;

static INT32 Picture( const std::string& file )
{
	std::map<std::string, INT32>::iterator found = gVRGunPictureFiles.find( file );
	if ( found != gVRGunPictureFiles.end() )
		return( found->second );

	INT32 iVO = -1;
	char szFile[ 128 ];
	_snprintf( szFile, sizeof( szFile ), "%s", file.c_str() );
	szFile[ sizeof( szFile ) - 1 ] = '\0';
	if ( FileExists( szFile ) )
	{
		VOBJECT_DESC VObjectDesc;
		VObjectDesc.fCreateFlags = VOBJECT_CREATE_FROMFILE;
		strcpy( VObjectDesc.ImageFile, szFile );
		UINT32 uiVO;
		if ( AddVideoObject( &VObjectDesc, &uiVO ) )
			iVO = (INT32)uiVO;
	}
	gVRGunPictureFiles[ file ] = iVO;
	return( iVO );
}

static std::string Name( UINT16 usGun, const char* szRest )
{
	char sz[ 128 ];
	_snprintf( sz, sizeof( sz ), "ExtImages\\%d_%s.sti", usGun, szRest );
	sz[ sizeof( sz ) - 1 ] = '\0';
	return( sz );
}

static std::string Name( UINT16 usGun, UINT16 usPart )
{
	char sz[ 32 ];
	sprintf( sz, "%d", usPart );
	return( Name( usGun, sz ) );
}

// --- which layers --------------------------------------------------------------------------------------------------

struct VRGunLayer
{
	std::string	file;
	INT16		sShiftX;
};

enum { PART_SCOPE, PART_SIGHT, PART_IRONSIGHT, PART_UNDERBARREL, PART_BIPOD, PART_FOREGRIP, PART_LASER, PART_MUZZLE,
	PART_EXTENDER, PART_RIFLEGRENADE, PART_BAYONET, PART_STOCK, PART_MAGWELL, PART_SLING, PART_INTERNAL, PART_EXTERNAL,
	PART_FEEDER, PART_KINDS };

// old V:R's order of the else-if chain that gave a part its kind
static const UINT32 gVRPartClass[ PART_KINDS ] = { AC_SCOPE, AC_SIGHT, AC_IRONSIGHT, AC_UNDERBARREL, AC_BIPOD, AC_FOREGRIP,
	AC_LASER, AC_MUZZLE, AC_EXTENDER, AC_RIFLEGRENADE, AC_BAYONET, AC_STOCK, AC_MAGWELL, AC_SLING, AC_INTERNAL, AC_EXTERNAL,
	AC_FEEDER };

// the first of the files that exists, or ""
static BOOLEAN TakeFirst( std::vector<VRGunLayer>& layers, const std::string& a, const std::string& b, INT16 sShiftX = 0 )
{
	const std::string* names[ 2 ] = { &a, &b };
	for ( int i = 0; i < 2; ++i )
	{
		if ( names[ i ]->empty() || Picture( *names[ i ] ) < 0 )
			continue;
		VRGunLayer layer = { *names[ i ], sShiftX };
		layers.push_back( layer );
		return( TRUE );
	}
	return( FALSE );
}

static void PickLayers( OBJECTTYPE* pObject, std::vector<VRGunLayer>& layers )
{
	layers.clear();
	if ( !gVRExternalOptions.fExtendedItemImages || pObject == NULL || !pObject->exists() )
		return;
	const UINT16 usGun = pObject->usItem;
	if ( Item[ usGun ].usItemClass != IC_GUN )
		return;
	// guns without any picture of their own leave at once
	if ( Picture( Name( usGun, "base" ) ) < 0 )
		return;

	UINT16 usPart[ PART_KINDS ] = { 0 };
	for ( attachmentList::iterator iter = (*pObject)[0]->attachments.begin(); iter != (*pObject)[0]->attachments.end(); ++iter )
	{
		if ( !iter->exists() )
			continue;
		for ( int kind = 0; kind < PART_KINDS; ++kind )
		{
			if ( Item[ iter->usItem ].attachmentclass & gVRPartClass[ kind ] )
			{
				usPart[ kind ] = iter->usItem;
				break;
			}
		}
	}

	// the base
	const UINT16 usStock = usPart[ PART_STOCK ], usAdapter = usPart[ PART_MAGWELL ];
	BOOLEAN fBase = FALSE;
	if ( usStock && usAdapter )
	{
		char sz[ 64 ];
		sprintf( sz, "base_%d_%d", usStock, usAdapter );
		std::string a = Name( usGun, sz );
		sprintf( sz, "base_stock_%d", usStock );
		std::string b = Name( usGun, sz );
		fBase = TakeFirst( layers, a, b );
		if ( !fBase )
		{
			sprintf( sz, "base_%d_adapter", usAdapter );
			fBase = TakeFirst( layers, Name( usGun, sz ), Name( usGun, "base_stock_adapter" ) );
		}
	}
	if ( !fBase && usStock )
	{
		char sz[ 64 ];
		sprintf( sz, "base_%d", usStock );
		fBase = TakeFirst( layers, Name( usGun, sz ), Name( usGun, "base_stock" ) );
	}
	if ( !fBase && usAdapter )
	{
		char sz[ 64 ];
		sprintf( sz, "base_%d", usAdapter );
		fBase = TakeFirst( layers, Name( usGun, sz ), Name( usGun, "base_adapter" ) );
	}
	if ( !fBase )
		fBase = TakeFirst( layers, Name( usGun, "base" ), "" );
	if ( !fBase )
		return;

	// the parts, in old V:R's order
	struct { int kind; const char* szName; } simple[] = {
		{ PART_SLING, "sling" }, { PART_IRONSIGHT, "ironsight" }, { PART_SCOPE, "scope" }, { PART_SIGHT, "sight" },
		{ PART_FOREGRIP, "grip" }, { PART_LASER, "laser" } };
	for ( size_t i = 0; i < sizeof( simple ) / sizeof( simple[0] ); ++i )
	{
		if ( usPart[ simple[i].kind ] )
			TakeFirst( layers, Name( usGun, usPart[ simple[i].kind ] ), Name( usGun, simple[i].szName ) );
	}

	if ( usPart[ PART_MUZZLE ] )
	{
		const UINT16 usMuzzle = usPart[ PART_MUZZLE ];
		if ( !TakeFirst( layers, Name( usGun, usMuzzle ), "" ) )
		{
			if ( Item[ usMuzzle ].percentnoisereduction > 20 )
				TakeFirst( layers, Name( usGun, "silencer" ), "" );
			else if ( ItemHasHiddenMuzzleFlash( usMuzzle ) )
				TakeFirst( layers, Name( usGun, "sup" ), "", -50 );
			else
				TakeFirst( layers, Name( usGun, "muzzle" ), "" );
		}
	}
	else if ( usPart[ PART_EXTENDER ] )
		TakeFirst( layers, Name( usGun, usPart[ PART_EXTENDER ] ), Name( usGun, "extender" ) );
	else if ( usPart[ PART_RIFLEGRENADE ] )
		TakeFirst( layers, Name( usGun, usPart[ PART_RIFLEGRENADE ] ), Name( usGun, "rgl" ) );

	struct { int kind; const char* szName; } after[] = {
		{ PART_BAYONET, "bayonet" }, { PART_UNDERBARREL, "ub" }, { PART_BIPOD, "bipod" }, { PART_INTERNAL, "internal" },
		{ PART_EXTERNAL, "external" }, { PART_FEEDER, "feeder" } };
	for ( size_t i = 0; i < sizeof( after ) / sizeof( after[0] ); ++i )
	{
		if ( usPart[ after[i].kind ] )
			TakeFirst( layers, Name( usGun, usPart[ after[i].kind ] ), Name( usGun, after[i].szName ) );
	}
}

// --- drawing -------------------------------------------------------------------------------------------------------

BOOLEAN VRHasGunPicture( OBJECTTYPE* pObject )
{
	std::vector<VRGunLayer> layers;
	PickLayers( pObject, layers );
	return( !layers.empty() );
}

BOOLEAN VRDrawGunPicture( UINT32 uiBuffer, OBJECTTYPE* pObject, INT16 sCenterX, INT16 sCenterY )
{
	std::vector<VRGunLayer> layers;
	PickLayers( pObject, layers );
	if ( layers.empty() )
		return( FALSE );

	for ( size_t i = 0; i < layers.size(); ++i )
	{
		const UINT32 uiVO = (UINT32)Picture( layers[i].file );
		HVOBJECT hVObject;
		if ( !GetVideoObject( &hVObject, uiVO ) )
			continue;

		// each layer centred on the point by its own size and offset, as old V:R's DrawBufferPic did
		INT32 iWidth, iHeight, iOffsetX, iOffsetY;
		if ( hVObject->ubBitDepth == 8 )
		{
			ETRLEObject* pTrav = &( hVObject->pETRLEObject[ 0 ] );
			iWidth = pTrav->usWidth;	iHeight = pTrav->usHeight;
			iOffsetX = pTrav->sOffsetX;	iOffsetY = pTrav->sOffsetY;
		}
		else if ( hVObject->p16BPPObject )
		{
			iWidth = hVObject->p16BPPObject->usWidth;	iHeight = hVObject->p16BPPObject->usHeight;
			iOffsetX = hVObject->p16BPPObject->sOffsetX;	iOffsetY = hVObject->p16BPPObject->sOffsetY;
		}
		else
			continue;

		const INT32 iX = sCenterX + layers[i].sShiftX - iWidth / 2 - iOffsetX;
		const INT32 iY = sCenterY - iHeight / 2 - iOffsetY;
		if ( hVObject->ubBitDepth == 8 )
			BltVideoObjectOutlineFromIndex( uiBuffer, uiVO, 0, iX, iY, 0, FALSE );
		else
			BltVideoObjectFromIndex( uiBuffer, uiVO, 0, iX, iY, VO_BLT_SRCTRANSPARENCY, NULL );
	}
	return( TRUE );
}

void VRGunPictureLayers( OBJECTTYPE* pObject, std::vector<std::string>& files )
{
	std::vector<VRGunLayer> layers;
	PickLayers( pObject, layers );
	files.clear();
	for ( size_t i = 0; i < layers.size(); ++i )
	{
		// the bare file name, without the folder
		std::string name = layers[i].file;
		size_t slash = name.find_last_of( '\\' );
		files.push_back( slash == std::string::npos ? name : name.substr( slash + 1 ) );
	}
}

// --- the test step -------------------------------------------------------------------------------------------------

// gunpicture <gun> [<part> ...] [expect <file> ...|expect plain]
void VRGunPictureTest( const char* szLine, VRGunPictureLog Log )
{
	std::istringstream in( szLine ? szLine : "" );
	std::vector<std::string> words;
	std::string word;
	while ( in >> word )
		words.push_back( word );

	const int iGun = words.empty() ? 0 : atoi( words[0].c_str() );
	if ( iGun <= 0 || iGun >= MAXITEMS || Item[ iGun ].usItemClass != IC_GUN )
	{
		Log( "GUNPICTURE: FAULT, not a gun: %s", szLine ? szLine : "" );
		return;
	}

	size_t uiWord = 1;
	OBJECTTYPE gun;
	CreateItem( (UINT16)iGun, 100, &gun );
	for ( ; uiWord < words.size() && words[ uiWord ] != "expect"; ++uiWord )
	{
		const int iPart = atoi( words[ uiWord ].c_str() );
		OBJECTTYPE part;
		if ( iPart <= 0 || iPart >= MAXITEMS || !CreateItem( (UINT16)iPart, 100, &part ) )
		{
			Log( "GUNPICTURE %d: FAULT, no such item: %s", iGun, words[ uiWord ].c_str() );
			return;
		}
		if ( !gun.AttachObject( NULL, &part, FALSE ) )
			Log( "GUNPICTURE %d: FAULT, %d does not attach to this gun", iGun, iPart );
	}

	std::string on;
	for ( attachmentList::iterator iter = gun[0]->attachments.begin(); iter != gun[0]->attachments.end(); ++iter )
	{
		if ( iter->exists() )
		{
			char sz[ 32 ];
			sprintf( sz, "%s%d", on.empty() ? "" : " ", iter->usItem );
			on += sz;
		}
	}

	std::vector<std::string> files;
	VRGunPictureLayers( &gun, files );
	std::string shown;
	for ( size_t i = 0; i < files.size(); ++i )
		shown += ( i ? " " : "" ) + files[i];
	if ( shown.empty() )
		shown = "plain";
	Log( "GUNPICTURE %d: parts on [%s], drawn: %s", iGun, on.c_str(), shown.c_str() );

	if ( uiWord < words.size() )
	{
		std::string expected;
		for ( size_t i = uiWord + 1; i < words.size(); ++i )
			expected += ( i > uiWord + 1 ? " " : "" ) + words[i];
		if ( _stricmp( expected.c_str(), shown.c_str() ) != 0 )
			Log( "GUNPICTURE %d: FAULT, expected %s", iGun, expected.c_str() );
	}
}
