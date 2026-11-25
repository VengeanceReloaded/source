#include "VRExec.h"
#include "VRProfiles.h"
#include "VRStoryNumbers.h"
#include "Soldier Profile.h"
#include "Soldier Control.h"
#include "Quests.h"
#include "Drugs And Alcohol.h"
#include "random.h"

// as for Larry
#define EXEC_FALLS_OFF_WAGON	LARRY_FALLS_OFF_WAGON
#define EXEC_AS_FAR_GONE_AS_IT_GETS	24

BOOLEAN VRIsRelapser( ProfileID profile )
{
	return( profile == VR_EXEC || profile == VR_EXEC_DRUNK );
}

ProfileID VRMercSwapPartner( ProfileID profile )
{
	if ( profile == VR_EXEC )
		return( VR_EXEC_DRUNK );
	if ( profile == VR_EXEC_DRUNK )
		return( VR_EXEC );

	return( NO_PROFILE );
}

ProfileID VRActiveHalf( ProfileID profile )
{
	if ( profile == VR_EXEC && CheckFact( VR_FACT_EXEC_CHANGED, 0 ) )
		return( VR_EXEC_DRUNK );
	if ( profile == VR_EXEC_DRUNK && !CheckFact( VR_FACT_EXEC_CHANGED, 0 ) )
		return( VR_EXEC );

	return( profile );
}

void VRProfileSwapped( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->ubProfile == VR_EXEC_DRUNK )
		SetFactTrue( VR_FACT_EXEC_CHANGED );
	else if ( pSoldier->ubProfile == VR_EXEC )
		SetFactFalse( VR_FACT_EXEC_CHANGED );
}

// How far gone he is, is kept in the sober profile, whichever he has now.
static void ExecTookMore( UINT16 usUpTo )
{
	INT8& bFarGone = gMercProfiles[ VR_EXEC ].bNPCData;

	bFarGone += (INT8)Random( usUpTo );
	bFarGone = __min( bFarGone, EXEC_AS_FAR_GONE_AS_IT_GETS );
	bFarGone = __max( bFarGone, EXEC_FALLS_OFF_WAGON );
}

static void ExecFallsOffTheWagon( SOLDIERTYPE* pSoldier )
{
	SwapToProfile( pSoldier, VR_EXEC_DRUNK );
	gMercProfiles[ VR_EXEC ].bNPCData = EXEC_FALLS_OFF_WAGON;
}

void VRRelapserTookDrugs( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->ubProfile == VR_EXEC )
		ExecFallsOffTheWagon( pSoldier );
	else if ( pSoldier->ubProfile == VR_EXEC_DRUNK )
		ExecTookMore( 5 );
}

void VRRelapserHourly( SOLDIERTYPE* pSoldier, BOOLEAN fTookDrugs, UINT16 usTemptation )
{
	if ( !VRIsRelapser( pSoldier->ubProfile ) )
		return;

	if ( fTookDrugs )
	{
		if ( pSoldier->ubProfile == VR_EXEC )
			ExecFallsOffTheWagon( pSoldier );
		else
			ExecTookMore( usTemptation );
	}
	else if ( pSoldier->ubProfile == VR_EXEC_DRUNK )
	{
		// nothing to be had this hour: a little less far gone, and in the end sober
		gMercProfiles[ VR_EXEC ].bNPCData -= (INT8)Random( 2 );
		if ( gMercProfiles[ VR_EXEC ].bNPCData <= 0 )
			SwapToProfile( pSoldier, VR_EXEC );
	}
}

void VRExecLeavesTeam( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->ubProfile == VR_EXEC_DRUNK )
		SwapToProfile( pSoldier, VR_EXEC );
}
