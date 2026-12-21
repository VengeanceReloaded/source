#ifndef VR_UNSEEN_TEST_H
#define VR_UNSEEN_TEST_H

// Test step "unseen": drives 1.13 features such as disease, weather and traps.

typedef void ( *VRUnseenLog )( const char* format, ... );

void VRUnseenTest( const char* szLine, VRUnseenLog Log );

#endif
