#ifndef VR_COMMAND_OFFICE_TEST_H
#define VR_COMMAND_OFFICE_TEST_H

// Test step "office": the War Office on the laptop.

typedef void ( *VROfficeLog )( const char* format, ... );

void VRCommandOfficeTest( const char* szLine, VROfficeLog Log );

#endif
