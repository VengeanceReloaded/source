#include "VRRoles.h"
#include "VRProfiles.h"
#include "VRStoryNumbers.h"
#include "Soldier Profile.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "Quests.h"
#include "NPC.h"
#include "history.h"
#include "Game Clock.h"
#include "strategicmap.h"
#include "Campaign Types.h"
#include "Arms Dealer Init.h"
#include "Item Types.h"
#include "Items.h"
#include "Strategic Town Loyalty.h"
#include "interface Dialogue.h"
#include "MessageBoxScreen.h"
#include "ScreenIds.h"
#include "Text.h"
#include "Morale.h"
#include "personnel.h"
#include "Soldier Add.h"
#include "Isometric Utils.h"
#include "Merc Hiring.h"
#include "mercs.h"
#include "Speck Quotes.h"
#include "LaptopSave.h"
#include "Dialogue Control.h"
#include <wchar.h>

// Tactical/Interface Dialogue.cpp: who is talking to whom
extern SOLDIERTYPE* gpSrcSoldier;
extern SOLDIERTYPE* gpDestSoldier;

// TacticalAI/NPC.cpp; not in a header there
BOOLEAN EnsureQuoteFileLoaded( ProfileID ubNPC );
extern NPCQuoteInfo* gpNPCQuoteInfoArray[NUM_PROFILES];

// ---------------------------------------------------------------------------
// Wanderer with a vehicle: Cobra and the Jeep
// ---------------------------------------------------------------------------

BOOLEAN VRMayUseVehicle( ProfileID ubVehicleProfile )
{
	if ( ubVehicleProfile == VR_JEEP )
		return( CheckFact( VR_FACT_OK_USE_COBRAS_JEEP, NO_PROFILE ) );

	return( TRUE );
}

// ---------------------------------------------------------------------------
// Dealer who depends on his neighbours: Hank; the neighbours are Babyface and Dick
// ---------------------------------------------------------------------------

#define HANK_MORNINGS_UNTIL_CLOSING		6	// 1.13: an event six days to the minute after the action
#define HANK_RECORD_OUT_OF_BUSINESS		11
#define HANK_RECORD_LOYALTY_LOW			7

// the neighbours' sector: F10, as in 1.13
#define HANK_NEIGHBOURS_SECTOR_X		10
#define HANK_NEIGHBOURS_SECTOR_Y		MAP_ROW_F

static void HankEarlyMorning( void )
{
	// the countdown runs in his profile's counter, which nothing else uses for him;
	// 0 means none is running
	MERCPROFILESTRUCT& hank = gMercProfiles[ VR_HANK ];

	if ( hank.bNPCData <= 0 )
		return;

	hank.bNPCData--;
	if ( hank.bNPCData == 0 && !CheckFact( VR_FACT_HANK_NEIGHBOURS_KILLED, VR_HANK ) )
		SetFactTrue( VR_FACT_HANK_OUT_OF_BUSINESS );
}

static void HankVictoryInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ )
{
	if ( sSectorZ != 0 || sSectorX != HANK_NEIGHBOURS_SECTOR_X || sSectorY != HANK_NEIGHBOURS_SECTOR_Y )
		return;

	// only if it was them the player fought, and both are dead
	if ( gMercProfiles[ VR_BABYFACE ].bMercStatus != MERC_IS_DEAD || gMercProfiles[ VR_DICK ].bMercStatus != MERC_IS_DEAD )
		return;

	if ( !CheckFact( VR_FACT_HANK_NEIGHBOURS_KILLED, VR_HANK ) )
		SetFactTrue( VR_FACT_HANK_NEIGHBOURS_KILLED );

	if ( CheckFact( VR_FACT_HANK_OUT_OF_BUSINESS, VR_HANK ) )
		SetFactFalse( VR_FACT_HANK_OUT_OF_BUSINESS );
}

