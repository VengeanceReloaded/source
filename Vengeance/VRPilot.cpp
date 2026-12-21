#include "VRPilot.h"
#include "VRDriving.h"
#include "VRTraits.h"
#include "VRText.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Soldier macros.h"
#include "Vehicles.h"
#include "Map Screen Helicopter.h"
#include "Assignments.h"
#include "Overhead.h"
#include "strategicmap.h"
#include "strategic.h"
#include "Strategic Movement.h"
#include "Campaign Types.h"
#include "Dialogue Control.h"
#include "Drugs And Alcohol.h"
#include "Game Clock.h"
#include "LaptopSave.h"
#include "finances.h"
#include "message.h"
#include "Font Control.h"
#include "Sound Control.h"
#include "random.h"
#include "MessageBoxScreen.h"
#include "Quests.h"
#include "Isometric Utils.h"
#include <vector>
#include <wchar.h>

void MakeHeliReturnToBase( UINT8 ubReturnReason );	// Strategic/Map Screen Helicopter.cpp
extern INT32 iRefuelHeliGridNo[ MAX_NUMBER_OF_REFUEL_SITES ];	// same file: where the helicopter is drawn

// that file's reasons for flying back to base
#define RETURN_REASON_NONE		0
#define RETURN_REASON_DAMAGE	2

// per cent, per sector
#define DRUNK_PILOT_CRASH_CHANCE	33

// how near Skyrider must come to the helicopter, and his NPC lines then (script record 15)
#define SKYRIDER_ARRIVAL_DISTANCE		11
#define SKYRIDER_ARRIVAL_FIRST_QUOTE	15
#define SKYRIDER_ARRIVAL_QUOTES			5

// when talked to later beside the helicopter (script record 17)
#define SKYRIDER_SHOW_ME_QUOTE			37

// --- who flies

static BOOLEAN HelicopterExists( void )
{
	return( iHelicopterVehicleId >= 0 && iHelicopterVehicleId < ubNumberOfVehicles && pVehicleList[ iHelicopterVehicleId ].fValid );
}

SOLDIERTYPE* VRHelicopterPilot( void )
{
	if ( !HelicopterExists() )
		return( NULL );

	SoldierID driver = pVehicleList[ iHelicopterVehicleId ].ubDriver;
	if ( driver == NOBODY )
		return( NULL );

	SOLDIERTYPE* pPilot = driver;
	if ( !pPilot->bActive || pPilot->bAssignment != VEHICLE || pPilot->iVehicleId != iHelicopterVehicleId )
		return( NULL );
	if ( pPilot->stats.bLife < OKLIFE || VRPilotLevel( pPilot ) == 0 )
		return( NULL );

	return( pPilot );
}

ProfileID VRPilotProfile( void )
{
	const SOLDIERTYPE* pPilot = VRHelicopterPilot();
	return( pPilot ? pPilot->ubProfile : (ProfileID)SKYRIDER );
}

BOOLEAN VRMayFlyHelicopter( SOLDIERTYPE* pSoldier, BOOLEAN fIgnoreAsleep )
{
	if ( VRPilotLevel( pSoldier ) == 0 )
		return( FALSE );
	if ( !fIgnoreAsleep && pSoldier->flags.fMercAsleep )
		return( FALSE );
	if ( ( pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) || AM_A_ROBOT( pSoldier ) || AM_AN_EPC( pSoldier ) )
		return( FALSE );
	if ( pSoldier->stats.bLife < OKLIFE || pSoldier->bBreathMax <= BREATHMAX_ABSOLUTE_MINIMUM )
		return( FALSE );

	return( TRUE );
}

BOOLEAN VRPilotIsFlying( SOLDIERTYPE* pSoldier )
{
	return( fHelicopterIsAirBorne && pSoldier != NULL && pSoldier == VRHelicopterPilot() );
}

BOOLEAN VRHelicopterNeedsNoSkyrider( void )
{
	return( TRUE );
}

BOOLEAN VRSkyriderCanTalk( void )
{
	return( fSkyRiderAvailable && gMercProfiles[ SKYRIDER ].bLife > OKLIFE &&
			( gMercProfiles[ SKYRIDER ].ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED ) != 0 );
}

static INT32 FlyingSkill( const SOLDIERTYPE* pPilot )
{
	if ( !pPilot || pPilot->ubProfile == NO_PROFILE )
		return( 0 );

	return( ProfileHasSkillTrait( pPilot->ubProfile, PILOT_NT ) );
}


