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

// The sounds of the work, as in old V:R (1fd11e4, 2894af6): building a fortification,
// taking one down, filling a sandbag and emptying one each have a sound of V:R's
// (Sounds\build_fortification.ogg, remove_fortification.ogg, fill_sandbag.ogg,
// empty_sandbag.ogg), and the merc says no "cool" line and makes no fence sound at
// such work. The sounds are found by their file names in the sound table
// (TableData\Sounds\Sounds.xml), wherever the data puts them; one that is not in the
// table leaves 1.13's sound in its place (the wire cutters, the gun cocking). Old V:R
// numbered them 620 to 623 and keyed them on item flags of its own that 1.13 does not
// have; here they follow the work the merc has just begun.

#include "types.h"

class SOLDIERTYPE;

// Where SOLDIERTYPE begins work on a tile (Tactical/Soldier Control.cpp): he fills a
// sandbag, builds or takes a structure down. The animation that follows is 1.13's
// fence cutting.
enum VRFortificationWork { VR_WORK_NONE, VR_WORK_FILL, VR_WORK_BUILD, VR_WORK_REMOVE };
void VRFortificationWorkStarts( SOLDIERTYPE* pSoldier, VRFortificationWork eWork );
// AdjustToNextAnimationFrame (Tactical/Soldier Ani.cpp), the fence cutting's frames:
// TRUE while the soldier does such work (no "cool" line at 766, no fence sound at 791;
// the work counts as over at 791).
BOOLEAN VRFortificationWorkIsQuiet( SOLDIERTYPE* pSoldier );
void VRFortificationWorkEnds( SOLDIERTYPE* pSoldier );
// Frame 770: plays the work's sound and says TRUE, or FALSE for 1.13's wire cutters.
BOOLEAN VRPlayFortificationSound( SOLDIERTYPE* pSoldier );
// OBJECTTYPE::TransformObject (Tactical/Items.cpp): plays the sound of emptying a
// filled sandbag and says TRUE, or FALSE for 1.13's gun cocking.
BOOLEAN VRPlayTransformSound( SOLDIERTYPE* pSoldier, UINT16 usOrigItem );
// The sound table's number of one of the four, or -1 (for a test).
INT32 VRFortificationSoundNumber( VRFortificationWork eWork, BOOLEAN fEmptying );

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
