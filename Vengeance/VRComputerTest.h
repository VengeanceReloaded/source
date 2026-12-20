#ifndef VR_COMPUTER_TEST_H
#define VR_COMPUTER_TEST_H

// The test step "computer" (VRTest.h): computers to hack and papers to read (TableData\Map\InteractiveActions.xml and
// HandleInteractiveActionResult in Scripts\Overhead.lua), on any tile of the loaded map. Nothing here runs outside a
// test. What V:R has where: docs/special-computers.md.

typedef void ( *VRComputerLog )( const char* format, ... );

void VRComputerTest( const char* szLine, VRComputerLog Log );

#endif