static void Message( VRTextId id )
{
	ScreenMsg( FONT_MCOLOR_DKRED, MSG_INTERFACE, L"%s", VRText( id ) );
}

static void MessageAbout( VRTextId id, ProfileID usProfile )
{
	CHAR16 sString[ 320 ];
	swprintf( sString, 320, VRText( id ), gMercProfiles[ usProfile ].zNickname );
	ScreenMsg( FONT_MCOLOR_DKRED, MSG_INTERFACE, L"%s", sString );
}

static void MessageAboutMoney( VRTextId id, ProfileID usProfile, INT32 iAmount )
{
	CHAR16 sString[ 320 ];
	swprintf( sString, 320, VRText( id ), gMercProfiles[ usProfile ].zNickname, iAmount );
	ScreenMsg( FONT_MCOLOR_DKRED, MSG_INTERFACE, L"%s", sString );
}

static void Box( VRTextId id )
{
	CHAR16 sString[ 320 ];
	wcsncpy( sString, VRText( id ), 319 );
	sString[ 319 ] = 0;
	DoScreenIndependantMessageBox( sString, MSG_BOX_FLAG_OK, NULL );
}

STR16 VRHelicopterText( UINT32 uiSkyriderTextIndex, STR16 szDefault )
{
	switch ( uiSkyriderTextIndex )
	{
		case 5:		return( const_cast<STR16>( VRText( VR_TEXT_HELI_READY ) ) );
		case 6:		return( const_cast<STR16>( VRText( VR_TEXT_HELI_NO_PASSENGERS ) ) );
	}
	return( szDefault );
}

// --- whose helicopter it is

void VRHelicopterHomeSector( INT16* psX, INT16* psY )
{
	// where 1.13 draws it before the service has started
	*psX = sRefuelSectorX[ DRASSEN_REFUELING_SITE ];
	*psY = sRefuelSectorY[ DRASSEN_REFUELING_SITE ];
}

void VRTakeOverHelicopter( void )
{
	// taken over already, even if shot down since
	if ( fSkyRiderSetUp || fHelicopterDestroyed )
		return;

	INT16 sX = 0, sY = 0;
	VRHelicopterHomeSector( &sX, &sY );
	if ( sX < 1 || sX > 16 || sY < 1 || sY > 16 )
		return;
	if ( StrategicMap[ CALCULATE_STRATEGIC_INDEX( sX, sY ) ].fEnemyControlled )
		return;

	// 1.13's own start of the service
	SetUpHelicopterForPlayer( sX, sY, SKYRIDER, HELICOPTER );

	CHAR16 sSector[ 16 ];
	CHAR16 sString[ 320 ];
	GetShortSectorString( sX, sY, sSector );
	swprintf( sString, 320, VRText( VR_TEXT_HELI_TAKEN_OVER ), sSector );
	ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, L"%s", sString );
}

// --- what the pilot may not do in the air

BOOLEAN VRPilotCannotBeReassigned( SOLDIERTYPE* pSoldier, BOOLEAN fTellPlayer )
{
	if ( !VRPilotIsFlying( pSoldier ) )
		return( FALSE );

	if ( fTellPlayer )
		Box( VR_TEXT_HELI_PILOT_IN_AIR );
	return( TRUE );
}

BOOLEAN VRPilotCannotSleep( SOLDIERTYPE* pSoldier, BOOLEAN fExplainWhyNot )
{
	if ( !VRPilotIsFlying( pSoldier ) )
		return( FALSE );

	if ( fExplainWhyNot )
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, L"%s", VRText( VR_TEXT_PILOT_SLEEP_IN_AIR ) );
	return( TRUE );
}

void VRPilotIsLeavingTheTeam( SOLDIERTYPE* pSoldier )
{
	// he will not jump out: the helicopter takes him back to base
	if ( VRPilotIsFlying( pSoldier ) )
		MakeHeliReturnToBase( RETURN_REASON_NONE );
}

static BOOLEAN gfPilotGetsOutToo = FALSE;

BOOLEAN VRPilotStaysAboard( SOLDIERTYPE* pSoldier )
{
	return( !gfPilotGetsOutToo && pSoldier != NULL && pSoldier == VRHelicopterPilot() );
}

BOOLEAN VRPilotCannotGetOut( SOLDIERTYPE* pSoldier )
{
	return( !gfPilotGetsOutToo && VRPilotIsFlying( pSoldier ) );
}

