#ifndef VR_SECTOR_TEST_H
#define VR_SECTOR_TEST_H

// The test step "sectorval" (VRTest.h): 1.13's features that hang on values per sector and per facility, which V:R's
// data got on 19 December 2026: the private army Kerberus, captured mercs in Tixa, prisoners of war in their cells,
// snakes and thieving mercs. Nothing here runs outside a test.

typedef void ( *VRSectorLog )( const char* format, ... );

void VRSectorTest( const char* szLine, VRSectorLog Log );

#endif
