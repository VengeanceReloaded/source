#ifndef VR_UNJAM_H
#define VR_UNJAM_H

// Unjamming a gun by hand, as in old V:R (its setting MANUAL_UNJAM, on in V:R).
//
// Andrzej, 20 December 2026, to the question "Unjamming a gun by hand ... Bring it back
// (recommended, a small job), or follow 1.13?": "All as recommended" (bring it back).
//
// In old V:R a jammed gun could be cleared on purpose, before the merc tried to fire it:
//
//   - The u key in the tactical screen acts on the selected merc's gun in his main hand
//     (the underbarrel gun when that fire mode is set; not a launcher):
//       jammed:  he tries to clear it, as below;
//       a gun that is chambered by hand (bolt action, pump) with a round in the magazine
//                but none in the chamber: he chambers one;
//       else:    he works the action, and one round goes out of the magazine (or the
//                external feed) unfired.
//     In 1.13 the u key went to the action cursor; old V:R gave the key to this, and so
//     does V:R here.
//   - The item description box's transformation menu (a click on the gun's big picture)
//     has "Unjam" for a jammed gun, "Unjam (N AP)" in turn-based combat; greyed when the
//     merc lacks the points.
//
// Clearing a jam, from the key or the menu (old V:R's own code, the same in both places):
//   - cost: the gun's own action points for chambering by hand, as the data and the
//     settings modify them (Sniper and Ranger traits shorten it as for chambering), or
//     AP_UNJAM when the gun is not chambered by hand; and BP_UNJAM breath points;
//   - chance: 1.13's unjam skill check (30 + mechanical / 2, the Technician bonus), made
//     easier or harder by the gun's reliability x 4; a gun with EasyUnjam always clears;
//   - cleared: one round goes out of the magazine (or the external feed); mechanical and
//     dexterity may grow (not for an EasyUnjam gun); he says "humm" or "cool";
//   - not cleared: the gun may lose a point of condition, the more likely the worse its
//     condition and reliability, and then he curses;
//   - either way the gun's lock-and-load sound plays (its manual reload sound when it is
//     chambered by hand). There is no message on the screen, as in old V:R; the key in
//     combat says so when the merc lacks the points (1.13's own line).
//
// What differs from old V:R: old V:R's game read BP_UNJAM from the key BP_WORK_ZIPPER by
// mistake, so a try cost 250 breath points (BP_WORK_ZIPPER = 250 in V:R's data); here it is
// BP_UNJAM, 10 in V:R's data, as 1.13 now reads it everywhere else (firing a jammed gun,
// the reload key). MANUAL_UNJAM itself is not read: V:R had it on and its data does not
// set it; the feature is always there.
//
// 1.13 has since (March 2026) added a try at unjamming to the reload key (Alt+R, the
// reload button): that is 1.13's and unchanged (AP_UNJAM, no round lost, a message).

#include "types.h"

class SOLDIERTYPE;
class OBJECTTYPE;
class POPUP;

// The action points a try costs this merc with this gun (old V:R's GetUnjamAP).
INT16 VRUnjamAP( SOLDIERTYPE* pSoldier, OBJECTTYPE* pObj );

// The u key in the tactical screen (Tactical/Turn Based Input.cpp), for the selected merc.
void VRUnjamKey( SOLDIERTYPE* pSoldier );

// The item description box's transformation menu (Tactical/Interface Items.cpp): adds
// "Unjam" when gpItemDescObject is a jammed gun, and sets fFound.
void VRUnjamAddMenuOption( POPUP* pPopup, BOOLEAN& fFound );

// The test step "unjam" (VRTest.h), with the test's log.
typedef void ( *VRUnjamLog )( const char* format, ... );
void VRUnjamTest( const char* szLine, VRUnjamLog Log );

#endif
