#include "VRConman.h"
#include "VRProfiles.h"
#include "VRStoryNumbers.h"
#include "VRCivGroups.h"
#include "VRCivSides.h"
#include "VRGameOptions.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Soldier macros.h"
#include "Overhead.h"
#include "Quests.h"
#include "NPC.h"
#include "interface Dialogue.h"
#include "Dialogue Control.h"
#include "Handle Items.h"
#include "Items.h"
#include "ai.h"
#include "worldman.h"
#include "Isometric Utils.h"
#include "LOS.h"
#include "strategicmap.h"
#include "Campaign Types.h"
#include "Game Clock.h"
#include "email.h"
#include "Random.h"
#include "Text.h"
#include "message.h"
#include "Font Control.h"

// TacticalAI/NPC.cpp; not in a header there
UINT8 NPCConsiderQuote( ProfileID ubNPC, ProfileID ubMerc, UINT8 ubApproach, UINT8 ubQuoteNum, UINT8 ubTalkDesire, NPCQuoteInfo* pNPCQuoteInfoArray );
BOOLEAN EnsureQuoteFileLoaded( ProfileID ubNPC );
extern NPCQuoteInfo* gpNPCQuoteInfoArray[NUM_PROFILES];

// Records of NPCData 702.npc to 705.npc triggered by number; they must move with the scripts.
enum
{
	DWIGHT_RECORD_WARNS_OF_TROUBLE	= 6,
	DWIGHT_RECORD_COVER_BLOWN		= 12,	// "You idiot!", recognised without Dragon there to speak
	RAJEEV_RECORD_WANTS_ALL_OF_IT	= 12,	// refuses a wrong sum
	RAJEEV_RECORD_PAID_BACK			= 13,
	STANLEY_RECORD_FIRST_LOUDHAILER	= 8,
	DRAGON_RECORD_WANTED_THE_SAMPLE	= 6,	// recognises Dwight after asking the player for the sample
	DRAGON_RECORD_SEES_DWIGHT		= 8,	// recognises Dwight without having spoken to the player
};

// Quotes 47 and 48 are vanilla's "not a smart idea" lines, before and after; 1.13 names them for refusing food.
#define QUOTE_NOT_SMART_BEFORE	QUOTE_REFUSE_TO_EATFOOD
#define QUOTE_NOT_SMART_AFTER	QUOTE_REFUSE_TO_SMOKE

#define SAMPLE_ROOM_IN_FARM		1		// Rajeev's barn in G7

#define MONEY_RAJEEV_PAYS_DWIGHT		20000
#define MONEY_DWIGHT_PAYS_PLAYER		10000
#define MONEY_DWIGHT_RETURNS_FIRST		9000
#define MONEY_DWIGHT_RETURNS_REST		575
#define MONEY_RAJEEV_WANTS_BACK			20000
#define MONEY_CIA_PAYS_PLAYER			9300
#define MONEY_TRACONA_PAYS_PLAYER		10000

// --- helpers ---

static BOOLEAN IsHere( const SOLDIERTYPE* pSoldier )
{
	return( pSoldier != NULL && pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife > 0 );
}

static SOLDIERTYPE* NearestPlayerMerc( SOLDIERTYPE* pFrom )
{
	INT32 sNearestPC = ClosestPC( pFrom, NULL );
	if ( TileIsOutOfBounds( sNearestPC ) )
		return( NULL );

	SoldierID id = WhoIsThere2( sNearestPC, 0 );
	if ( id == NOBODY )
		return( NULL );

	return( id );
}

// Straight into the pockets, or at his feet if they are full: 1.13's hand-over needs a free tile beside the
// merc, and in a squad the thing would be lost.
static void PutIntoPockets( SOLDIERTYPE* pMerc, OBJECTTYPE* pObject )
{
	UINT16 usItem = pObject->usItem;

	if ( AutoPlaceObject( pMerc, pObject, TRUE ) )
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, TacticalStr[ ITEM_HAS_BEEN_GIVEN_TO_STR ], ShortItemNames[ usItem ], pMerc->GetName() );
	else
	{
		AddItemToPool( pMerc->sGridNo, pObject, 1, pMerc->pathing.bLevel, 0, -1 );
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, TacticalStr[ ITEM_HAS_BEEN_PLACED_ON_GROUND_STR ], ShortItemNames[ usItem ] );
	}
}

