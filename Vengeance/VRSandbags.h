#ifndef VR_SANDBAGS_H
#define VR_SANDBAGS_H

// An empty sandbag (1540) used on flat ground, dirt road or low grass with a shovel (1543) in the other
// hand becomes a filled one (1541), which builds the wall; 1.13 builds with 1540 directly.
// SANDBAG_FILLING_NEEDS_SHOVEL in Ja2_Options.ini, default TRUE. Costs four fifths of a wall piece in AP
// and breath. StructureConstruct.xml must list only the filled bag, StructureDeconstruct.xml give it back.

// Sounds of building, removing, filling and emptying, found by file name in Sounds.xml; one missing
// from the table leaves 1.13's sound.

#include "types.h"

class SOLDIERTYPE;

// The animation is 1.13's fence cutting.
enum VRFortificationWork { VR_WORK_NONE, VR_WORK_FILL, VR_WORK_BUILD, VR_WORK_REMOVE };
void VRFortificationWorkStarts( SOLDIERTYPE* pSoldier, VRFortificationWork eWork );
// TRUE during such work: no "cool" line (frame 766) or fence sound (791, where the work ends).
BOOLEAN VRFortificationWorkIsQuiet( SOLDIERTYPE* pSoldier );
void VRFortificationWorkEnds( SOLDIERTYPE* pSoldier );
// Frame 770. FALSE: 1.13's wire cutters.
BOOLEAN VRPlayFortificationSound( SOLDIERTYPE* pSoldier );
// TransformObject: emptying a filled bag. FALSE: 1.13's gun cocking.
BOOLEAN VRPlayTransformSound( SOLDIERTYPE* pSoldier, UINT16 usOrigItem );
// Number in the sound table, or -1 (for a test).
INT32 VRFortificationSoundNumber( VRFortificationWork eWork, BOOLEAN fEmptying );

BOOLEAN VRIsSandbagToFill( UINT16 usItem );

// From BuildFortification's place. FALSE: he could not, and a message says why.
BOOLEAN VRFillSandbag( SOLDIERTYPE* pSoldier, INT32 sGridNo );

// For tests: use empty bags on the tile east of the merc, with or without a shovel; log what he has.
typedef void ( *VRSandbagLog )( const char* format, ... );
void VRSandbagTestUse( UINT16 usProfile, BOOLEAN fShovel, INT32 iPile, VRSandbagLog Log );
void VRSandbagTestWrite( UINT16 usProfile, const char* szLabel, VRSandbagLog Log );

#endif
