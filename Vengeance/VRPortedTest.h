#ifndef VR_PORTED_TEST_H
#define VR_PORTED_TEST_H

// Test step "ported": checks of features ported from old V:R.

typedef void ( *VRPortedLog )( const char* format, ... );

void VRPortedTest( const char* szLine, VRPortedLog Log );

#endif
