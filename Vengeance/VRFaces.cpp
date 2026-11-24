#include "VRFaces.h"
#include "VRProfiles.h"
#include "vobject.h"

UINT16 VRFaceGearFrame( UINT16 usFaceIndex )
{
	// V:R's faces are numbered like its profiles, and its gear art was drawn for the old numbers
	if ( usFaceIndex >= VR_PROFILE_SHIFT )
		return( (UINT16)( usFaceIndex - VR_PROFILE_SHIFT ) );

	return( usFaceIndex );
}

BOOLEAN VRVideoObjectHasFrame( UINT32 uiVideoObject, UINT16 usFrame )
{
	HVOBJECT hVObject = NULL;

	if ( !GetVideoObject( &hVObject, uiVideoObject ) || hVObject == NULL )
		return( FALSE );

	return( usFrame < hVObject->usNumberOfObjects );
}
