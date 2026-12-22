#ifndef VR_OLD_COMBAT_TEST_H
#define VR_OLD_COMBAT_TEST_H

// Test step "oldcombat": the old V:R combat and interface rules (VROldCombat.h, VRCoverDisplay.h).

typedef void ( *VROldCombatLog )( const char* format, ... );

void VROldCombatTest( const char* szLine, VROldCombatLog Log );

#endif
