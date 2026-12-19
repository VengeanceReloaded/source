#include "VRNewRules.h"
#include "VRStoryNumbers.h"
#include "email.h"
#include "Quests.h"
#include "GameSettings.h"
#include "Game Clock.h"
#include "Campaign Types.h"
#include "strategic.h"
#include "strategicmap.h"
#include "Strategic Town Loyalty.h"
#include "Assignments.h"
#include "Items.h"
#include "VRFacilities.h"
#include "mapscreen.h"

extern SECTOR_EXT_DATA SectorExternalData[ 256 ][ 4 ];

static BOOLEAN HoldsMine( void )
{
	for ( INT32 iSector = 0; iSector < 256; ++iSector )
		if ( SectorExternalData[ iSector ][ 0 ].maxworkers && !StrategicMap[ SECTOR_INFO_TO_STRATEGIC_INDEX( iSector ) ].fEnemyControlled )
			return( TRUE );
	return( FALSE );
}

static BOOLEAN CouldTrainMilitia( void )
{
	for ( INT32 iSector = 0; iSector < 256; ++iSector )
	{
		if ( StrategicMap[ SECTOR_INFO_TO_STRATEGIC_INDEX( iSector ) ].fEnemyControlled || !SectorInfo[ iSector ].fSurfaceWasEverPlayerControlled )
			continue;
		const UINT8 ubTown = GetTownIdForSector( SECTORX( iSector ), SECTORY( iSector ) );
		if ( ubTown != BLANK_SECTOR && gfMilitiaAllowedInTown[ ubTown ] && DoesTownHaveRatingToTrainMilitia( ubTown ) )
			return( TRUE );
	}
	return( FALSE );
}

static BOOLEAN HoldsFactory( void )
{
	for ( INT32 iSector = 0; iSector < 256; ++iSector )
	{
		if ( StrategicMap[ SECTOR_INFO_TO_STRATEGIC_INDEX( iSector ) ].fEnemyControlled || !SectorInfo[ iSector ].fSurfaceWasEverPlayerControlled )
			continue;
		for ( UINT16 usType = 0; usType < NUM_FACILITY_TYPES; ++usType )
			if ( gFacilityLocations[ iSector ][ usType ].fFacilityHere && VRProducesHere( usType, iSector ) )
				return( TRUE );
	}
	return( FALSE );
}

void VRNewRulesHourly( void )
{
	if ( gGameExternalOptions.fMineRequiresWorkers && !gubFact[ VR_FACT_TOLD_ABOUT_WORKERS ] && HoldsMine() )
	{
		gubFact[ VR_FACT_TOLD_ABOUT_WORKERS ] = TRUE;
		AddEmail( VR_EMAIL_MINE_WORKERS, VR_EMAIL_MINE_WORKERS_LENGTH, MAIL_ENRICO, GetWorldTotalMin(), -1, -1, TYPE_EMAIL_EMAIL_EDT );
	}
	if ( gGameExternalOptions.fMilitiaVolunteerPool && !gubFact[ VR_FACT_TOLD_ABOUT_VOLUNTEERS ] && CouldTrainMilitia() )
	{
		gubFact[ VR_FACT_TOLD_ABOUT_VOLUNTEERS ] = TRUE;
		AddEmail( VR_EMAIL_VOLUNTEERS, VR_EMAIL_VOLUNTEERS_LENGTH, MAIL_ENRICO, GetWorldTotalMin(), -1, -1, TYPE_EMAIL_EMAIL_EDT );
	}
	if ( gGameExternalOptions.fFactories && !gubFact[ VR_FACT_TOLD_ABOUT_FACTORIES ] && HoldsFactory() )
	{
		gubFact[ VR_FACT_TOLD_ABOUT_FACTORIES ] = TRUE;
		AddEmail( VR_EMAIL_FACTORIES, VR_EMAIL_FACTORIES_LENGTH, MAIL_ENRICO, GetWorldTotalMin(), -1, -1, TYPE_EMAIL_EMAIL_EDT );
	}
}
