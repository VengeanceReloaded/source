#ifndef VR_VIEW_DRAG_H
#define VR_VIEW_DRAG_H

// Dragging the tactical view with the middle mouse button.
//
// Andrzej, 17 December 2026, after the wheel and the middle button were listed and a layout
// was proposed (wheel to zoom, middle button held and dragged to move the view, a middle click
// still "Look"): "OK, build drag first." Zoom is not built.
//
// - Press the middle button over the battle map and move the mouse: the map follows the hand,
//   like a sheet of paper pushed around on a desk (also when zoomed, VRZoom.h). The view stops at the map's edges as the
//   arrow keys' scrolling does (1.13's SetRenderCenter, which centres the view on a merc).
// - A press that moves less than VR_VIEW_DRAG_THRESHOLD pixels before it is let go is still a
//   click: 1.13's middle-button actions happen as before ("Look", Alt + click for the firing
//   mode, or the alternate mouse commands). A press that has moved further is a drag and
//   nothing else: its release does not look.
// - While a drag runs the pointer stays on the grabbed spot of the map: at a map edge the map stops
//   and so does the pointer, while the hand's moves still count (Andrzej, 17 December 2026: "Cursor
//   should be held in place, but in relation to the map, not the view.").
// - When the grabbed spot leaves the screen the pointer waits just inside the edge and the drag goes
//   on. The highlighted tile stays the grabbed one, and when the drag ends the view settles on the
//   nearest tile middle (VRZoomSettle) and the pointer goes along.
// - A drag may end anywhere.
// - While a drag runs, scrolling at the screen's edges and with the arrow keys waits.
// - No drag while the game holds the view itself: the enemy's turn (the interface is locked)
//   or while the view slides to a target.
// - The middle button reaches the tactical view only with ENABLE_EXT_MOUSE_KEYS = TRUE in
//   Ja2_Options.ini (V:R's file has it).
//
// Hooks: the top of QueryTBMButton (Turn Based Input.cpp) and QueryRTMButton (Real Time
// Input.cpp), and ScrollWorld (renderworld.cpp).

#include "types.h"

#define VR_VIEW_DRAG_THRESHOLD	4	// pixels, in either direction, before a press becomes a drag
#define VR_VIEW_DRAG_EDGE		24	// pixels: how far inside the screen's edge the pointer waits while its spot is beyond

// Called first in each frame's middle-button check of the tactical view. TRUE: the middle button
// belongs to a drag this frame (one is running, or has just ended), and the caller drops its own
// middle-button handling, the click it may have begun included.
BOOLEAN VRViewDragOwnsMiddleButton( );

// GetMouseMapPos: while a drag runs, the highlighted tile is the one grabbed at the press.
BOOLEAN VRViewDragGrabbedTile( INT32* piMapPos );

// TRUE while a drag moves the view: the edge and key scrolling wait.
BOOLEAN VRViewDragActive( );

// For the test step "viewdrag": the same decisions on a given input instead of the mouse's.
// fHeld: the middle button is down. fPressOnView: the viewport region has the mouse in it and
// knows the middle button as down (a press began over the map). fViewReleased: the viewport
// region has the mouse in it and knows the middle button as up.
BOOLEAN VRViewDragFrame( INT16 sMouseX, INT16 sMouseY, BOOLEAN fHeld, BOOLEAN fPressOnView, BOOLEAN fViewReleased );

// The test step "viewdrag <dx> <dy> [<dx2> <dy2>]" (VRTest.h): a press in the middle of the view,
// the mouse moved by dx, dy in ten frames (and on to dx2, dy2 in ten more), the release, all through
// VRViewDragFrame; writes the centre before and after, where it would be without the map's edges,
// whether the press became a drag and whether 1.13's middle click would follow.
typedef void ( *VRViewDragLog )( const char* format, ... );
void VRViewDragTest( const char* szArgs, VRViewDragLog Log );

#endif
