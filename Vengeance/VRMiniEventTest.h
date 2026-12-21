#ifndef VR_MINI_EVENT_TEST_H
#define VR_MINI_EVENT_TEST_H

// Test step "minievent": V:R's Scripts\MiniEvents.lua.

typedef void ( *VRMiniEventLog )( const char* format, ... );

void VRMiniEventTest( const char* szLine, VRMiniEventLog Log );

#endif
