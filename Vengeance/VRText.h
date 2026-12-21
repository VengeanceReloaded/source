#ifndef VR_TEXT_H
#define VR_TEXT_H

// Text that only V:R has. 1.13's text tables (i18n/) are positional, so adding to
// them makes every merge from upstream collide; V:R's own strings live here.
// A language without a translation falls back to English.

#include "types.h"

enum VRTextId
{
	VR_TEXT_DIE_HARD_TITLE,		// start screen: title of the Die Hard setting; also the line shown when such a game starts
	VR_TEXT_DIE_HARD_WARNING,	// start screen: the question asked before a Die Hard game starts

	// names of V:R's quests, for the encyclopedia and the quest debug screen
	VR_TEXT_QUEST_ESCORT_CONMAN,
	VR_TEXT_QUEST_RETURN_BUYER_MONEY,
	VR_TEXT_QUEST_SELL_FAKE_SAMPLE,
	VR_TEXT_QUEST_CALM_DOWN_GORDON,
	VR_TEXT_QUEST_HANKS_NEIGHBOURS,
	VR_TEXT_QUEST_RUNAWAY_BOY,
	VR_TEXT_QUEST_FREE_CHILDREN,

	VR_TEXT_SPARE_MENDAX,		// the question asked when Mendax pleads for his life

	// mine foremen and oil rig managers (VRForemen.h)
	VR_TEXT_FOREMAN,					// a manager's assignment, short
	VR_TEXT_MINING_FOREMAN,				// the job at a mine, and the assignment in full
	VR_TEXT_DRILLING_FOREMAN,			// the job at an oil rig, and the assignment in full
	VR_TEXT_ALREADY_HAS_FOREMAN,		// the job cannot be taken; %s is the town
	VR_TEXT_BACKGROUND_MINE_INCOME,		// a line of a background's help text; %s is the sign, %d the per cent
	VR_TEXT_BACKGROUND_OIL_RIG_INCOME,

	// the help texts of V:R's traits (VRTraits.h); %d is a number, %s the per cent sign
	VR_TEXT_TRAIT_DRIVER_SPEED,
	VR_TEXT_TRAIT_DRIVER_FUEL,
	VR_TEXT_TRAIT_PILOT_FLYBOY,
	VR_TEXT_TRAIT_PILOT_ACE,
	VR_TEXT_TRAIT_PILOT_SAM,
	VR_TEXT_TRAIT_PILOT_ACCIDENT,
	VR_TEXT_TRAIT_PILOT_NOTICE,

	// the helicopter and its pilot (VRPilot.h); %s is the pilot's name, %d a sum
	VR_TEXT_PILOT_PAID,
	VR_TEXT_PILOT_OWED,
	VR_TEXT_HELI_NO_PILOT,
	VR_TEXT_HELI_PILOT_IN_AIR,
	VR_TEXT_HELI_READY,
	VR_TEXT_HELI_NO_PASSENGERS,
	VR_TEXT_PILOT_EXHAUSTED,
	VR_TEXT_PILOT_DRUNK,
	VR_TEXT_PILOT_SLEEP_IN_AIR,
	VR_TEXT_ACCIDENT_ROOF,
	VR_TEXT_ACCIDENT_TREE,
	VR_TEXT_ACCIDENT_DUNE,
	VR_TEXT_ACCIDENT_WATER,
	VR_TEXT_ACCIDENT_PEAK,
	VR_TEXT_ACCIDENT_WIND,
	VR_TEXT_ACCIDENT_SAM,
	VR_TEXT_HELI_TAKEN_OVER,

	VR_TEXT_PRISONERS_SAVED,	// the execution in I10: the sector is won with prisoners alive; %d is how many

	VR_TEXT_SANDBAG_NEEDS_SHOVEL,	// filling a sandbag (VRSandbags.h); %s is the merc
	VR_TEXT_SANDBAG_NO_EARTH,
	VR_TEXT_SANDBAG_FILLED,			// %s is the merc

	VR_TEXT_IMP_PRICE_TITLE,		// start screen: title of the I.M.P. price setting; also in the lines shown when a game starts
	VR_TEXT_IMP_PRICE_CONSTANT,		// its two values
	VR_TEXT_IMP_PRICE_INCREMENTAL,

