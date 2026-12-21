#ifndef VR_INVENTORY_H
#define VR_INVENTORY_H

// Works in V:R under the old inventory and attachment systems too: A.I.M.'s five starting kits, without
// the load-bearing gear the old inventory has no slots for (M.E.R.C.'s stay new inventory only), and
// default attachments.

#include "types.h"

// TRUE in V:R.
BOOLEAN VRKitsOffered( void );

// FALSE for load-bearing gear under the old inventory.
BOOLEAN VRKitItemTaken( UINT16 usItem );

// TRUE in V:R.
BOOLEAN VRDefaultAttachmentsUnderOldSystem( void );

#endif
