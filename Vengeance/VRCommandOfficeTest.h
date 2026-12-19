#ifndef VR_COMMAND_OFFICE_TEST_H
#define VR_COMMAND_OFFICE_TEST_H

// The test step "office" (VRTest.h): the Arulco War Office on the laptop, 1.13's Rebel Command (VRCommandOffice.h).
// Nothing here runs outside a test.

typedef void ( *VROfficeLog )( const char* format, ... );

void VRCommandOfficeTest( const char* szLine, VROfficeLog Log );

#endif
