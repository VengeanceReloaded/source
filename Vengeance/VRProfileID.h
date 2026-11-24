#ifndef VR_PROFILE_ID_H
#define VR_PROFILE_ID_H

// ProfileID: the type of a merc profile number.
//
// 1.13 keeps profile numbers in single bytes, which caps the game at 255 profiles.
// In V:R every variable, field, parameter and return value that carries a profile
// number is declared as ProfileID, and ProfileID is two bytes. NUM_PROFILES is 1000.
//
// 1.13's file formats keep their layout, so existing files load unchanged, and each
// has a place for the second byte:
//   - Map files: a placed soldier's profile up to 255 is stored as 1.13 stores it.
//     A higher one goes into four bytes of the placement that are unused in a map
//     (SOLDIERCREATE_STRUCT::VRMapProfileToFile in Tactical/Soldier Create.h).
//   - .npc script records: the NPC to trigger has its high byte in the record's
//     spare byte (NPCQuoteInfo::TriggerNPC in TacticalAI/NPC.h).
// A map or script that uses a profile above 255 needs a V:R executable to read it.
//
// What stays one byte, on purpose:
//   - Copies into 1.13's old save-format structures and the original Prof.dat layout.
//
// Numbers with a special meaning: NO_PROFILE is 200. In buddy and hated lists and in
// NPC script triggers, 255 also means "none", as it does in 1.13's data.
//
// Finding declarations that still need the type, for example after merging from
// 1.13, is done with the compiler: Vengeance/tools/profileid_analysis.cmd turns
// the "possible loss of data" warning back on and profileid_fix.py retypes what
// it reports; profileid_fix.py --sources finds what the compiler cannot trace.

typedef unsigned short	ProfileID;

// The profile limit, for the few headers that need it without seeing NUM_PROFILES
// (Tactical/soldier profile type.h). VRProfiles.cpp checks that the two agree.
#define VR_NUM_PROFILES	1000

#endif
