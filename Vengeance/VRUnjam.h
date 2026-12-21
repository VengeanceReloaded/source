#ifndef VR_UNJAM_H
#define VR_UNJAM_H

// Unjamming a gun by hand, as in old V:R (its MANUAL_UNJAM, always on here): the u key, or "Unjam" in the
// item description box's menu. An unjammed gun: the key chambers a round or works the action, losing one.
// A try costs the chambering AP (AP_UNJAM if not chambered by hand) and BP_UNJAM; success loses a round,
// failure may damage the gun. 1.13's own try on the reload key (Alt+R) is separate and unchanged.
// Old V:R read BP_UNJAM from BP_WORK_ZIPPER by mistake (250 instead of 10).

#include "types.h"

class SOLDIERTYPE;
class OBJECTTYPE;
class POPUP;

// AP a try costs.
INT16 VRUnjamAP( SOLDIERTYPE* pSoldier, OBJECTTYPE* pObj );

// The u key in tactical, for the selected merc.
void VRUnjamKey( SOLDIERTYPE* pSoldier );

// Adds "Unjam" when gpItemDescObject is a jammed gun, and sets fFound.
void VRUnjamAddMenuOption( POPUP* pPopup, BOOLEAN& fFound );

// For the test step "unjam".
typedef void ( *VRUnjamLog )( const char* format, ... );
void VRUnjamTest( const char* szLine, VRUnjamLog Log );

#endif
