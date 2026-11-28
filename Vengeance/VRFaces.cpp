#include "VRFaces.h"
#include "VRProfiles.h"
#include "vobject.h"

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
