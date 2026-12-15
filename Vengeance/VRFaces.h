#ifndef VR_FACES_H
#define VR_FACES_H

// Face numbers of V:R's characters.
//
// A profile names its face by number (ubFaceIndex): the pictures are files called
// after that number. In 1.13 the face number is one byte, and a V:R character's
// pictures sat at the number of the 1.13 character whose slot it used. With V:R's
// characters at numbers of their own, their faces move the same way (old number
// plus 500), so that the 1.13 character gets its own pictures back. ubFaceIndex is
// two bytes here for that.
//
// One piece of art is not a file per face: the gear drawn over a face (gas mask,
// goggles) is one picture per item, with one frame per face number. V:R's art has
// the frame for a V:R face at the face's old number, and 1.13 reads the frame
// without checking that it exists.

#include "types.h"

// The frame of a face gear picture that belongs to a face number: for a face of
// V:R's own, the frame at its old number.
UINT16 VRFaceGearFrame( UINT16 usFaceIndex );

// FALSE if the picture has no such frame; the caller then draws nothing.
BOOLEAN VRVideoObjectHasFrame( UINT32 uiVideoObject, UINT16 usFrame );

// InternalInitFace (Tactical/Faces.cpp), where a camouflaged face is looked for: TRUE
// if the face's .sti is there, or else its .jpc.7z. szFile is left as it is: the
// loader, given the .sti's name, finds the .jpc.7z beside it itself. 29 of V:R's
// camouflaged faces are stored only as .jpc.7z; 1.13 looks for the .sti alone and
// shows the face without paint. As old V:R (66a6667).
BOOLEAN VRFaceFileExists( CHAR8* szFile );

#endif
