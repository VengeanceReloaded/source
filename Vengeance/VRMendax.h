#ifndef VR_MENDAX_H
#define VR_MENDAX_H

// Mendax ("Paul" in H2, profile 612), the man behind Weekly Leaks. Threatened or attacked, he pleads:
// "Spare Mendax?" Yes: he leaves for good, and Weekly Leaks mails its ten issues as the campaign
// progresses, and tips on the conman Dwight (VRConman.cpp). No: he fights, for a bounty.
//
// Record 4 or an attack starts record 6, then 7: fact 608 "recognised", action 807, which asks.
// Yes: record 8 (fact 609, he walks off, action 808: fact 590 "spared", he is gone). No: record 10.
// Facts 591 to 600: issues sent.

#include "types.h"

class SOLDIERTYPE;

BOOLEAN VRMendaxDoAction( ProfileID ubTargetNPC, UINT16 usActionCode );

// TRUE if he had not been found out: he pleads instead of turning hostile.
BOOLEAN VRMendaxAttacked( SOLDIERTYPE* pTarget );

// TRUE for Manny: 1.13 lets him sell only once the barman before him, whose slot Mendax had, is dead.
BOOLEAN VRIsDealerFromStart( ProfileID profile );

void VRMendaxHourlyUpdate( void );

#endif
