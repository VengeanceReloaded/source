#ifndef VR_MAP_ITEMS_H
#define VR_MAP_ITEMS_H

// Items read from a map older than format 8.0: a fault of 1.13's own, found by the map
// editor's round trip on 30 November 2026 (stock-test\reports\roundtrip).
//
// An item's data begins with twelve bytes that mean different things for different
// items: for a gun the status, the ammunition type, the rounds left, the magazine's
// item number, the status of a loaded grenade and the state of the action; for money
// the amount; for a bomb, a switch or an action item the detonator, the frequency,
// who placed it and what it triggers. Format 8.0 widened one field of the bomb's
// layout ("who placed it", for the larger teams), and 1.13 converts older maps by
// moving the bytes behind that field (ObjectData::operator= from ObjectData_PRE_ITS,
// Tactical/Item Types.cpp). It does so for every item, though only a bomb has that
// field. For a gun the move cuts the magazine's item number to its low byte (item
// 417 becomes 161, another calibre's magazine), drops the grenade's status and puts
// the low byte of that status where the state of the action is kept.
//
// V:R's 180 maps of format 7 hold 1181 guns, on the ground and in the hands of placed
// people: 52 with a magazine above number 255, about a thousand that came out with a
// meaningless action state. The game misread them on every visit, and a map saved by
// the map editor had the misreading written into it.
//
// Here the twelve bytes are taken over as they are for the items whose layout did
// not change and reaches behind the widened field: guns and launchers, money and
// carrying gear. Everything else keeps 1.13's conversion, which is right for bombs.
// Format 8.0 maps are not touched. A candidate for 1.13 itself (README).

#include "types.h"

class ObjectData;
struct ObjectData_PRE_ITS;

// OBJECTTYPE::Load for maps (Ja2/SaveLoadGame.cpp), before each of the item's stacked
// objects is read: the item they belong to.
void VRMapItemBeingRead( UINT16 usItem );

// ObjectData::operator= from the old layout (Tactical/Item Types.cpp), at its end.
void VRMapItemDataFromOldLayout( ObjectData* pData, const ObjectData_PRE_ITS* pOld );

#endif