UINT8 VRMoveAllOutOfHelicopter( void )
{
	gfPilotGetsOutToo = TRUE;
	const UINT8 ubGroup = MoveAllInHelicopterToFootMovementGroup();
	gfPilotGetsOutToo = FALSE;
	return( ubGroup );
}

// --- speech

struct PilotLine
{
	ProfileID	usProfile;
	UINT16		usQuote;
};

static std::vector<PilotLine> gWaitingLines;

// whose line, being spoken now, comes from his NPC-style set
static ProfileID gusNPCSetSpeaker = NO_PROFILE;

// for tests: queued lines that have begun
static std::vector<PilotLine> gSpokenLines;

// for tests: every line begun, by anyone
struct AnyLine
{
	ProfileID	usProfile;
	UINT16		usQuote;
	UINT8		ubUIHandlerID;
};
static std::vector<AnyLine> gAllLines;

static BOOLEAN Say( SOLDIERTYPE* pSpeaker, UINT16 usQuoteNum )
{
	// lines from an emptied queue must not pile up
	if ( gWaitingLines.size() >= 8 )
		gWaitingLines.erase( gWaitingLines.begin() );

	const PilotLine line = { pSpeaker->ubProfile, usQuoteNum };
	gWaitingLines.push_back( line );

	if ( TacticalCharacterDialogue( pSpeaker, usQuoteNum ) )
		return( TRUE );

	gWaitingLines.pop_back();
	return( FALSE );
}

BOOLEAN VRPilotSpeaks( UINT16 usQuoteNum, BOOLEAN* pfSaid )
{
	// nobody at the controls: Skyrider, if on the team
	SOLDIERTYPE* pSpeaker = VRHelicopterPilot();
	if ( !pSpeaker )
		pSpeaker = FindSoldierByProfileID( SKYRIDER, TRUE );

	*pfSaid = pSpeaker ? Say( pSpeaker, usQuoteNum ) : FALSE;
	return( TRUE );
}

BOOLEAN VRTeamMemberSaysNPCLine( SOLDIERTYPE* pSpeaker, UINT16 usQuoteNum )
{
	return( pSpeaker != NULL && pSpeaker->ubProfile != NO_PROFILE && Say( pSpeaker, usQuoteNum ) );
}

BOOLEAN VRTeamNPCLineWaits( ProfileID usProfile, UINT16 usQuoteNum )
{
	for ( size_t i = 0; i < gWaitingLines.size(); ++i )
	{
		if ( gWaitingLines[ i ].usProfile == usProfile && gWaitingLines[ i ].usQuote == usQuoteNum )
			return( TRUE );
	}
	return( FALSE );
}

void VRDialogueStarts( ProfileID usProfile, UINT16 usQuoteNum, UINT8 ubUIHandlerID )
{
	gusNPCSetSpeaker = NO_PROFILE;

	if ( gAllLines.size() >= 32 )
		gAllLines.erase( gAllLines.begin() );
	const AnyLine any = { usProfile, usQuoteNum, ubUIHandlerID };
	gAllLines.push_back( any );

	for ( size_t i = 0; i < gWaitingLines.size(); ++i )
	{
		if ( gWaitingLines[ i ].usProfile == usProfile && gWaitingLines[ i ].usQuote == usQuoteNum )
		{
			if ( gSpokenLines.size() >= 16 )
				gSpokenLines.erase( gSpokenLines.begin() );
			gSpokenLines.push_back( gWaitingLines[ i ] );

			gWaitingLines.erase( gWaitingLines.begin() + i );
			gusNPCSetSpeaker = usProfile;
			return;
		}
	}

	// A line with its own face beside the map is an NPC line even after he has joined: Skyrider's monologues.
	if ( ubUIHandlerID == DIALOGUE_EXTERNAL_NPC_UI )
		gusNPCSetSpeaker = usProfile;
}

BOOLEAN VRSpeaksFromNPCSet( ProfileID usProfile )
{
	return( usProfile != NO_PROFILE && usProfile == gusNPCSetSpeaker );
}

static void PilotSays( UINT16 usQuoteNum )
{
	BOOLEAN fSaid = FALSE;
	VRPilotSpeaks( usQuoteNum, &fSaid );
}

INT32 VRSpokenTeamLines( INT32 iPlace, ProfileID* pusProfile, UINT16* pusQuote )
{
	if ( iPlace >= 0 && iPlace < (INT32)gSpokenLines.size() )
	{
		*pusProfile = gSpokenLines[ iPlace ].usProfile;
		*pusQuote = gSpokenLines[ iPlace ].usQuote;
	}
	return( (INT32)gSpokenLines.size() );
}

