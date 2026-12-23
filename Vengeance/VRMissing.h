#ifndef VR_MISSING_H
#define VR_MISSING_H

// Missing in action, from old V:R: an unhired A.I.M. or M.E.R.C. merc working elsewhere can go
// missing instead of dying, and may be found, die or be lost for ever. While missing he cannot
// be hired. The state is the profile's bMercStatus, so nothing else is saved.
// Settings: [Recruitment Settings], and 1.13's MERCS_CAN_DIE_ON_ASSIGNMENT for every death.

#include "types.h"
#include "VRProfileID.h"

// bMercStatus values after 1.13's last, MERC_FIRED_AS_A_POW (-8); old V:R's numbers
#define VR_MERC_IS_MIA_AND_ALIVE	-9
#define VR_MERC_IS_MIA_AND_DEAD		-10
#define VR_MERC_IS_MIA_FOREVER		-11

// Also TRUE for Bubba while he is the jailer in Tixa, and for a lost merc not yet found (below);
// neither is a bMercStatus.
BOOLEAN VRMercIsMissing( ProfileID ubProfile );

// Lost before the campaign: a merc on A.I.M.'s list whose profile is not A.I.M.'s (Fish, Frazzler), met
// and hired in Arulco. A.I.M. shows him missing until he first joins the team and never offers him for
// hire meanwhile (no fee, kit or gear shown); not rolled daily, no email, no count toward the cap.
BOOLEAN VRLostMercOnAim( ProfileID ubProfile );

// StrategicRemoveMerc: a lost merc who leaves the team alive becomes an A.I.M. merc like any other and
// leaves Arulco's map. The profile's type is saved, so nothing else is.
void VRLostMercLeavesTeam( ProfileID ubProfile );

// Daily, from MercDailyUpdate. Status (already missing) runs before the death roll, so nobody goes
// missing and is found on the same day; Roll (going missing) runs after it.
void VRMissingDailyStatus( ProfileID ubProfile );
void VRMissingDailyRoll( ProfileID ubProfile );

// FALSE if dead or missing. 1.13 sends a merc killed on assignment to a new job the same day.
BOOLEAN VRMercMayTakeNewJob( ProfileID ubProfile );

// names the merc by $MERCNAME$
BOOLEAN VRMissingIsEmail( UINT16 usMessageId );

// Shaded face with the words over it: A.I.M. member's page.
void VRMissingDrawAimFace( INT32 iX, INT32 iY, INT32 iWidth, INT32 iHeight );
// A.I.M.'s face index; iTextX, iTextY: the short word
void VRMissingDrawIndexFace( INT32 iX, INT32 iY, INT32 iWidth, INT32 iHeight, INT32 iTextX, INT32 iTextY, INT32 iTextWidth );
// M.E.R.C. member's page
void VRMissingDrawMercFace( INT32 iX, INT32 iY, INT32 iWidth, INT32 iHeight, INT32 iTextOffsetY );

// Draws the cause line of a death or missing email from Email_Death_Cause.edt or Email_MIA_Cause.edt,
// with $PLACE$ from Email_Death_MIA_Place.edt. Kept in the email's first data as
// (cause + 1) * 100 + place; 0: none, the email shows its own line.
// Setting: RANDOMIZED_DEATH_AND_MIA_EMAILS.
INT32 VRCauseAndPlace( BOOLEAN fDeath );
// For ModifyInsuranceEmails: swaps in the cause line. ubLine counts from 0.
struct email;
void VRCauseAndPlaceLine( struct email* pMail, UINT8 ubLine, CHAR16* pString );

// test step "missing ..."; szLine is what follows the word
typedef void ( *VRMissingLog )( const char* format, ... );
void VRMissingTest( const char* szLine, VRMissingLog Log );

#endif
