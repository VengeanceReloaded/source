#ifndef VR_MILITIA_COMMANDER_H
#define VR_MILITIA_COMMANDER_H

// The militia commander: a merc who gives the militia orders without the player.
//
// Any merc can be told to command the militia, in one of three behaviours; the
// setting stays with him whatever his job. Where he is decides what he commands:
// with a squad, the militia he reaches in person or by his squad's radio; on the
// headquarters job, the militia of the whole map. Told to command nothing ("none")
// he still passes on the player's orders, which on the headquarters job is 1.13's
// job as it was ("orders only"). The orders themselves, and what his leadership
// does to them, are in VRMilitiaCommand.h. The design, with Andrzej's decisions of
// 7 December 2026, is in docs/decisions.md.
//
// The setting is made in 1.13's "Militia" assignment menu (Strategic/Assignments.cpp),
// which gets four lines above "Cancel"; the one that holds is marked.
//
// Who decides for the militia of a sector: of the commanders who are awake and
// reach them, the one with the highest leadership; of equals the closer one. A
// commander who sleeps decides nothing, and the militia he alone reaches wait.
//
// A commander looks at the map every 3 + ( 100 - leadership ) / 10 hours, on the
// hour. He has leadership / 20 groups on the move at once, at least one. Every
// order of his is his own as a leader (VRMilitiaCommand.h): no more militia than
// his leadership sends with one order, the delay of his leadership and reach, and
// the militia may refuse him. He gives orders only to militia who stand in their
// sector; a group on the march is left alone, whoever sent it, and an order the
// player gives a group of his makes it the player's. He leaves alone every sector
// where a battle is on or about to be, never trains and never spends money.
//
// What he knows of the enemy is what the player's map shows (1.13's
// WhatPlayerKnowsAboutEnemiesInSector). He takes a force for its true number off
// by up to ( 100 - leadership ) / 2 per cent either way, and by 25 points more
// where the map shows no count; the error is drawn once for every force he weighs.
//
// A sector is held if it is not in enemy hands and militia may be trained there:
// the sectors of the towns that allow it, and the SAM sites. His behaviour keeps a
// share of a full garrison in every sector we hold; what stands there beyond it is
// spare, and so are militia outside the towns, but for his pickets.
//
// What he does at a look, first things first, as long as he has groups left:
//   - Garrison. A held sector with less than his behaviour keeps there is topped
//     up from spare militia within three sectors. After that, inside a town, a
//     sector with less than half the town's share (its militia by its held
//     sectors) is brought up to it from the town's fullest sector, spare or not.
//   - Reinforce. A sector of ours that enemies are marching on, where the map
//     shows where they go, gets militia until it has what his behaviour would
//     attack that many with (no more than a sector holds): from the other sectors
//     of the town, which give up to half of theirs, and from spare militia within
//     three sectors, if the game reckons they are there before the enemy.
//   - Attack. Enemies the map shows, groups and garrisons alike, are attacked
//     from the nearest sector within three whose spare militia outnumber what he
//     takes them for by his behaviour's odds. If one order cannot send the force
//     it goes as several groups, which the militia judge as one. Nobody is sent
//     where militia are on their way already.
//   - Patrol. A picket of two in every sector his behaviour watches, from spare
//     militia within three sectors.
//
//                  attacks at   goes out to attack            keeps    pickets
//   defensive      2 to 1       only inside a town we hold    100 %    none
//                               a part of
//   balanced       3 to 2       1 sector from what we hold    75 %     road sectors next to what we hold
//   aggressive     1 to 1       3 sectors                     50 %     every sector next to what we hold,
//                                                                      road sectors one further out
//
// The way of a group he sends goes round every sector where the map shows
// enemies, but for the sector he sends it to attack; if there is no such way from
// one sector he tries the next nearest that has the militia. He sends nobody to
// garrison, reinforce or picket a sector where the map shows enemies.
//
// Every order of his leaves a line in the message log that says what it is for.

#include "types.h"
#include "VRProfileID.h"
#include "FileMan.h"
#include "mousesystem.h"
#include "VRMilitiaCommand.h"

class SOLDIERTYPE;

enum VRMilitiaStance : UINT8
{
	VR_MILITIA_STANCE_NONE = 0,		// decides nothing
	VR_MILITIA_STANCE_DEFENSIVE,
	VR_MILITIA_STANCE_BALANCED,
	VR_MILITIA_STANCE_AGGRESSIVE,

	VR_MILITIA_STANCES
};

// The lines the "Militia" assignment menu gets: one for each stance.
#define VR_MILITIA_MENU_LINES	VR_MILITIA_STANCES

UINT8 VRMilitiaStanceOf( ProfileID usProfile );
void VRSetMilitiaStance( ProfileID usProfile, UINT8 ubStance );

// DisplayMilitiaMenu: adds the lines to the box that is being filled.
void VRMilitiaMenuAddLines( void );

// HandleShadingOfLinesForMilitiaMenu: marks the stance the merc has.
void VRMilitiaMenuShade( INT32 hBox, SOLDIERTYPE* pSoldier );

// CreateDestroyMouseRegionForMilitiaMenu: makes the regions of the lines, as the
// menu makes its own. iCount is the line the first one is on; the next free line
// comes back. A click arrives at the menu's own callback with iFirstValue plus the
// stance as the region's second value.
INT32 VRMilitiaMenuRegions( MOUSE_REGION* pRegions, INT32 iCount, INT32 iLeft, INT32 iTop, INT32 iWidth, INT32 iLineHeight,
	INT32 iFirstValue, MOUSE_CALLBACK MoveCallback, MOUSE_CALLBACK ClickCallback );

// MilitiaMenuBtnCallback: one of the lines was clicked.
void VRMilitiaMenuClicked( SOLDIERTYPE* pSoldier, INT32 iStance, INT32 iReason );

// Once an hour (VRHourlyUpdate, VRStory.cpp): the commanders whose hour has come
// look at the map and give their orders.
void VRMilitiaCommandersHourly( void );

// InitNewGame (Strategic/Game Init.cpp): nobody commands yet.
void VRMilitiaNewGame( void );

// The test steps "militia stance|look|view|hold|error|commanders|march ..."
// (VRTest.h). FALSE if the line is none of them.
BOOLEAN VRMilitiaCommanderTest( const char* szLine, VRMilitiaLog Log );

// V:R's block in the save game (VRSaveGame.h): who commands, and how.
BOOLEAN VRSaveMilitiaCommanders( HWFILE hFile );
BOOLEAN VRLoadMilitiaCommanders( CHAR8** ppBuffer );

#endif
