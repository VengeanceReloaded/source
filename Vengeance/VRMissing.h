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

// Missing in action, in any of the three states.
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

// The test step "missing ..." (VRTest.h): szLine is what follows the word.
typedef void ( *VRMissingLog )( const char* format, ... );
void VRMissingTest( const char* szLine, VRMissingLog Log );

#endif
