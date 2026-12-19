#ifndef VR_NEW_RULES_H
#define VR_NEW_RULES_H

// Three features of 1.13 that are on by default in V:R and off in 1.13 (Andrzej, 19 December
// 2026: "Let's turn the three, except raids.", and to factories "Both on"): mines and oil
// rigs need workers (MINE_REQUIRES_WORKERS), militia are trained from volunteers only
// (MILITIA_VOLUNTEER_POOL), and factories can make things (FACTORIES). 1.13 explains them on
// its options screen or nowhere, so The Agency writes an email about each, once and only
// while the feature is on:
//   - workers: within an hour after the first sector with a mine or an oil rig is the
//     player's;
//   - volunteers: within an hour after the player could train militia for the first time
//     (a town sector of his whose people trust him enough), so that he has read it when
//     he tries;
//   - factories: within an hour after the first sector with a production line is the
//     player's. The laptop has the bookmark "Factories" from the start, unexplained.
// The texts are records of BinaryData\Email.edt (VRStoryNumbers.h); docs/new-rules-emails.md
// has them to read. The numbers behind the first two are per sector, in SectorNames.xml.

#include "types.h"

// from V:R's hourly update
void VRNewRulesHourly( void );

#endif
