#include "VRDriving.h"
#include "VRTraits.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Soldier macros.h"
#include "Strategic Movement.h"
#include "Vehicles.h"
#include "Map Screen Helicopter.h"
#include "Assignments.h"
#include "Overhead.h"
#include "ScreenIds.h"
#include "jascreens.h"
#include "GameSettings.h"
#include "Interface.h"
#include "Campaign Types.h"

void SetDriver( INT32 iID, SoldierID ubID );	// Tactical/Vehicles.cpp

// ---------------------------------------------------------------------------------------
// What a driver is good for

static UINT8 DriverLevel( SOLDIERTYPE* pSoldier )
{
	return( (UINT8)NUM_SKILL_TRAITS( pSoldier, DRIVER_NT ) );
}

UINT8 VRPilotLevel( const SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->ubProfile == SKYRIDER )
		return( 2 );
	if ( pSoldier->ubProfile == NO_PROFILE )
		return( 0 );

	return( (UINT8)__min( 2, ProfileHasSkillTrait( pSoldier->ubProfile, PILOT_NT ) ) );
}

// The drivers' part of a faster journey, in per cent: only who is at the wheel and awake counts.
static INT32 DriversPercent( GROUP* pGroup )
{
	INT32 iDrivers = 0;

	if ( !pGroup || pGroup->usGroupTeam != OUR_TEAM )
		return( 0 );

	for ( PLAYERGROUP* pPlayer = pGroup->pPlayerList; pPlayer; pPlayer = pPlayer->next )
	{
		SOLDIERTYPE* pSoldier = pPlayer->pSoldier;
		if ( pSoldier && !pSoldier->flags.fMercAsleep && ( pSoldier->flags.uiStatusFlags & SOLDIER_DRIVER ) )
			iDrivers += DriverLevel( pSoldier );
	}

	iDrivers = __min( iDrivers, (INT32)gVRSkillValues.ubDRMaxBonusesToTravelSpeed );
	return( iDrivers * gVRSkillValues.ubDRGroupTimeSpentForTravellingVehicle );
}

BOOLEAN VRDriverAtTheWheel( GROUP* pGroup )
{
	return( DriversPercent( pGroup ) > 0 );
}

// The survivalists' part of a faster journey in a vehicle, in per cent, counted among
// the group's own passengers by 1.13's rule for a group on foot (GetSectorMvtTimeForGroup):
// everyone with the trait, awake or not, at most so many, with diminishing returns.
static FLOAT SurvivalistsPercent( GROUP* pGroup )
{
	FLOAT dSurvivalists = 0;

	if ( !pGroup || pGroup->usGroupTeam != OUR_TEAM || !gGameOptions.fNewTraitSystem )
		return( 0 );

	for ( PLAYERGROUP* pPlayer = pGroup->pPlayerList; pPlayer; pPlayer = pPlayer->next )
	{
		if ( pPlayer->pSoldier )
			dSurvivalists += NUM_SKILL_TRAITS( pPlayer->pSoldier, SURVIVAL_NT );
	}

	dSurvivalists = __min( (FLOAT)gSkillTraitValues.ubSVMaxBonusesToTravelSpeed, dSurvivalists );
	dSurvivalists = ( dSurvivalists * 2.5f ) / ( 1.0f + dSurvivalists * 1.5f );

	return( dSurvivalists * gSkillTraitValues.ubSVGroupTimeSpentForTravellingVehicle );
}

FLOAT VRSurvivalistsPercent( GROUP* pGroup )
{
	return( SurvivalistsPercent( pGroup ) );
}

