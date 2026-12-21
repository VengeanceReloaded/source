#ifndef VR_TEXT_H
#define VR_TEXT_H

// V:R's own texts, kept out of 1.13's positional tables (i18n/) so that upstream merges do not
// collide. No translation: English.

#include "types.h"

enum VRTextId
{
	VR_TEXT_DIE_HARD_TITLE,		// start screen, and when such a game starts
	VR_TEXT_DIE_HARD_WARNING,

	// quest names
	VR_TEXT_QUEST_ESCORT_CONMAN,
	VR_TEXT_QUEST_RETURN_BUYER_MONEY,
	VR_TEXT_QUEST_SELL_FAKE_SAMPLE,
	VR_TEXT_QUEST_CALM_DOWN_GORDON,
	VR_TEXT_QUEST_HANKS_NEIGHBOURS,
	VR_TEXT_QUEST_RUNAWAY_BOY,
	VR_TEXT_QUEST_FREE_CHILDREN,

	VR_TEXT_SPARE_MENDAX,

	// foremen and managers (VRForemen.h)
	VR_TEXT_FOREMAN,					// assignment, short
	VR_TEXT_MINING_FOREMAN,				// mine; job and full assignment
	VR_TEXT_DRILLING_FOREMAN,			// oil rig; job and full assignment
	VR_TEXT_ALREADY_HAS_FOREMAN,		// %s town
	VR_TEXT_BACKGROUND_MINE_INCOME,		// %s sign, %d per cent
	VR_TEXT_BACKGROUND_OIL_RIG_INCOME,

	// trait help (VRTraits.h); %d number, %s per cent sign
	VR_TEXT_TRAIT_DRIVER_SPEED,
	VR_TEXT_TRAIT_DRIVER_FUEL,
	VR_TEXT_TRAIT_PILOT_FLYBOY,
	VR_TEXT_TRAIT_PILOT_ACE,
	VR_TEXT_TRAIT_PILOT_SAM,
	VR_TEXT_TRAIT_PILOT_ACCIDENT,
	VR_TEXT_TRAIT_PILOT_NOTICE,

	// helicopter and pilot (VRPilot.h); %s pilot, %d sum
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

	VR_TEXT_PRISONERS_SAVED,	// I10 execution; %d prisoners alive

	VR_TEXT_SANDBAG_NEEDS_SHOVEL,	// VRSandbags.h; %s merc
	VR_TEXT_SANDBAG_NO_EARTH,
	VR_TEXT_SANDBAG_FILLED,			// %s merc

	VR_TEXT_IMP_PRICE_TITLE,		// start screen, and when a game starts
	VR_TEXT_IMP_PRICE_CONSTANT,
	VR_TEXT_IMP_PRICE_INCREMENTAL,

	VR_TEXT_MILITIA_NO_REACH,			// VRMilitiaCommand.h; %s sector
	VR_TEXT_MILITIA_NO_REACH_ASLEEP,	// %s sector
	VR_TEXT_MILITIA_ORDER,				// leader, how many, from, to
	VR_TEXT_MILITIA_ORDER_DELAYED,		// the same, then hours until they leave
	VR_TEXT_MILITIA_REFUSE,				// sector, leader
	VR_TEXT_MILITIA_REFUSE_AGAIN,		// sector, leader, hours left
	VR_TEXT_MILITIA_TOO_MANY,			// leader, maximum
	VR_TEXT_MILITIA_LINE_IN_PERSON,		// under the order table: leader, leadership
	VR_TEXT_MILITIA_LINE_RADIO,			// leader, leadership, radio operator's sector
	VR_TEXT_MILITIA_LINE_HQ,			// leader, leadership
	VR_TEXT_MILITIA_LINE_LIMITS,		// most per order, hours of delay
	VR_TEXT_MILITIA_LINE_LIMITS_AT_ONCE,	// most per order
	VR_TEXT_MILITIA_LINE_WAITING,		// group, hours until it leaves
	VR_TEXT_MILITIA_MENU_NONE,			// "Militia" assignment menu (VRMilitiaCommander.h)
	VR_TEXT_MILITIA_MENU_DEFENSIVE,
	VR_TEXT_MILITIA_MENU_BALANCED,
	VR_TEXT_MILITIA_MENU_AGGRESSIVE,
	VR_TEXT_MILITIA_HELP_NONE,			// mouse help for those lines
	VR_TEXT_MILITIA_HELP_DEFENSIVE,
	VR_TEXT_MILITIA_HELP_BALANCED,
	VR_TEXT_MILITIA_HELP_AGGRESSIVE,
	VR_TEXT_MILITIA_NOW_COMMANDS,		// %s merc
	VR_TEXT_MILITIA_NO_LONGER_COMMANDS,
	VR_TEXT_MILITIA_CMD_GARRISON,		// commander's own orders: name, how many, from, to
	VR_TEXT_MILITIA_CMD_REINFORCE,
	VR_TEXT_MILITIA_CMD_ATTACK,
	VR_TEXT_MILITIA_CMD_PATROL,
	VR_TEXT_MILITIA_CMD_SET_OFF,		// follows one of them: hours

	VR_TEXT_MISSING_IN_ACTION,			// over the face, A.I.M. and M.E.R.C. (VRMissing.h)
	VR_TEXT_MISSING_IN_ACTION_SHORT,	// A.I.M.'s face index

	VR_TEXT_ASSIST_PROMPT,				// Dick and Babyface's wedding (VRRoles.h), for 1.13's "Agree to marry %s?"

	VR_TEXT_MAP_BUTTON_MINES,			// | marks the hotkey

	// message log: no room for a vehicle (VRVehicleList.h); %d limit
	VR_TEXT_VEHICLE_LIST_FULL,
	VR_TEXT_VEHICLE_NO_TRAVEL_GROUP,
	VR_TEXT_VEHICLE_NO_SQUAD,

	// Bubba's offer in Tixa (VRBubba.h)
	VR_TEXT_BUBBA_OFFER,				// his name, daily pay
	VR_TEXT_BUBBA_HIRE,					// the four buttons
	VR_TEXT_BUBBA_LET_GO,
	VR_TEXT_BUBBA_FIGHT,
	VR_TEXT_BUBBA_NOT_NOW,

	VR_TEXT_ENEMY_HELI_CAPTURED,		// player took its base (Strategic/ASD.cpp); %s sector

	VR_TEXT_MINE_WORKERS,				// strategic map; workers there, most

	// town loyalty limit of the War Office (VRCommandOffice.h)
	VR_TEXT_LOYALTY_LIMIT,				// town box on the map
	VR_TEXT_LOYALTY_AT_LIMIT_EARLY,		// message log, office not open yet; town, limit
	VR_TEXT_LOYALTY_AT_LIMIT,			// the same, office open

	// item description box menu (VRUnjam.h); %d action points
	VR_TEXT_UNJAM,
	VR_TEXT_UNJAM_AP,

	// load screen: why a save cannot be loaded (VROldSave.h)
	VR_TEXT_SAVE_OLD_VR_NOT_YET,		// the 2014 build
	VR_TEXT_SAVE_OLD_VR_UNREADABLE,
	VR_TEXT_SAVE_PLAIN_113,				// or another game
	VR_TEXT_SAVE_PORT_VERSION,
	VR_TEXT_SAVE_NEWER,

	// after loading an old V:R campaign: its settings that the settings file now overrides
	VR_TEXT_OLD_SETTINGS_DIFFER,		// %s list, e.g. "food off, backgrounds on"
	VR_TEXT_SETTING_NCTH,				// names in that list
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