static void PayNearestMerc( ProfileID ubPayer, UINT32 uiAmount )
{
	SOLDIERTYPE* pPayer = FindSoldierByProfileID( ubPayer, FALSE );
	SOLDIERTYPE* pMerc = pPayer ? NearestPlayerMerc( pPayer ) : NULL;
	if ( !pMerc )
		return;

	OBJECTTYPE money;
	CreateMoney( uiAmount, &money );
	PutIntoPockets( pMerc, &money );
}

// He pays in full even if he has less: the story's sums are fixed.
static void DwightPaysNearestMerc( UINT32 uiAmount )
{
	UINT32 uiHas = gMercProfiles[ VR_DWIGHT ].uiMoney;

	SetMoneyInSoldierProfile( VR_DWIGHT, ( uiHas > uiAmount ) ? uiHas - uiAmount : 0 );
	PayNearestMerc( VR_DWIGHT, uiAmount );
}

static BOOLEAN IsDead( ProfileID ubProfile )
{
	return( gMercProfiles[ ubProfile ].bMercStatus == MERC_IS_DEAD );
}

// Every merc of the squad near the spot who can see it.
static void SayQuoteFromEveryNearbyMerc( INT32 sGridNo, INT8 bDistance, UINT16 usQuoteNum )
{
	for ( SoldierID id = gTacticalStatus.Team[ gbPlayerNum ].bFirstID; id <= gTacticalStatus.Team[ gbPlayerNum ].bLastID; ++id )
	{
		SOLDIERTYPE* pMerc = id;
		if ( OK_INSECTOR_MERC( pMerc ) && PythSpacesAway( sGridNo, pMerc->sGridNo ) < bDistance && !AM_AN_EPC( pMerc ) &&
			 !( pMerc->flags.uiStatusFlags & SOLDIER_GASSED ) && !AM_A_ROBOT( pMerc ) && !pMerc->flags.fMercAsleep &&
			 SoldierTo3DLocationLineOfSightTest( pMerc, sGridNo, 0, 0, TRUE ) )
		{
			TacticalCharacterDialogue( pMerc, usQuoteNum );
		}
	}
}

// Plays the first of a row of "triggered" records whose conditions hold: one line per call.
static void TriggerFirstFittingRecord( ProfileID ubNPC, UINT8 ubFirstRecord )
{
	if ( !EnsureQuoteFileLoaded( ubNPC ) || gpNPCQuoteInfoArray[ ubNPC ] == NULL )
		return;

	for ( UINT32 uiRecord = ubFirstRecord; uiRecord < NUM_NPC_QUOTE_RECORDS; ++uiRecord )
	{
		if ( gpNPCQuoteInfoArray[ ubNPC ][ uiRecord ].ubApproachRequired != TRIGGER_NPC )
			return;

		if ( NPCConsiderQuote( ubNPC, 0, TRIGGER_NPC, (UINT8)uiRecord, 0, gpNPCQuoteInfoArray[ ubNPC ] ) )
		{
			NPCTriggerNPC( ubNPC, (UINT8)uiRecord, TRIGGER_NPC, TRUE );
			return;
		}
	}
}

static void BuyerPaysForSample( ProfileID ubBuyer, UINT32 uiAmount, UINT8 ubOperatives, UINT8 ubLeaderGroup, UINT16 usFactSold )
{
	DeleteTalkingMenu();
	PayNearestMerc( ubBuyer, uiAmount );

	VRMakeCivGroupFriendly( ubOperatives );
	VRMakeCivGroupFriendly( ubLeaderGroup );

	// a fake whoever sells it; the buyer will find out
	SetFactTrue( usFactSold );

	// the script ends the escort quest, not the one for the sample Rajeev gave back
	if ( gubQuest[ VR_QUEST_SELL_FAKE_SAMPLE ] == QUESTINPROGRESS )
		EndQuest( VR_QUEST_SELL_FAKE_SAMPLE, gWorldSectorX, gWorldSectorY );
}

// --- facts worked out on demand ---

