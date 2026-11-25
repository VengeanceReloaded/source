#ifndef VR_ARTILLERY_H
#define VR_ARTILLERY_H

// Allied artillery in four sectors of V:R's endgame.
//
// Arulco's MLRS units shell N15 and N16 once Tyra has handed over Enrico's
// authorisation: her script's record 5 gives the player item 3038 and carries out
// action 801, which sets fact 601 and adds history line 201.
//
// The SCUD shells H14 and I14 once its authorisation has been put together: merging
// items 3037 and 3041 gives item 3039, which sets fact 602 and adds history line 202.
//
// While the player fights in such a sector with its fact set, every team's turn
// begins with an order for a strike. As 1.13's radio operators do it, the order
// leaves timed shells at the map's north entry point; when their time is up, eight
// shells fly from there and land around one of the sector's fixed target tiles. The
// sectors and the tiles are those of V:R's maps and are in a table in the .cpp.
//
// A copy of the old executable's code, which was 1.13's radio operator strike with
// the caller, the radio and the signal shell taken out.

#include "types.h"

// An NPC action code 1.13 does not know (through VRStory.h). TRUE if it is 800
// (history line 200, used by no script today) or 801.
BOOLEAN VRArtilleryDoAction( ProfileID ubTargetNPC, UINT16 usActionCode );

// Tactical/Items.cpp: a merge has turned an item into this one.
void VRArtilleryItemMerged( UINT16 usResultingItem );

// A team's turn begins (through VRStory.h).
void VRArtilleryTeamTurnBegins( UINT8 ubTeam );

// TileEngine/Explosion Control.cpp: timed artillery shells have gone off at this
// tile. TRUE if they were the allied artillery's, which has then fired on its own
// targets; 1.13's own handling must not fire them again. fHasOwner: a soldier
// ordered them, as 1.13's radio operators do; the allied artillery's have none.
BOOLEAN VRAlliedArtilleryFires( UINT16 usShellItem, BOOLEAN fHasOwner, INT32 sFromGridNo );

// For the test driver: strikes ordered and shells fired since the game was started.
void VRArtilleryCounts( UINT32* puiStrikesOrdered, UINT32* puiShellsFired );

#endif
