#ifndef VR_QUESTS_H
#define VR_QUESTS_H

// V:R's quests in NPC scripts, and their names.
//
// A script record can require a quest to be in a certain state. 1.13 packs quest and
// state into one byte: q means "quest q is in progress", 100 + q "not started",
// 200 + q "done". That stops at quest 55, and V:R's quests are numbered 130 and up
// (VRStoryNumbers.h).
//
// A record can therefore carry a marker that says "the quest byte is the plain quest
// number", with the state written separately:
//
//   in a script file (32-byte record):  byte 28 = state, byte 29 = 0x56 ('V')
//   in memory and in a save (NPCQuoteInfo::usUnused):  (0x56 << 8) | state
//
//   state 1 = the quest must be in progress, 2 = not started, 3 = done
//
// Bytes 28 to 31 of a record are unused and zero in every script of 1.13 and of the
// old V:R executable, and so is usUnused. A record without the marker is read the
// 1.13 way, so vanilla scripts work unchanged. The quest a record starts or ends
// (ubStartQuest, ubEndQuest) was always a plain number and needs no marker.
//
// Quest names: 1.13 has a table of 30 (QuestDescText) and reads past its end for any
// quest beyond that. VRQuestName() gives V:R's names for V:R's quests, 1.13's for
// the first 30, and an empty string for the rest.
//
// The quest texts ("quest started", "quest ended") are two records per quest in
// BINARYDATA\quests.edt, by position: V:R's quest 130 uses records 260 and 261.

#include "types.h"

#define VR_QUEST_MARKER		0x56

enum VRQuestState
{
	VR_QUEST_STATE_IN_PROGRESS = 1,
	VR_QUEST_STATE_NOT_STARTED = 2,
	VR_QUEST_STATE_DONE = 3
};

// The marker as kept in NPCQuoteInfo::usUnused, from the two bytes of a script file record.
UINT16 VRQuestMarkerFromFile( UINT8 ubState, UINT8 ubSignature );

// FALSE if the record has no valid marker: its quest byte is then in 1.13's encoding.
// TRUE if it has one; *pfMet then says whether the quest is in the required state
// (always TRUE for a record that names no quest).
BOOLEAN VRQuestCondition( UINT16 usMarker, UINT8 ubQuest, BOOLEAN* pfMet );

// Name of a quest for the encyclopedia and the quest debug screen. Never NULL.
STR16 VRQuestName( UINT32 uiQuest );

#endif