BOOLEAN VRRolesShopKeepHasBeenShutDown( ProfileID ubCharNum )
{
	if ( ubCharNum != VR_HANK )
		return( FALSE );

	if ( CheckFact( VR_FACT_HANK_OUT_OF_BUSINESS, VR_HANK ) )
	{
		TriggerNPCRecord( VR_HANK, HANK_RECORD_OUT_OF_BUSINESS );
		return( TRUE );
	}

	if ( CheckFact( FACT_LOYALTY_LOW, VR_HANK ) )
	{
		TriggerNPCRecord( VR_HANK, HANK_RECORD_LOYALTY_LOW );
		return( TRUE );
	}

	return( FALSE );
}

BOOLEAN VRRunsDealer( UINT8 ubArmsDealer )
{
	return( ubArmsDealer < NUM_ARMS_DEALERS && VRIsVRProfile( armsDealerInfo[ ubArmsDealer ].ubShopKeeperID ) );
}

BOOLEAN VRDealerWontBuy( UINT8 ubArmsDealer, UINT16 usItemIndex )
{
	if ( ubArmsDealer >= NUM_ARMS_DEALERS )
		return( FALSE );

	// Hank won't buy guns until his neighbours are dealt with
	if ( armsDealerInfo[ ubArmsDealer ].ubShopKeeperID == VR_HANK && ( Item[ usItemIndex ].usItemClass & ( IC_GUN | IC_LAUNCHER ) ) )
		return( !CheckFact( VR_FACT_HANK_NEIGHBOURS_KILLED, VR_HANK ) );

	return( FALSE );
}

// ---------------------------------------------------------------------------
// Bribable door guard: Calu
// ---------------------------------------------------------------------------

#define CALU_BRIBE_AMOUNT				WALTER_BRIBE_AMOUNT
// records of his script
#define CALU_RECORD_FIRST_MONEY			12
#define CALU_RECORD_MORE_MONEY			13
#define CALU_RECORD_WANTS_MORE_FIRST	14
#define CALU_RECORD_WANTS_MORE			15
#define CALU_RECORD_BRIBED				16

BOOLEAN VRRolesAnswerDependsOnSum( ProfileID ubNPC )
{
	return( ubNPC == VR_CALU );
}

BOOLEAN VRRolesGivenMoney( ProfileID ubNPC, UINT32 uiMoneyAmount, UINT8* pQuoteValue )
{
	if ( ubNPC != VR_CALU )
		return( FALSE );

	*pQuoteValue = ( gMercProfiles[ VR_CALU ].iBalance == 0 ) ? CALU_RECORD_FIRST_MONEY : CALU_RECORD_MORE_MONEY;
	gMercProfiles[ VR_CALU ].iBalance += uiMoneyAmount;
	return( TRUE );
}

ProfileID VRGrumpyListProfile( ProfileID profile )
{
	// Walter is on 1.13's list; so were the slots of Calu and of Natsuko
	if ( profile == VR_CALU || profile == VR_NATSUKO )
		return( WALTER );

	return( profile );
}

// ---------------------------------------------------------------------------
// Sweatshop boss: Cockeye
// ---------------------------------------------------------------------------

BOOLEAN VRIsSweatshopBoss( ProfileID profile )
{
	return( profile == VR_COCKEYE );
}

BOOLEAN VRSweatshopChildrenAreFree( void )
{
	return( CheckFact( VR_FACT_COCKEYE_HAD_CHANGE_OF_HEART, 0 ) || !CheckFact( VR_FACT_COCKEYE_ALIVE, 0 ) );
}

BOOLEAN VRIsSweatshopSector( void )
{
	const MERCPROFILESTRUCT& cockeye = gMercProfiles[ VR_COCKEYE ];

	return( gWorldSectorX == cockeye.sSectorX && gWorldSectorY == cockeye.sSectorY && gbWorldSectorZ == cockeye.bSectorZ );
}

