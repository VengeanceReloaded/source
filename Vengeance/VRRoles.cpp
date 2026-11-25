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

BOOLEAN VRRolesDoAction( ProfileID ubTargetNPC, UINT16 usActionCode )
{
	(void)ubTargetNPC;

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
	}

	return( FALSE );
}
