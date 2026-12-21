#ifndef VR_SWEEP_TEST_H
#define VR_SWEEP_TEST_H

// The test step "sweep": checks of game start, hiring, music, M.E.R.C., settings and files.

typedef void ( *VRSweepLog )( const char* format, ... );

void VRSweepTest( const char* szLine, VRSweepLog Log );

#endif