static void CockeyeDied( void )
{
	INT8 bTown = gMercProfiles[ VR_COCKEYE ].bTown;

	if ( bTown != BLANK_SECTOR )
	{
		if ( CheckFact( VR_FACT_COCKEYE_HAD_CHANGE_OF_HEART, 0 ) )
		{
			// the player killed him after talking him round: the bonus for sparing him is lost
			// again, worked out as 1.13 does it for the town's feeling towards the rebels
			UINT32 uiLoyaltyChange = LOYALTY_BONUS_CHILDREN_FREED_DOREEN_SPARED;
			uiLoyaltyChange *= ( 5 * gubTownRebelSentiment[ bTown ] ) * ( 5 * gubTownRebelSentiment[ bTown ] );
			uiLoyaltyChange /= 100 * 100;
			DecrementTownLoyalty( bTown, uiLoyaltyChange );
		}

		// the points for freeing the children by killing him
		IncrementTownLoyalty( bTown, LOYALTY_BONUS_CHILDREN_FREED_DOREEN_KILLED );
	}

	// one check for "the children may go", whichever way it came about
	SetFactTrue( VR_FACT_COCKEYE_HAD_CHANGE_OF_HEART );
	EndQuest( VR_QUEST_FREE_CHILDREN, gWorldSectorX, gWorldSectorY );
	if ( !CheckFact( FACT_KIDS_ARE_FREE, 0 ) )
		HandleNPCDoAction( VR_COCKEYE, NPC_ACTION_FREE_KIDS, 0 );
}

// ---------------------------------------------------------------------------
// Shotgun wedding: Dick asks, Babyface fetches
// ---------------------------------------------------------------------------

#define DICK_RECORD_MERC_SAID_YES		11
#define DICK_RECORD_MERC_SAID_NO		12
#define DICK_KEY_ID						38	// the key Dick hands over, as 1.13's Daryl
#define BABYFACE_RECORD_FETCH			10
#define BABYFACE_RECORD_ARRIVED			11

// The merc who said yes is kept in Dick's profile between the question and the
// wedding. 1.13 keeps it in one signed byte, which fails for a profile above 127;
// here it takes both of the profile's spare bytes.
static void RememberSpouse( ProfileID profile )
{
	gMercProfiles[ VR_DICK ].bNPCData = (INT8)(UINT8)( profile & 0xFF );
	gMercProfiles[ VR_DICK ].bNPCData2 = (INT8)(UINT8)( profile >> 8 );
}

static ProfileID Spouse( void )
{
	return( (ProfileID)( (UINT8)gMercProfiles[ VR_DICK ].bNPCData | ( (UINT8)gMercProfiles[ VR_DICK ].bNPCData2 << 8 ) ) );
}

static void MarryDickAnswered( UINT8 ubExitValue )
{
	if ( !gpSrcSoldier )
		return;

	gMercProfiles[ gpSrcSoldier->ubProfile ].ubMiscFlags2 |= PROFILE_MISC_FLAG2_ASKED_BY_HICKS;

	if ( ubExitValue == MSG_BOX_RETURN_YES )
	{
		RememberSpouse( gpSrcSoldier->ubProfile );

		// the key Dick gives to the player
		SOLDIERTYPE* pDick = FindSoldierByProfileID( VR_DICK, FALSE );
		if ( pDick )
		{
			CreateKeyObject( &gTempObject, 1, DICK_KEY_ID );
			AutoPlaceObject( pDick, &gTempObject, FALSE );
		}
		TriggerNPCRecord( VR_DICK, DICK_RECORD_MERC_SAID_YES );
	}
	else
	{
		TriggerNPCRecord( VR_DICK, DICK_RECORD_MERC_SAID_NO );
	}
}

