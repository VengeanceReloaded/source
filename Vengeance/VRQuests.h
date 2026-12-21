#ifndef VR_QUESTS_H
#define VR_QUESTS_H

// V:R's quests (130 and up) in NPC scripts, and their names.
// 1.13 packs quest and state into one byte, which stops at quest 55. A record with a marker holds the
// plain quest number and the state apart: byte 28 = state (1 in progress, 2 not started, 3 done),
// byte 29 = 0x56 ('V'); in memory usUnused = (0x56 << 8) | state. Without a marker: 1.13's way.
// Texts are two records per quest in BINARYDATA\quests.edt: quest 130 uses 260 and 261.

#include "types.h"

#define VR_QUEST_MARKER		0x56

enum VRQuestState
{
	VR_QUEST_STATE_IN_PROGRESS = 1,
	VR_QUEST_STATE_NOT_STARTED = 2,
	VR_QUEST_STATE_DONE = 3
};

// The marker for NPCQuoteInfo::usUnused, from bytes 28 and 29 of a script record.
UINT16 VRQuestMarkerFromFile( UINT8 ubState, UINT8 ubSignature );

// FALSE: no marker, 1.13's encoding. TRUE: *pfMet says if the quest is in the required state.
BOOLEAN VRQuestCondition( UINT16 usMarker, UINT8 ubQuest, BOOLEAN* pfMet );

// Never NULL; 1.13 reads past its table of 30.
STR16 VRQuestName( UINT32 uiQuest );

#endif