INT32 VRSpokenLines( INT32 iPlace, ProfileID* pusProfile, UINT16* pusQuote, UINT8* pubUIHandlerID )
{
	if ( iPlace >= 0 && iPlace < (INT32)gAllLines.size() )
	{
		*pusProfile = gAllLines[ iPlace ].usProfile;
		*pusQuote = gAllLines[ iPlace ].usQuote;
		*pubUIHandlerID = gAllLines[ iPlace ].ubUIHandlerID;
	}
	return( (INT32)gAllLines.size() );
}

// --- Skyrider comes to his helicopter

// The helicopter's tile, if it is on the ground in the loaded sector.
static BOOLEAN HelicopterStandsHere( INT32* piGridNo )
{
	if ( gbWorldSectorZ != 0 || fHelicopterDestroyed || fHelicopterIsAirBorne )
		return( FALSE );

	// taken over: where it landed; before that: where it waits
	INT16 sX = 0, sY = 0;
	if ( fSkyRiderSetUp && HelicopterExists() )
	{
		sX = pVehicleList[ iHelicopterVehicleId ].sSectorX;
		sY = pVehicleList[ iHelicopterVehicleId ].sSectorY;
	}
	else
	{
		VRHelicopterHomeSector( &sX, &sY );
	}
	if ( sX != gWorldSectorX || sY != gWorldSectorY )
		return( FALSE );

	for ( UINT8 ubSite = 0; ubSite < NUMBER_OF_REFUEL_SITES; ++ubSite )
	{
		if ( sRefuelSectorX[ ubSite ] == sX && sRefuelSectorY[ ubSite ] == sY && iRefuelHeliGridNo[ ubSite ] > 0 )
		{
			*piGridNo = iRefuelHeliGridNo[ ubSite ];
			return( TRUE );
		}
	}
	return( FALSE );
}

void VRSoldierReachedTile( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->ubProfile != SKYRIDER || pSoldier->bTeam != gbPlayerNum || AM_AN_EPC( pSoldier ) )
		return;
	if ( CheckFact( FACT_SKYRIDER_CLOSE_TO_CHOPPER, SKYRIDER ) )
		return;

	INT32 iHelicopterGridNo = 0;
	if ( !HelicopterStandsHere( &iHelicopterGridNo ) )
		return;
	if ( PythSpacesAway( pSoldier->sGridNo, iHelicopterGridNo ) >= SKYRIDER_ARRIVAL_DISTANCE )
		return;

	SetFactTrue( FACT_SKYRIDER_CLOSE_TO_CHOPPER );
	SetFactTrue( FACT_CONVO_SKYRIDER_1 );

	pSoldier->EVENT_StopMerc( pSoldier->sGridNo, pSoldier->ubDirection );

	for ( UINT16 usQuote = 0; usQuote < SKYRIDER_ARRIVAL_QUOTES; ++usQuote )
		Say( pSoldier, (UINT16)( SKYRIDER_ARRIVAL_FIRST_QUOTE + usQuote ) );
}

BOOLEAN VRTeammateTalkedTo( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->ubProfile != SKYRIDER )
		return( FALSE );

	INT32 iHelicopterGridNo = 0;
	if ( !CheckFact( FACT_CONVO_SKYRIDER_1, SKYRIDER ) || !HelicopterStandsHere( &iHelicopterGridNo ) )
		return( FALSE );

	// (the game does not repeat the last line, so asking twice in a row gets one answer)
	Say( pSoldier, SKYRIDER_SHOW_ME_QUOTE );
	return( TRUE );
}

// --- flying

BOOLEAN VRPilotTakesDestination( void )
{
	SOLDIERTYPE* pPilot = VRHelicopterPilot();

	if ( !pPilot )
	{
		Box( VR_TEXT_HELI_NO_PILOT );
		return( FALSE );
	}

	// he flies nowhere while he is owed money
	if ( gMercProfiles[ pPilot->ubProfile ].iBalance < 0 )
	{
		PilotSays( OWED_MONEY_TO_SKYRIDER );
		return( FALSE );
	}

	SetMercAwake( pPilot, FALSE, FALSE );
	return( TRUE );
}

static void HelicopterGoesDown( void )
{
	PlayJA2StreamingSampleFromFile( "stsounds\\blah2.wav", RATE_11025, HIGHVOLUME, 1, MIDDLEPAN, NULL );
	SkyriderDestroyed();
}