// Babyface's records 10 and 11 send him to the merc: the tile he walks to is set
// here, next to where the merc stands (1.13: UpdateDarrelScriptToGoTo).
static void SendBabyfaceTo( SOLDIERTYPE* pMerc )
{
	UINT8 ubDummyDirection;
	SOLDIERTYPE* pBabyface = FindSoldierByProfileID( VR_BABYFACE, FALSE );

	if ( !pBabyface )
		return;

	INT32 sAdjustedGridNo = FindGridNoFromSweetSpotExcludingSweetSpot( pBabyface, pMerc->sGridNo, 5, &ubDummyDirection );
	if ( TileIsOutOfBounds( sAdjustedGridNo ) )
	{
		sAdjustedGridNo = FindGridNoFromSweetSpotExcludingSweetSpot( pBabyface, pMerc->sGridNo, 10, &ubDummyDirection );
		if ( TileIsOutOfBounds( sAdjustedGridNo ) )
			return;
	}

	EnsureQuoteFileLoaded( VR_BABYFACE );
	gpNPCQuoteInfoArray[ VR_BABYFACE ][ BABYFACE_RECORD_FETCH ].usGoToGridNo = sAdjustedGridNo;
	gpNPCQuoteInfoArray[ VR_BABYFACE ][ BABYFACE_RECORD_ARRIVED ].sRequiredGridNo = sAdjustedGridNo;
	gpNPCQuoteInfoArray[ VR_BABYFACE ][ BABYFACE_RECORD_ARRIVED ].SetTriggerNPC( pMerc->ubProfile );
}

static void MarryOffTheMerc( void )
{
	SOLDIERTYPE* pMerc = FindSoldierByProfileID( Spouse(), FALSE );

	if ( !pMerc || !gpDestSoldier )
		return;

	// shown on the personnel screen
	gMercProfiles[ pMerc->ubProfile ].ubMiscFlags2 |= PROFILE_MISC_FLAG2_MARRIED_TO_HICKS;

	AddHistoryToPlayersLog( HISTORY_MERC_MARRIED_OFF, pMerc->ubProfile, GetWorldTotalMin(), gWorldSectorX, gWorldSectorY );

	// Flo marrying into the family is something Speck has an opinion on
	if ( pMerc->ubProfile == FLO )
	{
		SetFactTrue( FACT_PC_MARRYING_DARYL_IS_FLO );

		if ( !IsMercDead( BIFF ) && !IsSpeckComAvailable() )
		{
			TacticalCharacterDialogue( FindSoldierByProfileID( SPECK_PLAYABLE, TRUE ), SPECK_PLAYABLE_QUOTE_FLO_MARRIED_A_COUSIN_BIFF_IS_ALIVE );
			LaptopSaveInfo.fSpeckSaidFloMarriedCousinQuote = TRUE;
			MakeBiffAwayForCoupleOfDays();
		}
	}

	HandleMoraleEvent( pMerc, MORALE_MERC_MARRIED, gWorldSectorX, gWorldSectorY, gbWorldSectorZ );

	SendBabyfaceTo( pMerc );
	TriggerNPCRecord( VR_BABYFACE, BABYFACE_RECORD_FETCH );

	// the merc leaves the team: on the personnel screen's list of the departed
	AddCharacterToOtherList( pMerc );
}

BOOLEAN VRIsHeadOfTheFamily( ProfileID profile )
{
	return( profile == VR_BABYFACE );
}

// ---------------------------------------------------------------------------
// Hired locals
// ---------------------------------------------------------------------------

BOOLEAN VRRecruitIsCovertCivilian( ProfileID profile )
{
	// the characters that sat in the slots of Devin, Hamous, Vince and Maddog
	return( profile == VR_TNT || profile == VR_COBRA || profile == VR_FISH || profile == VR_GORDON );
}

BOOLEAN VRRecruitIsCovertSoldier( ProfileID profile )
{
	// ... of 1.13's Iggy
	return( profile == VR_ILYA );
}

BOOLEAN VRRecruitQuitsOverHate( ProfileID profile )
{
	// ... of Devin and of 1.13's Iggy
	return( profile == VR_TNT || profile == VR_ILYA );
}

