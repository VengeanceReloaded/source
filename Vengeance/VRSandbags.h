#ifndef VR_SANDBAGS_H
#define VR_SANDBAGS_H

// Sandbags are filled before a wall is built of them.
//
// V:R, like the 1.13 of 2014 it came from, has two sandbag items: empty ones (1540,
// four to a pocket) and filled ones (1541). A merc with an empty one in his main
// hand and a shovel (1543) in the other filled it on flat ground, a dirt road or
// low grass; a filled one built the wall; a shovel took a wall down and gave filled
// ones back. 1.13 has since dropped the filling: its one sandbag item, 1540, builds
// the wall as it is, and the code for the two-step way is gone.
//
// Here the filling is back (Andrzej, 5 December 2026: "Filling sandbags with a
// shovel - yeah, it makes more sense than filling it with own hands, right? Maybe
// we can make .ini option for that? (shovel required/not)"; "Sandbags only"):
//
//   - An empty sandbag in the main hand is used on a tile as a building material
//     is: the cursor, the walk to the tile and the place to stand are 1.13's own.
//     Where 1.13 would start building, the merc digs there and the bag in his hand
//     becomes a filled one. From a pile of empty ones he fills one; the filled bag
//     goes into his pack, or to his feet if there is no room.
//   - The ground must be flat ground, a dirt road or low grass, as it was.
//   - [Tactical Gameplay Settings] SANDBAG_FILLING_NEEDS_SHOVEL in Ja2_Options.ini,
//     TRUE unless set: the shovel must be in his other hand. FALSE: bare hands do.
//   - It costs four fifths of what building a piece of wall costs, in action points
//     and in breath (old V:R: 200 against 250, and 500 against 700), and in a fight
//     he must have the points.
//
// The data's part (the data session): the empty sandbag is not a building material
// of StructureConstruct.xml, only the filled one is; taking a sandbag wall down gives
// filled ones (StructureDeconstruct.xml).

#include "types.h"

class SOLDIERTYPE;

// IsStructureConstructItem (Tactical/Handle Items.cpp): this item is used on a tile
// like a building material, though nothing is built with it.
BOOLEAN VRIsSandbagToFill( UINT16 usItem );

// SOLDIERTYPE::BuildFortification's place (Tactical/Soldier Control.cpp), where a
// merc standing beside the tile begins his work: he fills a sandbag there. TRUE: he
// did; FALSE: he could not, and a line on the screen says why.
BOOLEAN VRFillSandbag( SOLDIERTYPE* pSoldier, INT32 sGridNo );

// For tests (VRTest.h: the steps sandbag and sandbags), with the test's log.
// VRSandbagTestUse: the merc gets a pile of empty sandbags in his main hand and a shovel, or nothing, in the
// other, and uses the bags on the tile east of him through the game's own handling of an item used on a tile.
// VRSandbagTestWrite: what he holds, the sandbags of both kinds on him and at his feet, his action points.
typedef void ( *VRSandbagLog )( const char* format, ... );
void VRSandbagTestUse( UINT16 usProfile, BOOLEAN fShovel, INT32 iPile, VRSandbagLog Log );
void VRSandbagTestWrite( UINT16 usProfile, const char* szLabel, VRSandbagLog Log );

#endif
