#ifndef VR_TALK_VALUES_H
#define VR_TALK_VALUES_H

// How a character answers to each way of being talked to, from MercProfiles.xml. 1.13 reads this
// from Prof.dat alone, which ends at profile 169; everyone above gets 50 and 100 (no change).
//
//   <ubApproachVal>friendly direct threaten recruit</ubApproachVal>
//   <ubApproachMod>f d t r  f d t r  f d t r</ubApproachMod>
//
// Modifiers are percentages, one group per first approach: Friendly, Direct, Threaten.
// Applied when a new game starts; a saved game keeps its own.

#include "types.h"
#include "FileMan.h"

// for Tactical/XML_Profiles.cpp
BOOLEAN VRIsTalkValuesTag( const char* szName );
BOOLEAN VRReadTalkValuesTag( const char* szName, const char* szText );
void VRTalkValuesEndOfProfile( UINT32 uiProfile, BOOLEAN fTextOnly );

// from OverwriteMercProfileWithXMLData
void VRApplyTalkValues( UINT32 uiProfile );

// for the profile writer
void VRWriteTalkValues( HWFILE hFile, UINT32 uiProfile );

#endif
