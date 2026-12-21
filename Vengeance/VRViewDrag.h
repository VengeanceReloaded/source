#ifndef VR_VIEW_DRAG_H
#define VR_VIEW_DRAG_H

// Dragging the tactical view with the middle mouse button. A press that moves less than
// VR_VIEW_DRAG_THRESHOLD is still 1.13's middle click. The pointer stays on the grabbed spot of the map.
// Needs ENABLE_EXT_MOUSE_KEYS = TRUE in Ja2_Options.ini.
// Hooks: QueryTBMButton, QueryRTMButton, ScrollWorld.

#include "types.h"

#define VR_VIEW_DRAG_THRESHOLD	4	// pixels
#define VR_VIEW_DRAG_EDGE		24	// pixels inside the screen edge where the pointer waits

// Call first in each frame's middle-button check. TRUE: a drag is running or has just ended, so the caller
// drops its own handling, including a click it began.
BOOLEAN VRViewDragOwnsMiddleButton( );

// GetMouseMapPos: during a drag the highlighted tile stays the grabbed one.
BOOLEAN VRViewDragGrabbedTile( INT32* piMapPos );

// TRUE: edge and key scrolling wait.
BOOLEAN VRViewDragActive( );

// One frame with given input, for the test step. fPressOnView and fViewReleased: the viewport region has the
// mouse and knows the button as down or up.
BOOLEAN VRViewDragFrame( INT16 sMouseX, INT16 sMouseY, BOOLEAN fHeld, BOOLEAN fPressOnView, BOOLEAN fViewReleased );

// Test step "viewdrag <dx> <dy> [<dx2> <dy2>]": ten frames for each move, then the release.
typedef void ( *VRViewDragLog )( const char* format, ... );
void VRViewDragTest( const char* szArgs, VRViewDragLog Log );

#endif
