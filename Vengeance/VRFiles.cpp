#include "VRFiles.h"
#include "VRProfiles.h"
#include "Soldier Profile.h"
#include "files.h"
#include <wchar.h>

// text records per picture file; the texts follow in file number order, file 0 has none
#define RECORDS_PER_FILE	12

// 1.13's layout for a wanted man's file
#define FILE_FORMAT_PICTURE_AND_TEXT	3

// in the order of their texts
static const UINT16 gusMIAProfiles[ VR_FILE_MIA_COUNT ] =
{
	CONRAD,
	VR_FRAZZLER,
	VR_FISH,
	VR_BUBBA,
	VR_IGGY,
	VR_JOEY,
	MIGUEL,
};

BOOLEAN VRIsOwnFile( INT32 iFileCode )
{
	return( iFileCode >= VR_FILE_MIA_FIRST && iFileCode < VR_FILE_MIA_FIRST + VR_FILE_MIA_COUNT );
}

STR16 VRFileSender( INT32 iFileCode )
{
	static CHAR16 sName[ 16 ];

	swprintf( sName, 16, L"MIA #%d", iFileCode - VR_FILE_MIA_FIRST + 1 );
	return( sName );
}

UINT32 VRFileFirstRecord( INT32 iFileCode )
{
	return( (UINT32)( RECORDS_PER_FILE * ( iFileCode - 1 ) ) );
}

UINT32 VRFileRecordCount( INT32 /*iFileCode*/ )
{
	return( RECORDS_PER_FILE );
}

UINT16 VRFilePictureProfile( INT32 iFileCode, const UINT16* pusUsualProfiles )
{
	if ( VRIsOwnFile( iFileCode ) )
		return( gusMIAProfiles[ iFileCode - VR_FILE_MIA_FIRST ] );

	const UINT16 usUsual = pusUsualProfiles[ iFileCode + 1 ];

	// V:R's wanted men no longer in a 1.13 slot. Not file 4: Morris (641) has his portrait as big face 110
	// and none under his own number.
	if ( usUsual == T_REX )
		return( VR_DENTIST );
	if ( usUsual == DRUGGIST )
		return( VR_MENDAX );

	return( usUsual );
}

BOOLEAN VRAddWantedMenFiles( void )
{
	// V:R's Files.edt: 1 Slay, 2 MOM, 3 the Impostor, 4 Morris, 5 the Dentist, 6 Mendax. MOM and the
	// Impostor are dead in V:R's story.
	static const UINT8 ubFiles[] = { 1, 4, 5, 6 };

	for ( UINT32 i = 0; i < sizeof( ubFiles ) / sizeof( ubFiles[0] ); ++i )
		AddFilesToPlayersLog( ubFiles[ i ], 0, FILE_FORMAT_PICTURE_AND_TEXT, NULL, NULL );

	return( TRUE );
}

void VRAddMIAFiles( void )
{
	// files already in the laptop are not added again
	for ( INT32 iFile = 0; iFile < VR_FILE_MIA_COUNT; ++iFile )
		AddFilesToPlayersLog( (UINT8)( VR_FILE_MIA_FIRST + iFile ), 0, FILE_FORMAT_PICTURE_AND_TEXT, NULL, NULL );
}
