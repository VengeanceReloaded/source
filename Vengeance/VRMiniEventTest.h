#ifndef VR_MINI_EVENT_TEST_H
#define VR_MINI_EVENT_TEST_H

// The test step "minievent" (VRTest.h): 1.13's mini events with V:R's own script (gamedir-vr, Scripts\MiniEvents.lua;
// docs/mini-events.md says what each event does). Nothing here runs outside a test.

typedef void ( *VRMiniEventLog )( const char* format, ... );

void VRMiniEventTest( const char* szLine, VRMiniEventLog Log );

#endif