	VR_TEXT_MILITIA_NO_REACH,			// militia command (VRMilitiaCommand.h); %s is the sector
	VR_TEXT_MILITIA_NO_REACH_ASLEEP,	// %s is the sector
	VR_TEXT_MILITIA_ORDER,				// leader, how many, from, to
	VR_TEXT_MILITIA_ORDER_DELAYED,		// the same, then the hours until they set off
	VR_TEXT_MILITIA_REFUSE,				// sector, leader
	VR_TEXT_MILITIA_REFUSE_AGAIN,		// sector, leader, hours left
	VR_TEXT_MILITIA_TOO_MANY,			// leader, the most he can send
	VR_TEXT_MILITIA_LINE_IN_PERSON,		// under the order table: leader, his leadership
	VR_TEXT_MILITIA_LINE_RADIO,			// leader, his leadership, the radio operator's sector
	VR_TEXT_MILITIA_LINE_HQ,			// leader, his leadership
	VR_TEXT_MILITIA_LINE_LIMITS,		// the most per order, hours until a new order is carried out
	VR_TEXT_MILITIA_LINE_LIMITS_AT_ONCE,	// the most per order
	VR_TEXT_MILITIA_LINE_WAITING,		// group number, hours until it sets off
	VR_TEXT_MILITIA_MENU_NONE,			// the "Militia" assignment menu: how the merc commands the militia (VRMilitiaCommander.h)
	VR_TEXT_MILITIA_MENU_DEFENSIVE,
	VR_TEXT_MILITIA_MENU_BALANCED,
	VR_TEXT_MILITIA_MENU_AGGRESSIVE,
	VR_TEXT_MILITIA_HELP_NONE,			// what the mouse shows over those lines
	VR_TEXT_MILITIA_HELP_DEFENSIVE,
	VR_TEXT_MILITIA_HELP_BALANCED,
	VR_TEXT_MILITIA_HELP_AGGRESSIVE,
	VR_TEXT_MILITIA_NOW_COMMANDS,		// %s is the merc
	VR_TEXT_MILITIA_NO_LONGER_COMMANDS,
	VR_TEXT_MILITIA_CMD_GARRISON,		// the commander's own orders: his name, how many, from, to
	VR_TEXT_MILITIA_CMD_REINFORCE,
	VR_TEXT_MILITIA_CMD_ATTACK,
	VR_TEXT_MILITIA_CMD_PATROL,
	VR_TEXT_MILITIA_CMD_SET_OFF,		// follows one of them: hours until they set off

	VR_TEXT_MISSING_IN_ACTION,			// over the face of a missing merc on the A.I.M. and M.E.R.C. pages (VRMissing.h)
	VR_TEXT_MISSING_IN_ACTION_SHORT,	// the same in A.I.M.'s face index

	VR_TEXT_ASSIST_PROMPT,				// the shotgun wedding of Dick and Babyface (VRRoles.h), where 1.13 asks "Agree to marry %s?"; %s is the merc

	VR_TEXT_MAP_BUTTON_MINES,			// the map screen's mines button: V:R's map shows oil rigs with the mines; | marks the hotkey

	// a vehicle the game has no room for (VRVehicleList.h); %d is the limit
	VR_TEXT_VEHICLE_LIST_FULL,			// message log: the vehicle list is full
	VR_TEXT_VEHICLE_NO_TRAVEL_GROUP,	// message log: no travel group number is free for it
	VR_TEXT_VEHICLE_NO_SQUAD,			// message log: nobody can get in, the vehicle would need a squad and none is free

	// Bubba in Tixa has stood down and offers to work for the player (VRBubba.h)
	VR_TEXT_BUBBA_OFFER,				// the question; %s is his name, %s his daily pay
	VR_TEXT_BUBBA_HIRE,					// its four buttons
	VR_TEXT_BUBBA_LET_GO,
	VR_TEXT_BUBBA_FIGHT,
	VR_TEXT_BUBBA_NOT_NOW,

	VR_TEXT_ENEMY_HELI_CAPTURED,		// the player took the base an enemy helicopter stood at (Strategic/ASD.cpp); %s is the sector

	VR_TEXT_MINE_WORKERS,				// under a mine or oil rig on the strategic map, while they need workers; %d there, %d the most

	// the limit the Arulco War Office's rules put on a town's loyalty (VRCommandOffice.h)
	VR_TEXT_LOYALTY_LIMIT,				// the town's box on the map: the line's name
	VR_TEXT_LOYALTY_AT_LIMIT_EARLY,		// message log: the limit is reached, the office is not open yet; town, limit
	VR_TEXT_LOYALTY_AT_LIMIT,			// the same with the office open

	// unjamming a gun by hand (VRUnjam.h): the item description box's menu entry; %d is the action points
	VR_TEXT_UNJAM,
	VR_TEXT_UNJAM_AP,

	// the load screen: why a saved game cannot be loaded (VROldSave.h)
	VR_TEXT_SAVE_OLD_VR_NOT_YET,		// saved by old V:R (the 2014 build); loading those is not finished yet
	VR_TEXT_SAVE_OLD_VR_UNREADABLE,		// saved by old V:R, but something in it cannot be read
	VR_TEXT_SAVE_PLAIN_113,				// saved by plain 1.13 or another game
	VR_TEXT_SAVE_PORT_VERSION,			// saved by an unreleased test build of the new V:R
	VR_TEXT_SAVE_NEWER,					// saved by a newer V:R than this one

	// message log, after an old V:R campaign is loaded: settings it was begun with that the settings
	// file decides today (VROldSave.cpp)
	VR_TEXT_OLD_SETTINGS_DIFFER,		// %s is the list, e.g. "food off, backgrounds on"
	VR_TEXT_SETTING_NCTH,				// the names in that list
	VR_TEXT_SETTING_INTERRUPTS,
	VR_TEXT_SETTING_BACKGROUNDS,
	VR_TEXT_SETTING_FOOD,
	VR_TEXT_SETTING_INVENTORY_AP,
	VR_TEXT_SETTING_ENEMIES_DROP_ALL,
	VR_TEXT_SETTING_ON,
	VR_TEXT_SETTING_OFF,

	VR_TEXT_COUNT
};

const CHAR16* VRText( VRTextId id );

#endif
