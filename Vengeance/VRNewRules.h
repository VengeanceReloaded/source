#ifndef VR_NEW_RULES_H
#define VR_NEW_RULES_H

// Two rules of 1.13 that are on by default in V:R and off in 1.13 (Andrzej, 19 December
// 2026: "Let's turn the three, except raids."): mines and oil rigs need workers
// (MINE_REQUIRES_WORKERS), and militia are trained from volunteers only
// (MILITIA_VOLUNTEER_POOL). 1.13 explains them on its options screen and nowhere else, so
// The Agency writes an email about each, once and only while the rule is on:
//   - workers: within an hour after the first sector with a mine or an oil rig is the
//     player's;
//   - volunteers: within an hour after the player could train militia for the first time
//     (a town sector of his whose people trust him enough), so that he has read it when
//     he tries.
// The texts are records of BinaryData\Email.edt (VRStoryNumbers.h); docs/new-rules-emails.md
// has them to read. The numbers behind both rules are per sector, in SectorNames.xml.

#include "types.h"

// from V:R's hourly update
void VRNewRulesHourly( void );

#endif
