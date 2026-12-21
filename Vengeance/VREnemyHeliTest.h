#ifndef VR_ENEMY_HELI_TEST_H
#define VR_ENEMY_HELI_TEST_H

// Test step "armyhelis": bases, raids, SAM sites, the pilot who survives a crash.

typedef void ( *VREnemyHeliLog )( const char* format, ... );

void VREnemyHeliTest( const char* szLine, VREnemyHeliLog Log );

#endif
