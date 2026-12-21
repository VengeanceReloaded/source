#ifndef VR_MAP_ITEMS_H
#define VR_MAP_ITEMS_H

// Fix of a 1.13 fault: items from maps older than format 8.0. Twelve bytes of an item's data mean
// different things for different items. 8.0 widened a field that only bombs have, but 1.13 moves the
// bytes behind it for every item, which garbles a gun's magazine number, grenade status and action
// state. Here guns, launchers, money and carrying gear keep the bytes as they are.

#include "types.h"

class ObjectData;
struct ObjectData_PRE_ITS;

// Before each stacked object of an item is read.
void VRMapItemBeingRead( UINT16 usItem );

// At the end of ObjectData::operator= from the old layout.
void VRMapItemDataFromOldLayout( ObjectData* pData, const ObjectData_PRE_ITS* pOld );

#endif
