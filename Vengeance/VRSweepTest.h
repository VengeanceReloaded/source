#ifndef VR_SWEEP_TEST_H
#define VR_SWEEP_TEST_H

// The test step "sweep" (VRTest.h): checks written for the test sweep of 14 December 2026 over the features
// listed as "Built but not yet tested" in README.md: a real game start (the I.M.P. code, an I.M.P. character, a
// merc hired from A.I.M., the Mission Briefing), music, M.E.R.C.'s entries, settings and files. Each check is a
// word of its own; the words are listed in VRTest.h.

typedef void ( *VRSweepLog )( const char* format, ... );

void VRSweepTest( const char* szLine, VRSweepLog Log );

#endif
