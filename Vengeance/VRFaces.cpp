#include "VRFaces.h"
#include "VRProfiles.h"
#include "vobject.h"
#include "FileMan.h"
#include <string.h>

UINT16 VRFaceGearFrame( UINT16 usFaceIndex )
{
	// V:R's faces are numbered like its profiles, and its gear art was drawn for the old numbers:
	// also those of the six who now have 1.13's numbers (found by the data session, 28 Nov 2026:
	// Iggy on 68 would have worn the frame drawn for Ilya, who had that slot)
	return( (UINT16)VROldSlot( (ProfileID)usFaceIndex ) );
}

BOOLEAN VRVideoObjectHasFrame( UINT32 uiVideoObject, UINT16 usFrame )
{
	HVOBJECT hVObject = NULL;

	if ( !GetVideoObject( &hVObject, uiVideoObject ) || hVObject == NULL )
		return( FALSE );

	return( usFrame < hVObject->usNumberOfObjects );
}

BOOLEAN VRFaceFileExists( CHAR8* szFile )
{
	if ( FileExists( szFile ) )
		return( TRUE );

	// the same name with .jpc.7z for .sti. The name in szFile stays the .sti's: the picture loader, given an .sti
	// name, looks for the .jpc.7z beside it itself (sgp/himage.cpp, getFileReaderType, order JPC_FALLBACK), and it
	// knows no reader for a name that ends in .jpc.7z (it takes what follows the last dot, "7z"). Until 15 December
	// 2026 the packed name was written into szFile, and a face that had no .sti in any data folder came up blank:
	// the snow faces of Shadow and Monk in the test sweep of that day.
	const size_t uiLength = strlen( szFile );
	if ( uiLength < 4 || _stricmp( szFile + uiLength - 4, ".sti" ) != 0 )
		return( FALSE );

	CHAR8 szJPC[ 512 ];
	if ( uiLength + 4 >= sizeof( szJPC ) )
		return( FALSE );
	strcpy( szJPC, szFile );
	strcpy( szJPC + uiLength - 4, ".jpc.7z" );
	return( FileExists( szJPC ) );
}
