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

// Records of the NPC scripts that this code triggers by number. They belong to the
// scripts in NPCData (702.npc to 705.npc) and have to move with them.
enum
{
	DWIGHT_RECORD_WARNS_OF_TROUBLE	= 6,	// said when the player agrees to escort him
	DWIGHT_RECORD_COVER_BLOWN		= 12,	// "You idiot!", when he is recognised and Dragon is not there to speak
	RAJEEV_RECORD_WANTS_ALL_OF_IT	= 12,	// takes money by its conditions, and refuses it: "I want all of it!"
	RAJEEV_RECORD_PAID_BACK			= 13,	// "Here is your sample back": ends the second act, starts the third
	STANLEY_RECORD_FIRST_LOUDHAILER	= 8,	// first of the lines he calls out during the fight
	DRAGON_RECORD_WANTED_THE_SAMPLE	= 6,	// recognises Dwight after having asked the player for the sample
	DRAGON_RECORD_SEES_DWIGHT		= 8,	// recognises Dwight without having spoken to the player
};

// Merc quotes 47 and 48 are vanilla's "that is not a smart idea" lines, said before and after the
// idea is carried out. 1.13 plays the same two lines when a merc refuses food or a smoke, and
// names them for that.
#define QUOTE_NOT_SMART_BEFORE	QUOTE_REFUSE_TO_EATFOOD
#define QUOTE_NOT_SMART_AFTER	QUOTE_REFUSE_TO_SMOKE

#define SAMPLE_ROOM_IN_FARM		1		// Rajeev's barn in G7

#define MONEY_RAJEEV_PAYS_DWIGHT		20000
#define MONEY_DWIGHT_PAYS_PLAYER		10000
#define MONEY_DWIGHT_RETURNS_FIRST		9000
#define MONEY_DWIGHT_RETURNS_REST		575
#define MONEY_RAJEEV_WANTS_BACK			20000	// "my 20,000 of money back" (his email)
#define MONEY_CIA_PAYS_PLAYER			9300
#define MONEY_TRACONA_PAYS_PLAYER		10000

// ---------------------------------------------------------------------------------------
// helpers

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

// What this affair's characters hand over goes straight into the merc's pockets, or to his feet if they are
// full. In 1.13 a character walks up to the merc and hands the thing across, which needs a free tile straight
// beside the merc; in the middle of a squad there is none, and the thing is then lost or left lying at the
// character's feet, without a word.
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

// What Dwight hands over is gone from what he carries (the sum in his profile). He pays in full even if he
// has less: the story's sums are fixed.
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

// Every merc of the squad who stands near the spot and can see it says the quote.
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

// Starting at the given record, the first record in a row of "triggered" records whose
// conditions hold is played. A script uses such a row for lines to be said one per call.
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

	// the buyer's people stand down
	VRMakeCivGroupFriendly( ubOperatives );
	VRMakeCivGroupFriendly( ubLeaderGroup );

	// the sample is a fake whoever sells it, and the buyer will find out
	SetFactTrue( usFactSold );

	// the script record ends the escort quest; if the player is selling the sample
	// Rajeev handed back, that quest ends here
	if ( gubQuest[ VR_QUEST_SELL_FAKE_SAMPLE ] == QUESTINPROGRESS )
		EndQuest( VR_QUEST_SELL_FAKE_SAMPLE, gWorldSectorX, gWorldSectorY );
}

// ---------------------------------------------------------------------------------------
// facts worked out on demand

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

// ---------------------------------------------------------------------------------------
// actions of the NPC scripts

