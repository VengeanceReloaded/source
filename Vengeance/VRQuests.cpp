#include "VRQuests.h"
#include "VRStoryNumbers.h"
#include "VRText.h"
#include "Quests.h"
#include "QuestText.h"

// 1.13's QuestDescText holds this many names (i18n/_*Text.cpp, checked there for every language).
#define VR_NUM_QUEST_NAMES_113	30

#define VR_NO_QUEST				255	// NO_QUEST in TacticalAI/NPC.cpp

UINT16 VRQuestMarkerFromFile( UINT8 ubState, UINT8 ubSignature )
{
	return( (UINT16)( ( ubSignature << 8 ) | ubState ) );
}

BOOLEAN VRQuestCondition( UINT16 usMarker, UINT8 ubQuest, BOOLEAN* pfMet )
{
	UINT8 ubState = (UINT8)( usMarker & 0xFF );

	if ( ( usMarker >> 8 ) != VR_QUEST_MARKER || ubState < VR_QUEST_STATE_IN_PROGRESS || ubState > VR_QUEST_STATE_DONE )
		return( FALSE );

	*pfMet = TRUE;
	if ( ubQuest == VR_NO_QUEST )
		return( TRUE );

	switch ( ubState )
	{
		case VR_QUEST_STATE_IN_PROGRESS:	*pfMet = ( gubQuest[ ubQuest ] == QUESTINPROGRESS );	break;
		case VR_QUEST_STATE_NOT_STARTED:	*pfMet = ( gubQuest[ ubQuest ] == QUESTNOTSTARTED );	break;
		case VR_QUEST_STATE_DONE:			*pfMet = ( gubQuest[ ubQuest ] == QUESTDONE );			break;
	}
	return( TRUE );
}

STR16 VRQuestName( UINT32 uiQuest )
{
	static CHAR16 zNone[] = L"";

	switch ( uiQuest )
	{
		case VR_QUEST_ESCORT_CONMAN:		return( (STR16)VRText( VR_TEXT_QUEST_ESCORT_CONMAN ) );
		case VR_QUEST_RETURN_BUYER_MONEY:	return( (STR16)VRText( VR_TEXT_QUEST_RETURN_BUYER_MONEY ) );
		case VR_QUEST_SELL_FAKE_SAMPLE:		return( (STR16)VRText( VR_TEXT_QUEST_SELL_FAKE_SAMPLE ) );
		case VR_QUEST_CALM_DOWN_GORDON:		return( (STR16)VRText( VR_TEXT_QUEST_CALM_DOWN_GORDON ) );
		case VR_QUEST_HANKS_NEIGHBOURS:		return( (STR16)VRText( VR_TEXT_QUEST_HANKS_NEIGHBOURS ) );
		case VR_QUEST_RUNAWAY_BOY:			return( (STR16)VRText( VR_TEXT_QUEST_RUNAWAY_BOY ) );
		case VR_QUEST_FREE_CHILDREN:		return( (STR16)VRText( VR_TEXT_QUEST_FREE_CHILDREN ) );
	}

	if ( uiQuest < VR_NUM_QUEST_NAMES_113 )
		return( QuestDescText[ uiQuest ] );

	return( zNone );
}
