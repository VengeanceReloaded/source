#ifndef VR_PORTED_TEST_H
#define VR_PORTED_TEST_H

// The test step "ported" (VRTest.h): checks of the features of old V:R ported on
// 13 December 2026 after the completeness check (docs/completeness-check.md), each
// under a word of its own. The words are listed in VRTest.h.

typedef void ( *VRPortedLog )( const char* format, ... );

void VRPortedTest( const char* szLine, VRPortedLog Log );

#endif
