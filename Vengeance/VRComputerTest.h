#ifndef VR_COMPUTER_TEST_H
#define VR_COMPUTER_TEST_H

// Test step "computer": computers to hack and papers to read (InteractiveActions.xml,
// Scripts\Overhead.lua), on any tile.

typedef void ( *VRComputerLog )( const char* format, ... );

void VRComputerTest( const char* szLine, VRComputerLog Log );

#endif