void VRConmanUpdateComputedFact( UINT16 usFact )
{
	switch ( usFact )
	{
		case VR_FACT_CONMAN_ESCORTED:
			gubFact[ usFact ] = CheckNPCIsEPC( VR_DWIGHT );
			break;

		case VR_FACT_CONMAN_ESCORTED_TO_BUYER:
			gubFact[ usFact ] = ( CheckNPCIsEPC( VR_DWIGHT ) && NPCInRoom( VR_DWIGHT, SAMPLE_ROOM_IN_FARM ) && NPCInRoom( VR_RAJEEV, SAMPLE_ROOM_IN_FARM ) );
			break;

		case VR_FACT_CONMAN_DEAD:
			gubFact[ usFact ] = IsDead( VR_DWIGHT );
			break;
	}
}

// --- actions of the NPC scripts ---

BOOLEAN VRConmanDoAction( ProfileID ubTargetNPC, UINT16 usActionCode )
{
	switch ( usActionCode )
	{
		case VR_NPC_ACTION_PLAY_QUOTE_47:
		case VR_NPC_ACTION_PLAY_QUOTE_48:
		{
			SOLDIERTYPE* pDwight = FindSoldierByProfileID( VR_DWIGHT, FALSE );
			if ( pDwight )
				SayQuoteFromEveryNearbyMerc( pDwight->sGridNo, 10, ( usActionCode == VR_NPC_ACTION_PLAY_QUOTE_47 ) ? QUOTE_NOT_SMART_BEFORE : QUOTE_NOT_SMART_AFTER );
			return( TRUE );
		}

		case VR_NPC_ACTION_DWIGHT_GIVES_SAMPLE_TO_RAJIV:
		{
			DeleteTalkingMenu();

			SOLDIERTYPE* pDwight = FindSoldierByProfileID( VR_DWIGHT, FALSE );
			SOLDIERTYPE* pRajeev = FindSoldierByProfileID( VR_RAJEEV, FALSE );
			if ( !pDwight || !pRajeev )
				return( TRUE );

			INT8 bSlot = FindObj( pDwight, VR_ITEM_SAMPLE );
			if ( bSlot == NO_SLOT )
			{
				// lost on the way: the story needs him to have one
				bSlot = FindObj( pDwight, NOTHING );
				if ( bSlot == NO_SLOT )
					return( TRUE );
				CreateItem( VR_ITEM_SAMPLE, 100, &( pDwight->inv[ bSlot ] ) );
			}
			SoldierGiveItem( pDwight, pRajeev, &( pDwight->inv[ bSlot ] ), bSlot );
			return( TRUE );
		}

		case VR_NPC_ACTION_RAJIV_GIVES_MONEY_TO_DWIGHT:
			DeleteTalkingMenu();
			// Straight into his pocket: handed over, it is a gift he refuses.
			SetMoneyInSoldierProfile( VR_DWIGHT, gMercProfiles[ VR_DWIGHT ].uiMoney + MONEY_RAJEEV_PAYS_DWIGHT );
			ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, TacticalStr[ ITEM_HAS_BEEN_GIVEN_TO_STR ], ShortItemNames[ MONEY ], gMercProfiles[ VR_DWIGHT ].zNickname );
			// in 1.13 the giver keeps the item; there is only one sample
			RemoveObjectFromSoldierProfile( VR_DWIGHT, VR_ITEM_SAMPLE );
			// old V:R never set this, so Rajeev never found out
			SetFactTrue( VR_FACT_CONMAN_SAMPLE_SOLD_TO_BUYER );
			return( TRUE );

		case VR_NPC_ACTION_DWIGHT_GIVES_FIRST_HALF_TO_PLAYER:
			DeleteTalkingMenu();
			DwightPaysNearestMerc( MONEY_DWIGHT_PAYS_PLAYER );
			return( TRUE );

		case VR_NPC_ACTION_DWIGHT_GIVES_MOST_OF_SECOND_HALF_TO_PLAYER:
			DeleteTalkingMenu();
			DwightPaysNearestMerc( MONEY_DWIGHT_RETURNS_FIRST );
			return( TRUE );

		case VR_NPC_ACTION_DWIGHT_GIVES_BACK_REST_OF_MONEY:
			DeleteTalkingMenu();
			// beaten: everything he has, which is more if nobody threatened him first
			DwightPaysNearestMerc( __max( gMercProfiles[ VR_DWIGHT ].uiMoney, MONEY_DWIGHT_RETURNS_REST ) );
			return( TRUE );

		case VR_NPC_ACTION_CIA_BUYER_TO_PLAYER:
			BuyerPaysForSample( ubTargetNPC, MONEY_CIA_PAYS_PLAYER, VR_CIA_OPERATIVES_GROUP, VR_CIA_STANLEY_GROUP, VR_FACT_FAKE_SAMPLE_SOLD_TO_CIA );
			return( TRUE );

		case VR_NPC_ACTION_TRACONIAN_BUYER_TO_PLAYER:
			BuyerPaysForSample( ubTargetNPC, MONEY_TRACONA_PAYS_PLAYER, VR_TRACONA_OPERATIVES_GROUP, VR_TRACONA_DRAGON_GROUP, VR_FACT_FAKE_SAMPLE_SOLD_TO_TRACONA );
			return( TRUE );
	}

	return( FALSE );
}

