#ifndef VR_KEEPS_ON_H
#define VR_KEEPS_ON_H

// What a character will not take off: Babyface keeps his sunglasses on as Nails
// keeps his vest (old V:R, profile 73's HandleBabyfaceGlassesFetish, quote 62).
//
// Andrzej asked that it not be written into the code (13 December 2026: "Bring
// back. Does to need to be hardcoded, or is there some externalization
// available?"). 1.13 has none: Nails is profile 34, the vest slot and quote 61 in
// HandleNailsVestFetish (Tactical/Interface Panels.cpp), which stays as it is. So V:R
// reads its own table from MercProfiles.xml, as tags of the profile, the cheapest of
// 1.13's readers to extend (the same way as <VRLevelGrowth>, VRGrowth.h):
//
//   <VRKeepsOnSlot>3</VRKeepsOnSlot>       an inventory slot (1.13's numbers: 3 and 4
//   <VRKeepsOnSlot>4</VRKeepsOnSlot>       are the two face slots); up to 4; none: any
//   <VRKeepsOnItem>2703</VRKeepsOnItem>    an item he keeps on; up to 4; none: whatever
//                                          the slot holds
//   <VRKeepsOnAccepts>2705</VRKeepsOnAccepts>  an item he will swap it for; up to 4;
//                                          the items he keeps on are always accepted
//   <VRKeepsOnQuote>62</VRKeepsOnQuote>    the line he says when he refuses
//
// A profile with a slot or an item stated keeps them on. He refuses when the slot
// being changed is one of his and holds an item he keeps on, and it is taken off or
// swapped for something he does not accept: on the map screen, in the tactical
// panel, and when the player drops everything. An empty slot of his can be filled.
// Old V:R refused every change to his first face slot, empty or not.
//
// The table is read when the game starts and is not saved with a game.

#include "types.h"
#include "FileMan.h"

class SOLDIERTYPE;

// Tactical/XML_Profiles.cpp: is this one of the tags; take its text for the profile
// being read; the profile's end, with its number; the profile writer.
BOOLEAN VRIsKeepsOnTag( const char* szName );
BOOLEAN VRReadKeepsOnTag( const char* szName, const char* szText );
void VRKeepsOnEndOfProfile( UINT32 uiProfile, BOOLEAN fTextOnly );
void VRWriteKeepsOn( HWFILE hFile, UINT32 uiProfile );

// Beside each call of HandleNailsVestFetish: TRUE if the soldier refuses to have the
// item in slot uiHandPos taken off (usReplaceItem NOTHING) or swapped for
// usReplaceItem; he has said his line.
BOOLEAN VRKeepsOn( SOLDIERTYPE* pSoldier, UINT32 uiHandPos, UINT16 usReplaceItem );

// The same without the line, for a test.
BOOLEAN VRKeepsOnRefuses( SOLDIERTYPE* pSoldier, UINT32 uiHandPos, UINT16 usReplaceItem );

// For a test: the table's row of a profile ("-" if none).
void VRKeepsOnDescribe( UINT32 uiProfile, char* szOut, size_t uiSize );

#endif