BOOLEAN VRConmanDoAction( ProfileID ubTargetNPC, UINT16 usActionCode )
{
	switch ( usActionCode )
	{
		case VR_NPC_ACTION_PLAY_QUOTE_47:
		case VR_NPC_ACTION_PLAY_QUOTE_48:
		{
			// the squad comments on Dwight's offer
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
				// he lost it on the way: the story needs him to have one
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
			// The money goes straight into Dwight's pocket. Handed over like any item, as in the old executable,
			// it is a gift to a character whose script takes none: "No thanks, my friend", and it goes back.
			SetMoneyInSoldierProfile( VR_DWIGHT, gMercProfiles[ VR_DWIGHT ].uiMoney + MONEY_RAJEEV_PAYS_DWIGHT );
			ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, TacticalStr[ ITEM_HAS_BEEN_GIVEN_TO_STR ], ShortItemNames[ MONEY ], gMercProfiles[ VR_DWIGHT ].zNickname );
			// the giver of an item to a character keeps it in 1.13; there is only one sample
			RemoveObjectFromSoldierProfile( VR_DWIGHT, VR_ITEM_SAMPLE );
			// the old executable never set this, so Rajeev never found out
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
			// beaten: "that's IT! Everything I have!", which is more if nobody had threatened him first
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
	// Rajeev takes the whole sum at once or nothing
	if ( ubNPC != VR_RAJEEV || ubRecordFound != RAJEEV_RECORD_WANTS_ALL_OF_IT )
		return( FALSE );

	*pubQuoteNum = ( uiMoneyAmount >= MONEY_RAJEEV_WANTS_BACK ) ? RAJEEV_RECORD_PAID_BACK : RAJEEV_RECORD_WANTS_ALL_OF_IT;
	return( TRUE );
}

BOOLEAN VRConmanHandsOverItem( ProfileID ubNPC, OBJECTTYPE* pObject )
{
	// Rajeev gives the fake sample back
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

// ---------------------------------------------------------------------------------------
// the escort

void VRConmanBeforeEscortStarts( ProfileID ubProfile )
{
	// Dwight tells the player who is after him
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
	// Dwight has to be walked out of Doran: the people looking for him are there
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

// ---------------------------------------------------------------------------------------
// Dwight is recognised

static void CoverBlown( SOLDIERTYPE* pDwight )
{
	pDwight->usSoldierFlagMask &= ~( SOLDIER_COVERT_CIV | SOLDIER_COVERT_NPC_SPECIAL );
	SetFactTrue( VR_FACT_CONMAN_NOTICED );

	// both sets of operatives come for him, and for each other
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

	// the CIA's and Tracona's people see the man they are looking for
	BOOLEAN fLooksForHim = ( pViewer->ubProfile == VR_STANLEY || pViewer->ubProfile == VR_DRAGON ||
							 pViewer->ubCivilianGroup == VR_CIA_OPERATIVES_GROUP || pViewer->ubCivilianGroup == VR_TRACONA_OPERATIVES_GROUP );

	if ( fLooksForHim && gubQuest[ VR_QUEST_ESCORT_CONMAN ] == QUESTINPROGRESS && !CheckFact( VR_FACT_CONMAN_NOTICED, VR_DWIGHT ) && IsHere( pSeen ) )
		CoverBlown( pSeen );
}

void VRConmanTeamTurnBegins( UINT8 ubTeam )
{
	// While the fight over Dwight lasts, Stanley calls out through his loudhailer once a round: at the
	// start of the civilians' turn, which is his own. The old executable used the army's turn, so he
	// was silent wherever the army had no soldier in the sector. Each call is followed by a record without
	// a line that closes his talk panel, so he speaks every other round; a call whose conditions do not
	// hold is skipped.
	if ( ubTeam != CIV_TEAM || gubQuest[ VR_QUEST_ESCORT_CONMAN ] != QUESTINPROGRESS )
		return;

	if ( !CheckFact( VR_FACT_CONMAN_NOTICED, VR_DWIGHT ) || CheckFact( VR_FACT_CONMAN_DEAD, VR_DWIGHT ) )
		return;

	if ( IsHere( FindSoldierByProfileID( VR_STANLEY, FALSE ) ) && IsHere( FindSoldierByProfileID( VR_DWIGHT, FALSE ) ) )
		TriggerFirstFittingRecord( VR_STANLEY, STANLEY_RECORD_FIRST_LOUDHAILER );
}

BOOLEAN VRConmanBuyerTakesItemsWhileHostile( ProfileID ubNPC )
{
	// so that the sample can still be handed over once the shooting has started
	return( ubNPC == VR_STANLEY || ubNPC == VR_DRAGON );
}

void VRConmanSoldierDied( const SOLDIERTYPE* pSoldier )
{
	// Nobody is left to escort. The quest ends without its history line, which says that the
	// transaction was completed.
	if ( pSoldier->ubProfile == VR_DWIGHT && gubQuest[ VR_QUEST_ESCORT_CONMAN ] == QUESTINPROGRESS )
		InternalEndQuest( VR_QUEST_ESCORT_CONMAN, gWorldSectorX, gWorldSectorY, FALSE );

	// Nobody is left who wants his money back. The same.
	if ( pSoldier->ubProfile == VR_RAJEEV && gubQuest[ VR_QUEST_RETURN_BUYER_MONEY ] == QUESTINPROGRESS )
		InternalEndQuest( VR_QUEST_RETURN_BUYER_MONEY, gWorldSectorX, gWorldSectorY, FALSE );
}

// ---------------------------------------------------------------------------------------
// the second act: the sample was a fake

static void DwightLeavesFor( INT16 sSectorX, INT16 sSectorY )
{
	// he normally walked off after the sale; if he could not, he is gone now
	SOLDIERTYPE* pDwight = FindSoldierByProfileID( VR_DWIGHT, FALSE );
	if ( pDwight && pDwight->bTeam == CIV_TEAM )
		HandleNPCDoAction( VR_DWIGHT, NPC_ACTION_REMOVE_NPC, 0 );

	// The end of the escort noted the tile he stood on in the farm as his place. He has one of his own on the
	// map of each hideout.
	gMercProfiles[ VR_DWIGHT ].fUseProfileInsertionInfo = FALSE;
	gMercProfiles[ VR_DWIGHT ].ubMiscFlags3 &= ~PROFILE_MISC_FLAG3_PERMANENT_INSERTION_CODE;

	// "I had to spend some of the money on lodgings and my ticket"
	SetMoneyInSoldierProfile( VR_DWIGHT, MONEY_DWIGHT_RETURNS_FIRST + MONEY_DWIGHT_RETURNS_REST );

	gMercProfiles[ VR_DWIGHT ].sSectorX = sSectorX;
	gMercProfiles[ VR_DWIGHT ].sSectorY = sSectorY;
	gMercProfiles[ VR_DWIGHT ].bSectorZ = 0;
}

// Where Dwight goes to celebrate, and the tip about each place.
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

	// both who might have bought the fake are dead
	if ( gubQuest[ VR_QUEST_SELL_FAKE_SAMPLE ] == QUESTINPROGRESS && IsDead( VR_STANLEY ) && IsDead( VR_DRAGON ) )
		InternalEndQuest( VR_QUEST_SELL_FAKE_SAMPLE, gMercProfiles[ VR_STANLEY ].sSectorX, gMercProfiles[ VR_STANLEY ].sSectorY, FALSE );

	// Rajeev has had the sample looked at
	if ( fCheckHour && !IsDead( VR_RAJEEV ) && gubFact[ VR_FACT_CONMAN_SAMPLE_SOLD_TO_BUYER ] && !gubFact[ VR_FACT_BUYER_WANTS_MONEY_BACK ] )
	{
		AddEmail( VR_EMAIL_FARMER_CHEATED, VR_EMAIL_FARMER_CHEATED_LENGTH, VR_SENDER_FARMER_BUYER, GetWorldTotalMin(), -1, -1, TYPE_EMAIL_EMAIL_EDT );
		SetFactTrue( VR_FACT_BUYER_WANTS_MONEY_BACK );

		// by now Dwight has left to celebrate, if he lived
		if ( !IsDead( VR_DWIGHT ) )
		{
			const DwightHideout& hideout = gHideouts[ Random( NUM_HIDEOUTS ) ];
			DwightLeavesFor( hideout.sSectorX, hideout.sSectorY );
		}
		return( TRUE );
	}

	// so has the CIA
	if ( fCheckHour && !IsDead( VR_STANLEY ) && gubFact[ VR_FACT_FAKE_SAMPLE_SOLD_TO_CIA ] && !gubFact[ VR_FACT_CIA_DISCOVERED_SAMPLE_IS_FAKE ] )
	{
		AddEmail( VR_EMAIL_CIA_CHEATED, VR_EMAIL_CIA_CHEATED_LENGTH, VR_SENDER_CIA_BUYER, GetWorldTotalMin(), -1, -1, TYPE_EMAIL_EMAIL_EDT );
		SetFactTrue( VR_FACT_CIA_DISCOVERED_SAMPLE_IS_FAKE );
		return( FALSE );
	}

	// Weekly Leaks tells the player where Dwight was seen. Only if its man Mendax was spared.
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