// Why it was damaged, by the terrain below.
static void ExplainAccident( ProfileID usPilot, INT16 sX, INT16 sY )
{
	VRTextId id = VR_TEXT_ACCIDENT_WIND;

	if ( IsThisSectorASAMSector( sX, sY, 0 ) )
	{
		id = VR_TEXT_ACCIDENT_SAM;
	}
	else
	{
		switch ( SectorInfo[ SECTOR( sX, sY ) ].ubTraversability[ THROUGH_STRATEGIC_MOVE ] )
		{
			case TOWN:
			case FARMLAND:
			case FARMLAND_ROAD:
				id = VR_TEXT_ACCIDENT_ROOF;
				break;

			case SPARSE:
			case SPARSE_ROAD:
			case DENSE:
			case DENSE_ROAD:
			case TROPICS:
			case TROPICS_ROAD:
			case SWAMP:
			case SWAMP_ROAD:
				id = VR_TEXT_ACCIDENT_TREE;
				break;

			case SAND:
			case SAND_ROAD:
				id = VR_TEXT_ACCIDENT_DUNE;
				break;

			case WATER:
			case COASTAL:
			case NS_RIVER:
			case EW_RIVER:
				id = VR_TEXT_ACCIDENT_WATER;
				break;

			case HILLS:
			case HILLS_ROAD:
				id = VR_TEXT_ACCIDENT_PEAK;
				break;
		}
	}

	MessageAbout( id, usPilot );
}

// Also over friendly ground. TRUE if that was the end of the helicopter.
static BOOLEAN PilotDamagesHelicopter( SOLDIERTYPE* pPilot, INT16 sX, INT16 sY )
{
	const INT32 iSkill = FlyingSkill( pPilot );
	const UINT32 uiChance = ( iSkill >= 2 ) ? gVRSkillValues.ubPILAceAccidentChance : ( ( iSkill == 1 ) ? gVRSkillValues.ubPILFlyboyAccidentChance : 0 );
	const ProfileID usPilot = pPilot->ubProfile;

	if ( PreRandom( 100 ) >= uiChance )
		return( FALSE );

	++gubHelicopterHitsTaken;
	StopTimeCompression();

	if ( gubHelicopterHitsTaken == 1 )
	{
		PilotSays( HELI_TOOK_MINOR_DAMAGE );
	}
	else if ( gubHelicopterHitsTaken == 2 )
	{
		PilotSays( HELI_TOOK_MAJOR_DAMAGE );
		MakeHeliReturnToBase( RETURN_REASON_DAMAGE );
	}
	else
	{
		PilotSays( HELI_GOING_DOWN );
		HelicopterGoesDown();
		ExplainAccident( usPilot, sX, sY );
		return( TRUE );
	}

	ExplainAccident( usPilot, sX, sY );
	return( FALSE );
}

BOOLEAN VRHelicopterCrashesOnTheWay( INT16 sX, INT16 sY )
{
	if ( !HelicopterExists() )
		return( FALSE );

	SOLDIERTYPE* pPilot = VRHelicopterPilot();

	// Nobody at the controls: it comes down, unless flying home after its pilot was dismissed.
	if ( !pPilot )
	{
		if ( !fHelicopterIsAirBorne || fHeliReturnStraightToBase )
			return( FALSE );

		StopTimeCompression();
		HelicopterGoesDown();
		return( TRUE );
	}

	if ( PilotDamagesHelicopter( pPilot, sX, sY ) )
		return( TRUE );

	if ( !fHelicopterIsAirBorne )
		return( FALSE );

	const ProfileID usPilot = pPilot->ubProfile;

	if ( pPilot->bBreathMax < BREATHMAX_GOTTA_STOP_MOVING )
	{
		StopTimeCompression();
		PilotSays( HELI_GOING_DOWN );
		HelicopterGoesDown();
		MessageAbout( VR_TEXT_PILOT_EXHAUSTED, usPilot );
		return( TRUE );
	}

	const INT8 bDrunk = GetDrunkLevel( pPilot );
	if ( ( bDrunk == BORDERLINE || bDrunk == DRUNK || bDrunk == HUNGOVER ) && PreRandom( 100 ) < DRUNK_PILOT_CRASH_CHANCE )
	{
		StopTimeCompression();
		PilotSays( HELI_GOING_DOWN );
		HelicopterGoesDown();
		MessageAbout( VR_TEXT_PILOT_DRUNK, usPilot );
		return( TRUE );
	}

	return( FALSE );
}