BOOLEAN VRConmanConsiderMoney( ProfileID ubNPC, UINT32 uiMoneyAmount, UINT8 ubRecordFound, UINT8* pubQuoteNum )
{
	if ( ubNPC != VR_RAJEEV || ubRecordFound != RAJEEV_RECORD_WANTS_ALL_OF_IT )
		return( FALSE );

	*pubQuoteNum = ( uiMoneyAmount >= MONEY_RAJEEV_WANTS_BACK ) ? RAJEEV_RECORD_PAID_BACK : RAJEEV_RECORD_WANTS_ALL_OF_IT;
	return( TRUE );
}

BOOLEAN VRConmanHandsOverItem( ProfileID ubNPC, OBJECTTYPE* pObject )
{
	if ( ubNPC != VR_RAJEEV || pObject->usItem != VR_ITEM_SAMPLE )
		return( FALSE );

	SOLDIERTYPE* pRajeev = FindSoldierByProfileID( VR_RAJEEV, FALSE );
	SOLDIERTYPE* pMerc = pRajeev ? NearestPlayerMerc( pRajeev ) : NULL;
	if ( !pMerc )
		return( FALSE );

	DeleteTalkingMenu();

	OBJECTTYPE sample;
	pObject->MoveThisObjectTo( sample );
	PutIntoPockets( pMerc, &sample );
	return( TRUE );
}

// --- the escort ---

void VRConmanBeforeEscortStarts( ProfileID ubProfile )
{
	if ( ubProfile == VR_DWIGHT )
		TriggerNPCRecord( VR_DWIGHT, DWIGHT_RECORD_WARNS_OF_TROUBLE );
}

void VRConmanNowEscorted( ProfileID ubProfile )
{
	if ( ubProfile == VR_DWIGHT && gubQuest[ VR_QUEST_ESCORT_CONMAN ] == QUESTNOTSTARTED )
		StartQuest( VR_QUEST_ESCORT_CONMAN, gWorldSectorX, gWorldSectorY );
}

BOOLEAN VRConmanCannotMoveStrategically( const SOLDIERTYPE* pSoldier )
{
	// out of Doran: the people looking for him are there
	if ( pSoldier->ubProfile != VR_DWIGHT )
		return( FALSE );

	switch ( SECTOR( pSoldier->sSectorX, pSoldier->sSectorY ) )
	{
		case SEC_G1: case SEC_G2: case SEC_G3:
		case SEC_H1: case SEC_H2: case SEC_H3:
		case SEC_I3: case SEC_J3:
			return( TRUE );
	}
	return( FALSE );
}

// --- Dwight is recognised ---

static void CoverBlown( SOLDIERTYPE* pDwight )
{
	pDwight->usSoldierFlagMask &= ~( SOLDIER_COVERT_CIV | SOLDIER_COVERT_NPC_SPECIAL );
	SetFactTrue( VR_FACT_CONMAN_NOTICED );

	// both groups come for him, and for each other
	CivilianGroupChangesSides( VR_TRACONA_OPERATIVES_GROUP );
	CivilianGroupChangesSides( VR_CIA_OPERATIVES_GROUP );

	SOLDIERTYPE* pDragon = FindSoldierByProfileID( VR_DRAGON, FALSE );
	if ( IsHere( pDragon ) )
		TriggerNPCRecord( VR_DRAGON, CheckFact( VR_FACT_TRACONA_WANTS_FAKE_SAMPLE, VR_DRAGON ) ? DRAGON_RECORD_WANTED_THE_SAMPLE : DRAGON_RECORD_SEES_DWIGHT );
	else
		TriggerNPCRecord( VR_DWIGHT, DWIGHT_RECORD_COVER_BLOWN );
}

