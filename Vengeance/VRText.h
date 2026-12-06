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

	VR_TEXT_COUNT
};

const CHAR16* VRText( VRTextId id );

#endif