UINT8 VRPilotNoticeChance( UINT8 ubNumEnemies, UINT8 ubUsual )
{
	const SOLDIERTYPE* pPilot = VRHelicopterPilot();

	if ( !pPilot )
		return( 0 );

	// 1.13's figure for Skyrider is the ace's
	if ( pPilot->ubProfile == SKYRIDER || FlyingSkill( pPilot ) >= 2 )
		return( (UINT8)__min( 100, ubNumEnemies + gVRSkillValues.ubPILAceNoticeEnemiesChance ) );
	if ( FlyingSkill( pPilot ) == 1 )
		return( (UINT8)__min( 100, ubNumEnemies + gVRSkillValues.ubPILFlyboyNoticeEnemiesChance ) );

	return( ubUsual );
}

BOOLEAN VRPilotDodgesMissile( void )
{
	const INT32 iSkill = FlyingSkill( VRHelicopterPilot() );
	const UINT32 uiChance = ( iSkill >= 2 ) ? gVRSkillValues.ubPILAceAvoidSAMChance : ( ( iSkill == 1 ) ? gVRSkillValues.ubPILFlyboyAvoidSAMChance : 0 );

	return( PreRandom( 100 ) < uiChance );
}


BOOLEAN VRPayPilotBill( void )
{
	const ProfileID usPilot = VRPilotProfile();

	// copy of 1.13's PaySkyriderBill, for whoever flew
	if ( iTotalAccumulatedCostByPlayer > 0 )
	{
		if ( LaptopSaveInfo.iCurrentBalance >= iTotalAccumulatedCostByPlayer )
		{
			AddTransactionToPlayersBook( PAYMENT_TO_NPC, usPilot, GetWorldTotalMin(), -iTotalAccumulatedCostByPlayer );
			MessageAboutMoney( VR_TEXT_PILOT_PAID, usPilot, iTotalAccumulatedCostByPlayer );
		}
		else
		{
			if ( LaptopSaveInfo.iCurrentBalance > 0 )
			{
				MessageAboutMoney( VR_TEXT_PILOT_PAID, usPilot, LaptopSaveInfo.iCurrentBalance );
				gMercProfiles[ usPilot ].iBalance = LaptopSaveInfo.iCurrentBalance - iTotalAccumulatedCostByPlayer;
				AddTransactionToPlayersBook( PAYMENT_TO_NPC, usPilot, GetWorldTotalMin(), -LaptopSaveInfo.iCurrentBalance );
			}
			else
			{
				gMercProfiles[ usPilot ].iBalance = -iTotalAccumulatedCostByPlayer;
			}

			PilotSays( OWED_MONEY_TO_SKYRIDER );
			MessageAboutMoney( VR_TEXT_PILOT_OWED, usPilot, -gMercProfiles[ usPilot ].iBalance );

			// all but the pilot, who flies it home
			MoveAllInHelicopterToFootMovementGroup();
			MakeHeliReturnToBase( RETURN_REASON_NONE );
		}

		iTotalAccumulatedCostByPlayer = 0;
	}

	return( TRUE );
}

BOOLEAN VRPayOffPilotDebts( void )
{
	// copy of 1.13's PayOffSkyriderDebtIfAny, for everyone who can fly
	for ( UINT32 uiProfile = 0; uiProfile < NUM_PROFILES; ++uiProfile )
	{
		if ( gMercProfiles[ uiProfile ].iBalance >= 0 || LaptopSaveInfo.iCurrentBalance <= 0 )
			continue;
		if ( uiProfile != SKYRIDER && ProfileHasSkillTrait( (INT32)uiProfile, PILOT_NT ) <= 0 )
			continue;

		const ProfileID usPilot = (ProfileID)uiProfile;
		const INT32 iPayAmount = __min( -gMercProfiles[ usPilot ].iBalance, LaptopSaveInfo.iCurrentBalance );

		gMercProfiles[ usPilot ].iBalance += iPayAmount;
		AddTransactionToPlayersBook( PAYMENT_TO_NPC, usPilot, GetWorldTotalMin(), -iPayAmount );
		MessageAboutMoney( VR_TEXT_PILOT_PAID, usPilot, iPayAmount );

		if ( gMercProfiles[ usPilot ].iBalance < 0 )
			MessageAboutMoney( VR_TEXT_PILOT_OWED, usPilot, -gMercProfiles[ usPilot ].iBalance );
	}

	return( TRUE );
}