void VRConmanSeenBy( SOLDIERTYPE* pViewer, SOLDIERTYPE* pSeen )
{
	if ( pSeen->ubProfile != VR_DWIGHT || pViewer->bTeam != CIV_TEAM )
		return;

	BOOLEAN fLooksForHim = ( pViewer->ubProfile == VR_STANLEY || pViewer->ubProfile == VR_DRAGON ||
							 pViewer->ubCivilianGroup == VR_CIA_OPERATIVES_GROUP || pViewer->ubCivilianGroup == VR_TRACONA_OPERATIVES_GROUP );

	if ( fLooksForHim && gubQuest[ VR_QUEST_ESCORT_CONMAN ] == QUESTINPROGRESS && !CheckFact( VR_FACT_CONMAN_NOTICED, VR_DWIGHT ) && IsHere( pSeen ) )
		CoverBlown( pSeen );
}

void VRConmanTeamTurnBegins( UINT8 ubTeam )
{
	// Stanley calls out at the start of the civilians' turn: the army's is skipped where it has no soldier.
	// Each call is followed by a record without a line that closes his panel, so he speaks every other round.
	if ( ubTeam != CIV_TEAM || gubQuest[ VR_QUEST_ESCORT_CONMAN ] != QUESTINPROGRESS )
		return;

	if ( !CheckFact( VR_FACT_CONMAN_NOTICED, VR_DWIGHT ) || CheckFact( VR_FACT_CONMAN_DEAD, VR_DWIGHT ) )
		return;

	if ( IsHere( FindSoldierByProfileID( VR_STANLEY, FALSE ) ) && IsHere( FindSoldierByProfileID( VR_DWIGHT, FALSE ) ) )
		TriggerFirstFittingRecord( VR_STANLEY, STANLEY_RECORD_FIRST_LOUDHAILER );
}

BOOLEAN VRConmanBuyerTakesItemsWhileHostile( ProfileID ubNPC )
{
	// so that the sample can still be handed over in the fight
	return( ubNPC == VR_STANLEY || ubNPC == VR_DRAGON );
}

void VRConmanSoldierDied( const SOLDIERTYPE* pSoldier )
{
	// Ends without its history line, which says that the transaction was completed.
	if ( pSoldier->ubProfile == VR_DWIGHT && gubQuest[ VR_QUEST_ESCORT_CONMAN ] == QUESTINPROGRESS )
		InternalEndQuest( VR_QUEST_ESCORT_CONMAN, gWorldSectorX, gWorldSectorY, FALSE );

	if ( pSoldier->ubProfile == VR_RAJEEV && gubQuest[ VR_QUEST_RETURN_BUYER_MONEY ] == QUESTINPROGRESS )
		InternalEndQuest( VR_QUEST_RETURN_BUYER_MONEY, gWorldSectorX, gWorldSectorY, FALSE );
}

// --- the second act: the sample was a fake ---

static void DwightLeavesFor( INT16 sSectorX, INT16 sSectorY )
{
	SOLDIERTYPE* pDwight = FindSoldierByProfileID( VR_DWIGHT, FALSE );
	if ( pDwight && pDwight->bTeam == CIV_TEAM )
		HandleNPCDoAction( VR_DWIGHT, NPC_ACTION_REMOVE_NPC, 0 );

	// The escort's end noted his tile in the farm; each hideout's map has a place for him.
	gMercProfiles[ VR_DWIGHT ].fUseProfileInsertionInfo = FALSE;
	gMercProfiles[ VR_DWIGHT ].ubMiscFlags3 &= ~PROFILE_MISC_FLAG3_PERMANENT_INSERTION_CODE;

	SetMoneyInSoldierProfile( VR_DWIGHT, MONEY_DWIGHT_RETURNS_FIRST + MONEY_DWIGHT_RETURNS_REST );

	gMercProfiles[ VR_DWIGHT ].sSectorX = sSectorX;
	gMercProfiles[ VR_DWIGHT ].sSectorY = sSectorY;
	gMercProfiles[ VR_DWIGHT ].bSectorZ = 0;
}

