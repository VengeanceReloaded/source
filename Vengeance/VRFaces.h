#ifndef VR_FACES_H
#define VR_FACES_H

// Face numbers of V:R's characters: the old number plus 500, so that 1.13's characters keep their
// pictures. Face gear (gas mask, goggles) is one picture per item with a frame per face; V:R's frames
// are at the old numbers, and 1.13 does not check that a frame exists.

#include "types.h"

// Gear picture frame of a face; the old number for V:R's own faces.
UINT16 VRFaceGearFrame( UINT16 usFaceIndex );

BOOLEAN VRVideoObjectHasFrame( UINT32 uiVideoObject, UINT16 usFrame );

// Camouflaged faces: TRUE if there is a .sti or a .jpc.7z; 1.13 looks for the .sti only.
BOOLEAN VRFaceFileExists( CHAR8* szFile );

#endif
