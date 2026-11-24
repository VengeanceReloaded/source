#ifndef VR_PROFILE_ID_H
#define VR_PROFILE_ID_H

// ProfileID: the type of a merc profile number.
//
// 1.13 keeps profile numbers in single bytes, which caps the game at 255 profiles.
// In V:R every variable, field, parameter and return value that carries a profile
// number is declared as ProfileID, and ProfileID is two bytes.
//
// What stays one byte, on purpose:
//   - 1.13's file formats. Map files keep the profile of a placed soldier in one
//     byte (SOLDIERCREATE_STRUCT::ubProfile113) and .npc script records keep the
//     NPC to trigger in one byte (NPCQuoteInfo::ubTriggerNPC). Existing files load
//     unchanged; placing or triggering a profile above 255 needs those formats
//     extended first.
//   - Copies into 1.13's old save-format structures.
//   - NO_PROFILE stays 200, a reserved number in the middle of the range.
//
// Finding declarations that still need the type, for example after merging from
// 1.13, is done with the compiler: Vengeance/tools/profileid_analysis.cmd turns
// the "possible loss of data" warning back on and profileid_fix.py retypes what
// it reports.

typedef unsigned short	ProfileID;

#endif
