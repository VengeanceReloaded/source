#ifndef VR_KEEPS_ON_H
#define VR_KEEPS_ON_H

// What a character will not take off, such as Babyface's sunglasses. Tags in MercProfiles.xml, the
// first three up to 4 times each:
//
// <VRKeepsOnSlot>3</VRKeepsOnSlot>           inventory slot (3 and 4: face); none: any
// <VRKeepsOnItem>2703</VRKeepsOnItem>        item he keeps on; none: whatever the slot holds
// <VRKeepsOnAccepts>2705</VRKeepsOnAccepts>  item he will swap it for, besides those he keeps on
// <VRKeepsOnQuote>62</VRKeepsOnQuote>        his line when he refuses
//
// An empty slot can be filled. Not saved with a game. Nails' vest stays 1.13's own code.

#include "types.h"
#include "FileMan.h"

class SOLDIERTYPE;

// Tactical/XML_Profiles.cpp
BOOLEAN VRIsKeepsOnTag( const char* szName );
BOOLEAN VRReadKeepsOnTag( const char* szName, const char* szText );
void VRKeepsOnEndOfProfile( UINT32 uiProfile, BOOLEAN fTextOnly );
void VRWriteKeepsOn( HWFILE hFile, UINT32 uiProfile );

// Beside each HandleNailsVestFetish: TRUE if he refuses, and has said his line. usReplaceItem NOTHING:
// taken off.
BOOLEAN VRKeepsOn( SOLDIERTYPE* pSoldier, UINT32 uiHandPos, UINT16 usReplaceItem );

// without the line, for tests
BOOLEAN VRKeepsOnRefuses( SOLDIERTYPE* pSoldier, UINT32 uiHandPos, UINT16 usReplaceItem );

// For tests: the profile's row, "-" if none.
void VRKeepsOnDescribe( UINT32 uiProfile, char* szOut, size_t uiSize );

#endif