// Dwight's hideouts, and the tip about each.
struct DwightHideout { INT16 sSectorX, sSectorY; INT32 iEmail; UINT16 usFactTipSent; };
static const DwightHideout gHideouts[] =
{
	{ 13,  4, VR_EMAIL_CONMAN_SPOTTED_1, VR_FACT_CONMAN_SPOTTED_1_SENT },	// D13, Drassen
	{  1,  7, VR_EMAIL_CONMAN_SPOTTED_2, VR_FACT_CONMAN_SPOTTED_2_SENT },	// G1, Doran
	{  4, 15, VR_EMAIL_CONMAN_SPOTTED_3, VR_FACT_CONMAN_SPOTTED_3_SENT },	// O4, Burton
};
#define NUM_HIDEOUTS	( sizeof( gHideouts ) / sizeof( gHideouts[0] ) )

BOOLEAN VRConmanHourlyUpdate( void )
{
	BOOLEAN fCheckHour = ( GetWorldHour() == gVRExternalOptions.ubWeeklyLeaksCheckHour );

	if ( gubQuest[ VR_QUEST_SELL_FAKE_SAMPLE ] == QUESTINPROGRESS && IsDead( VR_STANLEY ) && IsDead( VR_DRAGON ) )
		InternalEndQuest( VR_QUEST_SELL_FAKE_SAMPLE, gMercProfiles[ VR_STANLEY ].sSectorX, gMercProfiles[ VR_STANLEY ].sSectorY, FALSE );

	if ( fCheckHour && !IsDead( VR_RAJEEV ) && gubFact[ VR_FACT_CONMAN_SAMPLE_SOLD_TO_BUYER ] && !gubFact[ VR_FACT_BUYER_WANTS_MONEY_BACK ] )
	{
		AddEmail( VR_EMAIL_FARMER_CHEATED, VR_EMAIL_FARMER_CHEATED_LENGTH, VR_SENDER_FARMER_BUYER, GetWorldTotalMin(), -1, -1, TYPE_EMAIL_EMAIL_EDT );
		SetFactTrue( VR_FACT_BUYER_WANTS_MONEY_BACK );

		if ( !IsDead( VR_DWIGHT ) )
		{
			const DwightHideout& hideout = gHideouts[ Random( NUM_HIDEOUTS ) ];
			DwightLeavesFor( hideout.sSectorX, hideout.sSectorY );
		}
		return( TRUE );
	}

	if ( fCheckHour && !IsDead( VR_STANLEY ) && gubFact[ VR_FACT_FAKE_SAMPLE_SOLD_TO_CIA ] && !gubFact[ VR_FACT_CIA_DISCOVERED_SAMPLE_IS_FAKE ] )
	{
		AddEmail( VR_EMAIL_CIA_CHEATED, VR_EMAIL_CIA_CHEATED_LENGTH, VR_SENDER_CIA_BUYER, GetWorldTotalMin(), -1, -1, TYPE_EMAIL_EMAIL_EDT );
		SetFactTrue( VR_FACT_CIA_DISCOVERED_SAMPLE_IS_FAKE );
		return( FALSE );
	}

	// Weekly Leaks' tips, only if its man Mendax was spared
	if ( gubFact[ VR_FACT_MENDAX_SPARED ] && gMercProfiles[ VR_MENDAX ].bMercStatus != MERC_IS_DEAD &&
		 gubFact[ VR_FACT_BUYER_WANTS_MONEY_BACK ] && !gubFact[ VR_FACT_CONMAN_GAVE_MONEY_BACK ] && !gubFact[ VR_FACT_BUYER_GIVEN_MONEY_BACK ] &&
		 gMercProfiles[ VR_DWIGHT ].bMercStatus != MERC_IS_DEAD )
	{
		for ( UINT32 i = 0; i < NUM_HIDEOUTS; ++i )
		{
			const DwightHideout& hideout = gHideouts[ i ];
			if ( gMercProfiles[ VR_DWIGHT ].sSectorX == hideout.sSectorX && gMercProfiles[ VR_DWIGHT ].sSectorY == hideout.sSectorY &&
				 !gubFact[ hideout.usFactTipSent ] )
			{
				AddEmail( hideout.iEmail, VR_EMAIL_CONMAN_SPOTTED_LENGTH, VR_SENDER_WEEKLY_LEAKS, GetWorldTotalMin(), -1, -1, TYPE_EMAIL_EMAIL_EDT );
				SetFactTrue( hideout.usFactTipSent );
				break;
			}
		}
	}

	return( FALSE );
}
