#ifndef VR_MILITIA_COMMANDER_H
#define VR_MILITIA_COMMANDER_H

// The militia commander: a merc who gives the militia orders without the player, under the rules
// of VRMilitiaCommand.h. He sees only what the player's map shows, and moves only militia that
// stand in a sector: a group on the march and a sector with a battle are left alone.
//
// He looks every 3 + (100 - leadership) / 10 hours, with leadership / 20 groups out at once (at
// least one), and in this order: garrison, reinforce, attack, patrol.
//
// attacks at   goes out to attack            keeps    pickets
// defensive      2 to 1    only in a town we hold part of    100 %   none
// balanced       3 to 2    1 sector from what we hold         75 %   road sectors next to it
// aggressive     1 to 1    3 sectors                          50 %   all sectors next to it, roads one further

#include "types.h"
#include "VRProfileID.h"
#include "FileMan.h"
#include "mousesystem.h"
#include "VRMilitiaCommand.h"

class SOLDIERTYPE;

enum VRMilitiaStance : UINT8
{
	VR_MILITIA_STANCE_NONE = 0,		// only passes on the player's orders
	VR_MILITIA_STANCE_DEFENSIVE,
	VR_MILITIA_STANCE_BALANCED,
	VR_MILITIA_STANCE_AGGRESSIVE,

	VR_MILITIA_STANCES
};

// one line per stance
#define VR_MILITIA_MENU_LINES	VR_MILITIA_STANCES

UINT8 VRMilitiaStanceOf( ProfileID usProfile );
void VRSetMilitiaStance( ProfileID usProfile, UINT8 ubStance );

// for DisplayMilitiaMenu
void VRMilitiaMenuAddLines( void );

// marks the merc's stance
void VRMilitiaMenuShade( INT32 hBox, SOLDIERTYPE* pSoldier );

// iCount: index of the first line; returns the next free one. A click reaches the menu's own
// callback with iFirstValue + stance as the region's second value.
INT32 VRMilitiaMenuRegions( MOUSE_REGION* pRegions, INT32 iCount, INT32 iLeft, INT32 iTop, INT32 iWidth, INT32 iLineHeight,
	INT32 iFirstValue, MOUSE_CALLBACK MoveCallback, MOUSE_CALLBACK ClickCallback );

void VRMilitiaMenuClicked( SOLDIERTYPE* pSoldier, INT32 iStance, INT32 iReason );

void VRMilitiaCommandersHourly( void );

void VRMilitiaNewGame( void );

// Test steps "militia stance|look|view|hold|error|commanders|march ..."; FALSE if none of them
BOOLEAN VRMilitiaCommanderTest( const char* szLine, VRMilitiaLog Log );

BOOLEAN VRSaveMilitiaCommanders( HWFILE hFile );
BOOLEAN VRLoadMilitiaCommanders( CHAR8** ppBuffer );

#endif