// ---------------------------------------------------------------------------
// The hooks
// ---------------------------------------------------------------------------

void VRRolesEarlyMorning( void )
{
	HankEarlyMorning();
}

void VRRolesVictoryInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ )
{
	HankVictoryInSector( sSectorX, sSectorY, sSectorZ );
}

void VRRolesUpdateComputedFact( UINT16 usFact )
{
	if ( usFact == VR_FACT_COCKEYE_ALIVE )
		gubFact[ usFact ] = ( gMercProfiles[ VR_COCKEYE ].bMercStatus != MERC_IS_DEAD );
}

void VRRolesSoldierDied( const SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->ubProfile == VR_COCKEYE )
		CockeyeDied();
}

BOOLEAN VRRolesDoAction( ProfileID ubTargetNPC, UINT16 usActionCode )
{
	switch ( usActionCode )
	{
		case VR_NPC_ACTION_HISTORY_TNT:
			AddHistoryToPlayersLog( VR_HISTORY_TNT, 0, GetWorldTotalMin(), gWorldSectorX, gWorldSectorY );
			return( TRUE );

		case VR_NPC_ACTION_START_TIMER_ON_HANK_GOING_OUT_OF_BUSINESS:
			gMercProfiles[ VR_HANK ].bNPCData = HANK_MORNINGS_UNTIL_CLOSING;
			return( TRUE );

		case VR_NPC_ACTION_HANK_GOING_BACK_IN_BUSINESS:
			// nothing to do, as in 1.13: the fact was cleared when the fight was won
			return( TRUE );

		case VR_NPC_ACTION_HISTORY_HANK_OUT_OF_BUSINESS:
			AddHistoryToPlayersLog( VR_HISTORY_HANK_OUT_OF_BUSINESS, 0, GetWorldTotalMin(), gWorldSectorX, gWorldSectorY );
			return( TRUE );

		case VR_NPC_ACTION_HISTORY_HANK:
			AddHistoryToPlayersLog( VR_HISTORY_HANK, 0, GetWorldTotalMin(), gWorldSectorX, gWorldSectorY );
			return( TRUE );

		case VR_NPC_ACTION_CALU_GIVEN_MONEY_INITIALLY:
			TriggerNPCRecord( VR_CALU, ( gMercProfiles[ VR_CALU ].iBalance >= CALU_BRIBE_AMOUNT ) ? CALU_RECORD_BRIBED : CALU_RECORD_WANTS_MORE_FIRST );
			return( TRUE );

		case VR_NPC_ACTION_CALU_GIVEN_MONEY:
			TriggerNPCRecord( VR_CALU, ( gMercProfiles[ VR_CALU ].iBalance >= CALU_BRIBE_AMOUNT ) ? CALU_RECORD_BRIBED : CALU_RECORD_WANTS_MORE );
			return( TRUE );

		case VR_NPC_ACTION_HISTORY_CALU:
			AddHistoryToPlayersLog( VR_HISTORY_CALU, 0, GetWorldTotalMin(), gWorldSectorX, gWorldSectorY );
			return( TRUE );

		case VR_NPC_ACTION_TRIGGER_MARRY_DICK_PROMPT:
		{
			// as 1.13 asks for its Daryl: "Marry <name>?"
			CHAR16 zPrompt[ 256 ];
			swprintf( zPrompt, 256, TacticalStr[ MARRY_DARYL_PROMPT ], gMercProfiles[ ubTargetNPC ].zNickname );
			DeleteTalkingMenu();
			DoMessageBox( MSG_BOX_BASIC_STYLE, zPrompt, GAME_SCREEN, (UINT8)MSG_BOX_FLAG_YESNO, MarryDickAnswered, NULL );
			return( TRUE );
		}

		case VR_NPC_ACTION_HAVE_MARRIED_NPC_LEAVE_TEAM:
			MarryOffTheMerc();
			return( TRUE );
	}

	return( FALSE );
}
