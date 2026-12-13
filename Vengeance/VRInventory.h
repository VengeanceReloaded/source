#ifndef VR_INVENTORY_H
#define VR_INVENTORY_H

// The old inventory and the old attachment systems are supported by V:R (Andrzej,
// 13 December 2026, asked whether they should be: "Optimally, yes."). 1.13 ties
// some things to the new systems that V:R's data wants under the old ones too:
//
// - Starting kits: A.I.M.'s page offers a merc's five kits (MercStartingGear.xml)
//   under the old inventory system as well, as old V:R did (e243e5c). The kit's
//   load-bearing gear does not go into the profile there: the old inventory has no
//   slots for it (old V:R fb84b75). M.E.R.C.'s page keeps 1.13's rule (kits under
//   the new inventory only), as old V:R did.
// - Default attachments (an item's <DefaultAttachment> in Items.xml) are put on
//   under the old attachment system too, as in old V:R (db8875c).

#include "types.h"

// EnableWeaponKitSelectionButtons, WeaponKitSelectionUpdate and the keys 1 to 5 on
// A.I.M.'s member page (Laptop/AimMembers.cpp): kits are offered. TRUE in V:R.
BOOLEAN VRKitsOffered( void );

// LoadMercProfiles (Tactical/Soldier Profile.cpp) and WeaponKitSelectionUpdate: an
// item of a kit's slots goes into the profile (not load-bearing gear under the old
// inventory).
BOOLEAN VRKitItemTaken( UINT16 usItem );

// AttachDefaultAttachments (Tactical/Items.cpp): default attachments are put on under
// the old attachment system too. TRUE in V:R.
BOOLEAN VRDefaultAttachmentsUnderOldSystem( void );

#endif
