#ifndef VR_TALK_VALUES_H
#define VR_TALK_VALUES_H

// How open a character is to each way of being talked to, from MercProfiles.xml.
//
// A character's answer to Friendly, Direct, Threaten and Recruit depends on four
// numbers of his profile (MERCPROFILESTRUCT::ubApproachVal), and the first approach
// tried on him changes them by twelve more (ubApproachMod). 1.13 reads these from
// Prof.dat alone, which holds the first 170 profiles. Every profile above gets 50
// for each approach and 100 (no change) for each modifier, whatever the character.
// V:R's own characters sit above 170, so all of them had become equally open: Ilya
// and Iggy 50 for Recruit where V:R had given them 240.
//
// V:R reads the numbers from MercProfiles.xml for any profile that states them:
//
//   <ubApproachVal>friendly direct threaten recruit</ubApproachVal>
//   <ubApproachMod>f d t r  f d t r  f d t r</ubApproachMod>
//
// The modifiers are percentages in three groups of four: the first group is applied
// when the character is first approached with Friendly, the second with Direct, the
// third with Threaten; within a group the four numbers change his Friendly, Direct,
// Threaten and Recruit values. A profile without the tags keeps what 1.13 gave it.
// Like the rest of the profile's XML data they are applied when a new game starts;
// a saved game carries its own values.

#include "types.h"
#include "FileMan.h"

// Tactical/XML_Profiles.cpp: is this one of the two tags; take the tag's text for the
// profile being read; the profile's end, with its number.
BOOLEAN VRIsTalkValuesTag( const char* szName );
BOOLEAN VRReadTalkValuesTag( const char* szName, const char* szText );
void VRTalkValuesEndOfProfile( UINT32 uiProfile, BOOLEAN fTextOnly );

// OverwriteMercProfileWithXMLData (Tactical/Soldier Profile.cpp).
void VRApplyTalkValues( UINT32 uiProfile );

// The profile writer of Tactical/XML_Profiles.cpp.
void VRWriteTalkValues( HWFILE hFile, UINT32 uiProfile );

#endif
