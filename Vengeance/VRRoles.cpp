#include "VRRoles.h"
#include "VRProfiles.h"
#include "VRConman.h"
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
#include "VRText.h"
#include "Morale.h"
#include "personnel.h"
#include "Soldier Add.h"
#include "Isometric Utils.h"
#include "Merc Hiring.h"
#include "mercs.h"
#include "Speck Quotes.h"
#include "LaptopSave.h"
#include "Dialogue Control.h"
#include "Game Event Hook.h"
#include "GameSettings.h"
#include "message.h"
#include "Font Control.h"
#include "LOS.h"
#include "opplist.h"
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

	// the Pickup is the car Dave sells; Dave and his script are 1.13's, and so is the fact
	if ( ubVehicleProfile == VR_PICKUP )
		return( CheckFact( FACT_OK_USE_HUMMER, NO_PROFILE ) );

	return( TRUE );
}

SOLDIERTYPE* VRVehicleToRefuel( void )
{
	// as 1.13 chooses between its Hummer and its ice cream truck
	SOLDIERTYPE* pPickup = FindSoldierByProfileID( VR_PICKUP, TRUE );
	SOLDIERTYPE* pJeep = FindSoldierByProfileID( VR_JEEP, TRUE );

	if ( !pPickup )
		return( pJeep );
	if ( pPickup->sBreathRed == 10000 && pJeep )
		return( pJeep );

	return( pPickup );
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

UINT8 VRDealerTradesLike( UINT8 ubArmsDealer )
{
	if ( ubArmsDealer >= NUM_ARMS_DEALERS )
		return( ubArmsDealer );

	if ( armsDealerInfo[ ubArmsDealer ].ubShopKeeperID == VR_HANK )
		return( ARMS_DEALER_KEITH );
	if ( armsDealerInfo[ ubArmsDealer ].ubShopKeeperID == VR_TNT )
		return( ARMS_DEALER_DEVIN );

	return( ubArmsDealer );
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

static void CaluGivenMoney( UINT32 uiMoneyAmount, UINT8* pQuoteValue )
{
	*pQuoteValue = ( gMercProfiles[ VR_CALU ].iBalance == 0 ) ? CALU_RECORD_FIRST_MONEY : CALU_RECORD_MORE_MONEY;
	gMercProfiles[ VR_CALU ].iBalance += uiMoneyAmount;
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
// Hospital doctor: Doc
// ---------------------------------------------------------------------------

// records of his script
#define DOC_RECORD_TAKES_CASH			7
#define DOC_RECORD_TREATS_ONE			25
#define DOC_RECORD_TREATS_SEVERAL		26
#define DOC_RECORD_NOT_ENOUGH			27

BOOLEAN VRIsHospitalDoctor( ProfileID profile )
{
	return( profile == VR_DOC );
}

UINT16 VRDoctorFact( UINT16 usFact, ProfileID ubDoctor )
{
	if ( ubDoctor == VR_DOC )
	{
		if ( usFact == FACT_WILLIS_GIVES_DISCOUNT )
			return( VR_FACT_DOC_GIVES_DISCOUNT );
		if ( usFact == FACT_WILLIS_HEARD_ABOUT_JOEY_RESCUE )
			return( VR_FACT_DOC_HEARD_ABOUT_PACOS_RESCUE );
	}

	return( usFact );
}

// He has named his price and is handed money. What the hospital holds, and what it
// owes back, are 1.13's: there is one hospital till.
static void DocGivenMoney( UINT32 uiMoneyAmount, UINT8* pQuoteValue )
{
	INT32 iCost = (INT32)CalcMedicalCost( VR_DOC );
	INT32 iMoney = (INT32)uiMoneyAmount;

	if ( iMoney + giHospitalTempBalance + giHospitalRefund >= iCost )
	{
		// enough: his answer depends on how many there are to treat
		if ( CheckFact( FACT_WOUNDED_MERCS_NEARBY, VR_DOC ) )
			*pQuoteValue = DOC_RECORD_TREATS_SEVERAL;
		else if ( CheckFact( FACT_ONE_WOUNDED_MERC_NEARBY, VR_DOC ) )
			*pQuoteValue = DOC_RECORD_TREATS_ONE;

		// 1.13 means to stop at nothing owed here but, mixing signed and unsigned, never does
		if ( giHospitalRefund > 0 )
			giHospitalRefund = __max( 0, giHospitalRefund - iCost + iMoney );
		giHospitalTempBalance = 0;
	}
	else
	{
		// not enough: he keeps it towards the bill and says what is missing
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, Message[ STR_NEED_TO_GIVE_MONEY ], gMercProfiles[ VR_DOC ].zNickname,
			FormatMoney( iCost - iMoney - giHospitalTempBalance ).data() );
		*pQuoteValue = DOC_RECORD_NOT_ENOUGH;
		giHospitalTempBalance += iMoney;
	}
}

// A merc hands him money, and a record of his script takes money.
static void DocConsidersMoney( UINT32 uiMoneyAmount, INT16 sRecordAction, UINT8 ubRecordFound, UINT8* pubQuoteNum )
{
	MERCPROFILESTRUCT& doc = gMercProfiles[ VR_DOC ];

	if ( CheckFact( FACT_VINCE_EXPECTING_MONEY, VR_DOC ) || sRecordAction == NPC_ACTION_DONT_ACCEPT_ITEM )
	{
		// he has named his price: it counts towards the bill
		DocGivenMoney( uiMoneyAmount, pubQuoteNum );
	}
	else if ( doc.iBalance < 0 )
	{
		// the player owes him: it goes towards the debt, and the record that was found answers
		doc.iBalance += (INT32)uiMoneyAmount;
		doc.uiTotalCostToDate += uiMoneyAmount;
		if ( doc.iBalance > 0 )
			doc.iBalance = 0;
		ScreenMsg( FONT_YELLOW, MSG_INTERFACE, TacticalStr[ BALANCE_OWED_STR ], doc.zNickname, -doc.iBalance );
		*pubQuoteNum = ubRecordFound;
	}
	else
	{
		// he has asked for nothing and is owed nothing: he just takes it
		*pubQuoteNum = DOC_RECORD_TAKES_CASH;
	}
}

// ---------------------------------------------------------------------------
// Runaway boy: Pacos, and Manuel who wants him back
// ---------------------------------------------------------------------------

#define PACOS_DAYS_IN_HIDING			3
#define MANUEL_RECORD_SEES_PACOS_DIE	17
#define MANUEL_SEES_WITHIN				10	// tiles

// Where the boy hides first and where he moves on to are the settings 1.13 has for
// its runaway boy ([San Mona] JOEY_... in Mod_Settings.ini): V:R has one such boy.
static void PutPacosIn( UINT8 ubSectorX, UINT8 ubSectorY, UINT8 ubSectorZ )
{
	gMercProfiles[ VR_PACOS ].sSectorX = ubSectorX;
	gMercProfiles[ VR_PACOS ].sSectorY = ubSectorY;
	gMercProfiles[ VR_PACOS ].bSectorZ = (INT8)ubSectorZ;
}

static BOOLEAN PacosIsInHiding( void )
{
	const MERCPROFILESTRUCT& pacos = gMercProfiles[ VR_PACOS ];

	return( pacos.sSectorX == gModSettings.ubJoeyPrimarySectorX && pacos.sSectorY == gModSettings.ubJoeyPrimarySectorY &&
			pacos.bSectorZ == (INT8)gModSettings.ubJoeyPrimarySectorZ );
}

BOOLEAN VRIsRunawayBoy( ProfileID profile )
{
	return( profile == VR_PACOS );
}

BOOLEAN VRPlaysAnotherPart( ProfileID ub113Profile )
{
	return( ub113Profile == JOEY || ub113Profile == DARREL || ub113Profile == PACOS || ub113Profile == IGGY );
}

// Only while he is a civilian, as in 1.13: an escorted boy is on the player's team.
static void PacosDied( SOLDIERTYPE* pPacos )
{
	INT8 bTown = gMercProfiles[ VR_MANUEL ].bTown;
	SOLDIERTYPE* pManuel = FindSoldierByProfileID( VR_MANUEL, FALSE );

	if ( pManuel && ( PythSpacesAway( pManuel->sGridNo, pPacos->sGridNo ) < MANUEL_SEES_WITHIN ||
					  SoldierToSoldierLineOfSightTest( pManuel, pPacos, TRUE ) != 0 ) )
	{
		// Manuel sees it: his record has him die of it (action 828)
		TriggerNPCRecord( VR_MANUEL, MANUEL_RECORD_SEES_PACOS_DIE );
		if ( bTown != BLANK_SECTOR )
			DecrementTownLoyalty( bTown, LOYALTY_PENALTY_MARTHA_HEART_ATTACK );
	}
	else if ( bTown != BLANK_SECTOR )
	{
		// he does not see it, but the town hears of it
		DecrementTownLoyalty( bTown, LOYALTY_PENALTY_JOEY_KILLED );
	}
}

// ---------------------------------------------------------------------------
// Hired local who changes sides: Ilya
// ---------------------------------------------------------------------------

#define ILYA_RECORD_SEES_SQUAD			9

// the fact's values, as 1.13's for its Iggy
#define ILYA_ARMY_MAY_TAKE_HIM			1
#define ILYA_ARMY_HAS_TAKEN_HIM			2

// 1.13 also moves its Iggy to the sector of the settings when progress reaches 70%.
// Ilya had a copy of that until 28 November 2026 (Andrzej, asked whether it stays now
// that Iggy's own is gone: "Remove."): he is at home in H10 from the start.

void VRRolesPlayerLeavesTeam( SOLDIERTYPE* pSoldier )
{
	// he was not paid: the army may have him
	if ( pSoldier->ubProfile == VR_ILYA && gMercProfiles[ VR_ILYA ].iBalance < 0 )
		gubFact[ VR_FACT_ILYA_AVAILABLE_TO_ARMY ] = ILYA_ARMY_MAY_TAKE_HIM;
}

BOOLEAN VRProfiledEnemyJoinsArmy( ProfileID* pProfile )
{
	if ( gubFact[ VR_FACT_ILYA_AVAILABLE_TO_ARMY ] != ILYA_ARMY_MAY_TAKE_HIM )
		return( FALSE );

	gubFact[ VR_FACT_ILYA_AVAILABLE_TO_ARMY ] = ILYA_ARMY_HAS_TAKEN_HIM;	// once only
	*pProfile = VR_ILYA;
	return( TRUE );
}

ProfileID VRArmyListProfile( ProfileID profile )
{
	if ( profile == VR_ILYA && gubFact[ VR_FACT_ILYA_AVAILABLE_TO_ARMY ] )
		return( MIKE );

	return( profile );
}

void VRRolesSeesPlayer( SOLDIERTYPE* pViewer )
{
	// in the army's ranks, the first time he sees the squad
	if ( pViewer->ubProfile != VR_ILYA || pViewer->bTeam == CIV_TEAM || pViewer->bTeam == gbPlayerNum )
		return;
	if ( gMercProfiles[ VR_ILYA ].ubMiscFlags2 & PROFILE_MISC_FLAG2_SAID_FIRSTSEEN_QUOTE )
		return;

	TriggerNPCRecord( VR_ILYA, ILYA_RECORD_SEES_SQUAD );
	gMercProfiles[ VR_ILYA ].ubMiscFlags2 |= PROFILE_MISC_FLAG2_SAID_FIRSTSEEN_QUOTE;
	// the squad knows where the voice came from
	gbPublicOpplist[ gbPlayerNum ][ pViewer->ubID ] = HEARD_THIS_TURN;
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

BOOLEAN VRMercEntryWaitsForLeaving( UINT32 uiEntry )
{
	if ( uiEntry >= NUM_PROFILES )
		return( FALSE );

	return( gConditionsForMercAvailability[ uiEntry ].usMoneyPaid == (UINT16)-1 || gConditionsForMercAvailability[ uiEntry ].usDay == (UINT16)-1 );
}

BOOLEAN VRMercEntryUnlockedByLeaving( UINT32 uiEntry )
{
	if ( uiEntry >= NUM_PROFILES )
		return( FALSE );

	const INT16 sProfile = (INT16)gConditionsForMercAvailability[ uiEntry ].ProfilId;
	if ( IsMercDead( gConditionsForMercAvailability[ uiEntry ].ProfilId ) )
		return( FALSE );

	// the personnel lists of those who left: fired, and gone for another reason
	for ( UINT32 i = 0; i < 256; ++i )
	{
		if ( LaptopSaveInfo.ubLeftCharactersList[ i ] == sProfile || LaptopSaveInfo.ubOtherCharactersList[ i ] == sProfile )
			return( TRUE );
	}
	return( FALSE );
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
	switch ( usFact )
	{
		case VR_FACT_COCKEYE_ALIVE:
			gubFact[ usFact ] = ( gMercProfiles[ VR_COCKEYE ].bMercStatus != MERC_IS_DEAD );
			break;

		case VR_FACT_PACOS_ESCORTED:
			gubFact[ usFact ] = CheckNPCIsEPC( VR_PACOS );
			break;

		case VR_FACT_PACOS_IN_C5:
			// the sector he moves on to; C5 by V:R's settings, where 1.13 has the number in code
			gubFact[ usFact ] = CheckNPCSector( VR_PACOS, gModSettings.ubJoeyAlternateSectorX, gModSettings.ubJoeyAlternateSectorY,
												(INT8)gModSettings.ubJoeyAlternateSectorZ );
			break;

		case VR_FACT_PACOS_NEAR_MANUEL:
			gubFact[ usFact ] = CheckNPCWithin( VR_PACOS, VR_MANUEL, 5 ) &&
								( CheckGuyVisible( VR_MANUEL, VR_PACOS ) || CheckGuyVisible( VR_PACOS, VR_MANUEL ) );
			break;

		case VR_FACT_PACOS_DEAD:
			gubFact[ usFact ] = ( gMercProfiles[ VR_PACOS ].bMercStatus == MERC_IS_DEAD );
			break;

		case VR_FACT_PACOS_ALIVE:
			gubFact[ usFact ] = ( gMercProfiles[ VR_PACOS ].bMercStatus != MERC_IS_DEAD );
			break;
	}
}

void VRRolesCivilianDied( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->ubProfile == VR_COCKEYE )
		CockeyeDied();
	else if ( pSoldier->ubProfile == VR_PACOS )
		PacosDied( pSoldier );
}

BOOLEAN VRRolesGivenMoney( ProfileID ubNPC, UINT32 uiMoneyAmount, UINT8* pQuoteValue )
{
	if ( ubNPC == VR_CALU )
	{
		CaluGivenMoney( uiMoneyAmount, pQuoteValue );
		return( TRUE );
	}

	if ( ubNPC == VR_DOC )
	{
		DocGivenMoney( uiMoneyAmount, pQuoteValue );
		return( TRUE );
	}

	return( FALSE );
}

BOOLEAN VRRolesConsiderMoney( ProfileID ubNPC, UINT32 uiMoneyAmount, INT16 sRecordAction, UINT8 ubRecordFound, UINT8* pubQuoteNum )
{
	if ( ubNPC == VR_CALU )
	{
		CaluGivenMoney( uiMoneyAmount, pubQuoteNum );
		return( TRUE );
	}

	if ( ubNPC == VR_DOC )
	{
		DocConsidersMoney( uiMoneyAmount, sRecordAction, ubRecordFound, pubQuoteNum );
		return( TRUE );
	}

	return( VRConmanConsiderMoney( ubNPC, uiMoneyAmount, ubRecordFound, pubQuoteNum ) );
}

BOOLEAN VRRolesNPCSystemEvent( UINT32 uiEvent )
{
	if ( uiEvent == VR_FACT_24_HOURS_SINCE_PACOS_RESCUED )
	{
		SetFactTrue( VR_FACT_24_HOURS_SINCE_PACOS_RESCUED );
		return( TRUE );
	}

	if ( uiEvent == NPC_SYSTEM_EVENT_ACTION_PARAM_BONUS + VR_NPC_ACTION_ADD_PACOS_TO_WORLD )
	{
		// the boy moves on, unless he is dead, escorted or no longer in hiding
		if ( gMercProfiles[ VR_PACOS ].bMercStatus != MERC_IS_DEAD && !CheckFact( VR_FACT_PACOS_ESCORTED, 0 ) && PacosIsInHiding() )
		{
			if ( FindSoldierByProfileID( VR_PACOS, FALSE ) )
			{
				// the player is looking at him: try again in an hour
				AddSameDayStrategicEvent( EVENT_SET_BY_NPC_SYSTEM, GetWorldMinutesInDay() + 60, uiEvent );
			}
			else
			{
				PutPacosIn( gModSettings.ubJoeyAlternateSectorX, gModSettings.ubJoeyAlternateSectorY, gModSettings.ubJoeyAlternateSectorZ );
			}
		}
		return( TRUE );
	}

	return( FALSE );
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
			// as 1.13 asks for its Daryl, in V:R's words: "Agree to assist <name>?"
			CHAR16 zPrompt[ 256 ];
			swprintf( zPrompt, 256, VRText( VR_TEXT_ASSIST_PROMPT ), gMercProfiles[ ubTargetNPC ].zNickname );
			DeleteTalkingMenu();
			DoMessageBox( MSG_BOX_BASIC_STYLE, zPrompt, GAME_SCREEN, (UINT8)MSG_BOX_FLAG_YESNO, MarryDickAnswered, NULL );
			return( TRUE );
		}

		case VR_NPC_ACTION_HAVE_MARRIED_NPC_LEAVE_TEAM:
			MarryOffTheMerc();
			return( TRUE );

		case VR_NPC_ACTION_ADD_PACOS_TO_WORLD:
			// the boy goes into hiding; three days later he moves on (VRRolesNPCSystemEvent)
			PutPacosIn( gModSettings.ubJoeyPrimarySectorX, gModSettings.ubJoeyPrimarySectorY, gModSettings.ubJoeyPrimarySectorZ );
			AddFutureDayStrategicEvent( EVENT_SET_BY_NPC_SYSTEM, GetWorldMinutesInDay(),
				NPC_SYSTEM_EVENT_ACTION_PARAM_BONUS + VR_NPC_ACTION_ADD_PACOS_TO_WORLD, PACOS_DAYS_IN_HIDING );
			return( TRUE );

		case VR_NPC_ACTION_MANUEL_DIES:
		{
			SOLDIERTYPE* pManuel = FindSoldierByProfileID( VR_MANUEL, FALSE );
			if ( pManuel )
			{
				DeleteTalkingMenu();
				pManuel->EVENT_SoldierGotHit( 1, 100, 10, pManuel->ubDirection, 320, NOBODY, FIRE_WEAPON_NO_SPECIAL, AIM_SHOT_TORSO, 0, NOWHERE );
			}
			return( TRUE );
		}

		case VR_NPC_ACTION_24_HOURS_SINCE_PACOS_RESCUED:
			AddFutureDayStrategicEvent( EVENT_SET_BY_NPC_SYSTEM, GetWorldMinutesInDay(), VR_FACT_24_HOURS_SINCE_PACOS_RESCUED, 1 );
			return( TRUE );
	}

	return( FALSE );
}
