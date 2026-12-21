#ifndef VR_SECTOR_TEST_H
#define VR_SECTOR_TEST_H

// Test step "sectorval": 1.13 features that need per-sector and per-facility data:
// Kerberus, captives in Tixa, prisons, snakes, thieving mercs.

typedef void ( *VRSectorLog )( const char* format, ... );

void VRSectorTest( const char* szLine, VRSectorLog Log );

#endif