INT16 VRVehicleTravelBackground( GROUP* pGroup, UINT16 usBackground )
{
	INT16 sBest = -20;
	BOOLEAN fAnyone = FALSE;

	if ( !pGroup || pGroup->usGroupTeam != OUR_TEAM || !gGameOptions.fNewTraitSystem )
		return( 0 );

	for ( PLAYERGROUP* pPlayer = pGroup->pPlayerList; pPlayer; pPlayer = pPlayer->next )
	{
		SOLDIERTYPE* pSoldier = pPlayer->pSoldier;
		if ( !pSoldier || ( pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
			continue;

		sBest = __max( sBest, pSoldier->GetBackgroundValue( usBackground ) );
		fAnyone = TRUE;
	}

	return( fAnyone ? sBest : 0 );
}

BOOLEAN VRVehicleBonusAboard( GROUP* pGroup )
{
	if ( !pGroup )
		return( FALSE );

	const UINT16 usBackground = ( pGroup->ubTransportationMask & AIR ) ? BG_TRAVEL_AIR : BG_TRAVEL_CAR;
	const BOOLEAN fVehicle = ( pGroup->ubTransportationMask & ( CAR | TRUCK | TRACKED | AIR ) ) != 0;

	return( DriversPercent( pGroup ) > 0 || SurvivalistsPercent( pGroup ) > 0 ||
		( fVehicle && VRVehicleTravelBackground( pGroup, usBackground ) != 0 ) );
}

INT32 VRVehicleTraverseTime( GROUP* pGroup, INT32 iTime )
{
	const FLOAT dSurvivalistsPercent = SurvivalistsPercent( pGroup );
	const FLOAT dDriversPercent = (FLOAT)DriversPercent( pGroup );
	const FLOAT dTime = (FLOAT)iTime;

	switch ( gVRSkillValues.ubDRStackableDriverAndRanger )
	{
		case 1:		// added
			return( (INT32)( dTime * ( 100 - dSurvivalistsPercent - dDriversPercent ) / 100 ) );

		case 2:		// multiplied
			return( (INT32)( dTime * ( 100 - dSurvivalistsPercent ) / 100 * ( 100 - dDriversPercent ) / 100 ) );
	}

	// the better of the two
	return( (INT32)( dTime * ( 100 - __max( dSurvivalistsPercent, dDriversPercent ) ) / 100 ) );
}

INT32 VRFuelPerMinute( GROUP* pGroup, INT32 iUsual )
{
	INT32 iDrivers = 0;

	if ( !pGroup )
		return( iUsual );

	// anyone awake with the trait, at the wheel or not
	for ( PLAYERGROUP* pPlayer = pGroup->pPlayerList; pPlayer; pPlayer = pPlayer->next )
	{
		SOLDIERTYPE* pSoldier = pPlayer->pSoldier;
		if ( pSoldier && !pSoldier->flags.fMercAsleep && !( pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
			iDrivers += DriverLevel( pSoldier );
	}

	iDrivers = __min( iDrivers, (INT32)gVRSkillValues.ubDRMaxSavedFuel );

	// the old executable could go below nothing here and fill the tank
	return( __max( 0, iUsual - iDrivers * gVRSkillValues.ubDRFuelSavedWhileTravellingVehicle ) );
}

// ---------------------------------------------------------------------------------------
// Who drives

// TRUE if this passenger could drive the vehicle if he had the driver's seat: 1.13's own conditions
// (CanSoldierDriveVehicle) without the one about the seat.
static BOOLEAN CouldDrive( SOLDIERTYPE* pSoldier, INT32 iVehicleId, BOOLEAN fIgnoreAsleep )
{
	if ( pSoldier->bAssignment != VEHICLE || pSoldier->iVehicleId != iVehicleId )
		return( FALSE );
	if ( iVehicleId == iHelicopterVehicleId && VRPilotLevel( pSoldier ) == 0 )
		return( FALSE );
	if ( !fIgnoreAsleep && pSoldier->flags.fMercAsleep )
		return( FALSE );
	if ( ( pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) || AM_A_ROBOT( pSoldier ) || AM_AN_EPC( pSoldier ) )
		return( FALSE );
	if ( pSoldier->stats.bLife < OKLIFE || pSoldier->bBreathMax <= BREATHMAX_ABSOLUTE_MINIMUM )
		return( FALSE );

	return( TRUE );
}

static INT32 SkillAtTheWheel( SOLDIERTYPE* pSoldier, INT32 iVehicleId )
{
	return( ( iVehicleId == iHelicopterVehicleId ) ? VRPilotLevel( pSoldier ) : DriverLevel( pSoldier ) );
}

// The helicopter has no driver's seat: the best pilot aboard is simply its driver. Whoever flies now
// keeps flying unless someone is better; someone asleep flies only if nobody awake can.
static void ChooseHelicopterPilot( INT32 iVehicleId )
{
	VEHICLETYPE& vehicle = pVehicleList[ iVehicleId ];
	const INT32 iSeats = gNewVehicle[ vehicle.ubVehicleType ].iNewSeatingCapacities;
	SOLDIERTYPE* pCurrent = ( vehicle.ubDriver != NOBODY ) ? (SOLDIERTYPE*)vehicle.ubDriver : NULL;
	SOLDIERTYPE* pBest = NULL;

	for ( INT32 iPass = 0; iPass < 2 && !pBest; ++iPass )
	{
		INT32 iBestSkill = 0;

		if ( pCurrent && CouldDrive( pCurrent, iVehicleId, iPass == 1 ) )
		{
			pBest = pCurrent;
			iBestSkill = VRPilotLevel( pCurrent );
		}
		for ( INT32 iSeat = 0; iSeat < iSeats; ++iSeat )
		{
			SOLDIERTYPE* pSoldier = vehicle.pPassengers[ iSeat ];
			if ( pSoldier && CouldDrive( pSoldier, iVehicleId, iPass == 1 ) && VRPilotLevel( pSoldier ) > iBestSkill )
			{
				pBest = pSoldier;
				iBestSkill = VRPilotLevel( pSoldier );
			}
		}
	}

	if ( pBest != pCurrent )
	{
		if ( pBest )
			SetDriver( iVehicleId, pBest->ubID );
		else
			SetDriver( iVehicleId, NOBODY );
	}
}

void VRSeatBestDriver( INT32 iVehicleId )
{
	if ( iVehicleId < 0 || iVehicleId >= ubNumberOfVehicles || !pVehicleList[ iVehicleId ].fValid )
		return;

	if ( iVehicleId == iHelicopterVehicleId )
	{
		ChooseHelicopterPilot( iVehicleId );
		return;
	}

	// in the tactical view the player seats his people himself
	if ( guiCurrentScreen == GAME_SCREEN )
		return;

	VEHICLETYPE& vehicle = pVehicleList[ iVehicleId ];
	const INT32 iSeats = gNewVehicle[ vehicle.ubVehicleType ].iNewSeatingCapacities;

	INT32 iDriversSeat = -1;
	for ( INT32 iSeat = 0; iSeat < iSeats; ++iSeat )
	{
		if ( gNewVehicle[ vehicle.ubVehicleType ].VehicleSeats[ iSeat ].fDriver )
		{
			iDriversSeat = iSeat;
			break;
		}
	}
	if ( iDriversSeat < 0 )
		return;

	// the best of those awake; if nobody awake can drive, the best of those asleep. Whoever has the
	// seat now keeps it unless someone is better.
	INT32 iBestSeat = -1;
	for ( INT32 iPass = 0; iPass < 2 && iBestSeat < 0; ++iPass )
	{
		INT32 iBestSkill = -1;
		for ( INT32 iStep = 0; iStep <= iSeats; ++iStep )
		{
			const INT32 iSeat = ( iStep == 0 ) ? iDriversSeat : iStep - 1;
			SOLDIERTYPE* pSoldier = vehicle.pPassengers[ iSeat ];

			if ( !pSoldier || ( iStep > 0 && iSeat == iDriversSeat ) )
				continue;
			if ( pSoldier->bTeam != gbPlayerNum )
				return;		// not the player's vehicle
			if ( !CouldDrive( pSoldier, iVehicleId, iPass == 1 ) )
				continue;

			const INT32 iSkill = SkillAtTheWheel( pSoldier, iVehicleId );
			if ( iSkill > iBestSkill )
			{
				iBestSkill = iSkill;
				iBestSeat = iSeat;
			}
		}
	}

	if ( iBestSeat < 0 || iBestSeat == iDriversSeat )
		return;

	SOLDIERTYPE* pBest = vehicle.pPassengers[ iBestSeat ];
	SOLDIERTYPE* pOther = vehicle.pPassengers[ iDriversSeat ];
	SOLDIERTYPE* pVehicleSoldier = GetSoldierStructureForVehicle( iVehicleId );

	if ( pVehicleSoldier )
	{
		// 1.13's own change of seats, which also puts the two where their seats are
		if ( pOther )
			SwapVehicleSeat( pVehicleSoldier, pBest, (UINT8)iDriversSeat );
		else
			ChangeVehicleSeat( pVehicleSoldier, pBest, (UINT8)iDriversSeat );
	}
	else
	{
		// a vehicle without a soldier of its own: nobody is placed inside it
		vehicle.pPassengers[ iDriversSeat ] = pBest;
		vehicle.pPassengers[ iBestSeat ] = pOther;
		SetDriver( iVehicleId, pBest->ubID );
	}
}

void VRDriverSleepsOrWakes( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->bAssignment == VEHICLE )
		VRSeatBestDriver( pSoldier->iVehicleId );
}
