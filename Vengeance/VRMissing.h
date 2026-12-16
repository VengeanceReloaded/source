#ifndef VR_MISSING_H
#define VR_MISSING_H

// Missing in action: an A.I.M. or M.E.R.C. merc who is away working for someone
// else (not hired by the player) can go missing instead of dying. Old V:R's
// feature (2013, commits ba358ec and 20edd5a of the old source), brought back on
// 13 December 2026 (Andrzej: "MIA - to be reintroduced. But let's disable deaths
// by default, only missing.").
//
// How it goes, once a day, for every A.I.M. and M.E.R.C. merc not on the team:
//   - working elsewhere: after 1.13's roll for a death on assignment, a roll out of
//     1000 for going missing (BASE_CHANCE_MERC_GETS_MIA_ON_ASSIGNMENT minus his
//     level, changed by traits and disabilities). Missing, he is alive or dead
//     (CHANCE_MIA_IS_ALIVE plus his level), and always alive while 1.13's
//     MERCS_CAN_DIE_ON_ASSIGNMENT is FALSE. He counts toward the cap on mercs who
//     die while not hired (MAX_MERC_DEATHS_* of the difficulty), and an A.I.M.
//     merc's going missing is announced by A.I.M.'s email.
//   - missing and alive: one roll out of 100 that may find him (he goes home and
//     is available again in a day or two; the cap gets his place back; A.I.M.
//     emails), kill him (only while mercs can die on assignment), or lose him for
//     ever.
//   - missing and dead: found dead (he is dead; A.I.M. emails), or lost for ever.
//   - lost for ever: stays missing to the end of the game.
// A missing merc cannot be hired, the A.I.M. and M.E.R.C. pages show his face
// shaded and say he is missing, and A.I.M.'s contact button is off. He is not sent
// on another assignment while missing (1.13 would have: see VRMercMayTakeNewJob).
//
// Settings, [Recruitment Settings] in Ja2_Options.ini (gVRExternalOptions):
//   MERCS_CAN_GET_MIA_ON_ASSIGNMENT, BASE_CHANCE_MERC_GETS_MIA_ON_ASSIGNMENT,
//   CHANCE_MIA_IS_ALIVE, CHANCE_ALIVE_MIA_IS_FOUND_PER_DAY,
//   CHANCE_ALIVE_MIA_DIES_PER_DAY, CHANCE_ALIVE_MIA_IS_MIA_FOREVER_PER_DAY,
//   CHANCE_DEAD_MIA_IS_FOUND_PER_DAY, CHANCE_DEAD_MIA_IS_MIA_FOREVER_PER_DAY
// and 1.13's MERCS_CAN_DIE_ON_ASSIGNMENT for every death.
//
// The state is the profile's bMercStatus (saved with the profile), so nothing else
// is saved.

#include "types.h"
#include "VRProfileID.h"

// The three states of a missing merc, beside 1.13's values for bMercStatus
// (Tactical/Soldier Profile Type.h, which ends at MERC_FIRED_AS_A_POW, -8). Old
// V:R's numbers.
#define VR_MERC_IS_MIA_AND_ALIVE	-9
#define VR_MERC_IS_MIA_AND_DEAD		-10
#define VR_MERC_IS_MIA_FOREVER		-11

// Missing in action, in any of the three states; and Bubba while he is the invaders'
// jailer in Tixa, whom M.E.R.C. lists as missing from the first day (VRBubba.h). His
// state is the story's, not a bMercStatus: the daily rolls never see it.
BOOLEAN VRMercIsMissing( ProfileID ubProfile );

// The daily rolls, from MercDailyUpdate (Strategic/Strategic Merc Handler.cpp).
// VRMissingDailyStatus: for a merc who is missing, the roll that may find him, kill
// him or lose him for ever; run before the death roll, so that a merc cannot go
// missing and be found on the same day.
// VRMissingDailyRoll: for a merc still working elsewhere after 1.13's death roll,
// the roll for going missing.
void VRMissingDailyStatus( ProfileID ubProfile );
void VRMissingDailyRoll( ProfileID ubProfile );

// Whether an A.I.M. or M.E.R.C. merc who is available today may be sent on a new
// assignment by MercDailyUpdate: not if he is dead or missing. 1.13 sends a merc
// killed on assignment off to a new job the same day (HandleUnhiredMercDeaths sets
// uiDayBecomesAvailable to 0, so the same pass takes him for available).
BOOLEAN VRMercMayTakeNewJob( ProfileID ubProfile );

// One of V:R's three missing-in-action emails, whose text names the merc
// ($MERCNAME$) as 1.13's death email does.
BOOLEAN VRMissingIsEmail( UINT16 usMessageId );

// The face of a missing merc: shaded, with the words over it.
// On an A.I.M. member's page (Laptop/AimMembers.cpp): the face's rectangle.
void VRMissingDrawAimFace( INT32 iX, INT32 iY, INT32 iWidth, INT32 iHeight );
// In A.I.M.'s face index (Laptop/AimFacialIndex.cpp): the face's rectangle and where
// the short word goes.
void VRMissingDrawIndexFace( INT32 iX, INT32 iY, INT32 iWidth, INT32 iHeight, INT32 iTextX, INT32 iTextY, INT32 iTextWidth );
// On a M.E.R.C. member's page (Laptop/mercs Files.cpp): the face's rectangle and how
// far down the words go.
void VRMissingDrawMercFace( INT32 iX, INT32 iY, INT32 iWidth, INT32 iHeight, INT32 iTextOffsetY );

// Death and missing emails with a cause and a place, as in old V:R (ba358ec; Andrzej,
// 13 December 2026: "Deaths are off, but can still be manually enabled, right? So
// emails are still needed."). The line of A.I.M.'s email that says what happened
// (1.13's death email: "... died in action, bravely, while serving on assignment in
// the Philippines."; V:R's missing email, record 1235) is drawn from a table:
// BinaryData\Email_Death_Cause.edt for a death, Email_MIA_Cause.edt for going
// missing, each line with $PLACE$ where a line of Email_Death_MIA_Place.edt goes.
// The tables are counted from their files' sizes. Cause and place are picked when the
// email is sent and kept in its first data as (cause + 1) * 100 + place; an email
// with 0 there (sent with the setting off, or before this was built) shows its own
// line. [Recruitment Settings] RANDOMIZED_DEATH_AND_MIA_EMAILS, old V:R's key, default
// TRUE. The missing email uses the tables whether deaths are on or off; the death
// email exists only with 1.13's MERCS_CAN_DIE_ON_ASSIGNMENT TRUE.
//
// HandleUnhiredMercDeaths (Tactical/Campaign.cpp) and the missing email: the first
// data of the email (0: no cause drawn).
INT32 VRCauseAndPlace( BOOLEAN fDeath );
// ModifyInsuranceEmails (Laptop/email.cpp): a line of an email just read (ubLine
// counts from 0 as the email's records do); the cause line is put in its place.
struct email;
void VRCauseAndPlaceLine( struct email* pMail, UINT8 ubLine, CHAR16* pString );

// The test step "missing ..." (VRTest.h): szLine is what follows the word.
typedef void ( *VRMissingLog )( const char* format, ... );
void VRMissingTest( const char* szLine, VRMissingLog Log );

#endif
