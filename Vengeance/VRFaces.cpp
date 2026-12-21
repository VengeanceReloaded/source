#include "VRFaces.h"
#include "VRProfiles.h"
#include "vobject.h"
#include "FileMan.h"
#include <string.h>

UINT16 VRFaceGearFrame( UINT16 usFaceIndex )
{
	// V:R's gear art has its frames at the old face numbers, also for the six who now have 1.13's numbers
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

	// Look for .jpc.7z beside the .sti, but leave szFile as the .sti name: the picture loader finds the
	// .jpc.7z itself and has no reader for a name ending in .7z.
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
