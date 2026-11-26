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

	VR_TEXT_COUNT
};

const CHAR16* VRText( VRTextId id );

#endif
