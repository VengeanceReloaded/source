#ifndef VR_PROFILE_ID_H
#define VR_PROFILE_ID_H

// ProfileID: the type of every merc profile number. Two bytes; 1.13's one byte caps the game at 255.
// 1.13's file formats keep their layout; the high byte goes into unused bytes of map placements
// (SOLDIERCREATE_STRUCT::VRMapProfileToFile) and of .npc records (NPCQuoteInfo::TriggerNPC).
// Still one byte: 1.13's old save structures and the original Prof.dat.
// NO_PROFILE is 200; in buddy and hated lists and NPC script triggers 255 also means "none".
// After a merge from 1.13, Vengeance/tools/profileid_analysis.cmd and profileid_fix.py find missed declarations.

typedef unsigned short	ProfileID;

// For headers that cannot see NUM_PROFILES; VRProfiles.cpp checks that they agree.
#define VR_NUM_PROFILES	1000

#endif
