#ifndef VR_ENEMY_HELI_TEST_H
#define VR_ENEMY_HELI_TEST_H

// The test step "armyhelis" (VRTest.h): the enemy's helicopters (1.13's Strategic/ASD.cpp),
// which V:R uses in place of old V:R's paratroopers: the base at Burton Airport (N3),
// raids, the player's SAM sites and the pilot who survives a crash. Nothing here runs
// outside a test.

typedef void ( *VREnemyHeliLog )( const char* format, ... );

void VREnemyHeliTest( const char* szLine, VREnemyHeliLog Log );

#endif
