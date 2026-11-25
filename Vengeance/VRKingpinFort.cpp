#include "VRKingpinFort.h"
#include "VRCivGroups.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "opplist.h"
#include "Quests.h"
#include "strategicmap.h"
#include "Render Fun.h"
#include "Isometric Utils.h"

#define FORT_SECTOR_X	9
#define FORT_SECTOR_Y	MAP_ROW_O

static BOOLEAN FortIsLoaded( void )
{
	return( gWorldSectorX == FORT_SECTOR_X && gWorldSectorY == FORT_SECTOR_Y && gbWorldSectorZ == 0 );
}

static BOOLEAN IsOffLimits( INT32 sGridNo )
{
	UINT16 usRoom;
	return( FortIsLoaded() && InARoom( sGridNo, &usRoom ) );
}

static void TurnsOnThePlayer( SOLDIERTYPE* pGoon )
{
	MakeCivHostile( pGoon );
	if ( !( gTacticalStatus.uiFlags & INCOMBAT ) )
		EnterCombatMode( pGoon->bTeam );
}

void VRFortManSeesPlayer( SOLDIERTYPE* pViewer, SOLDIERTYPE* pSeen )
{
	if ( pViewer->bTeam != CIV_TEAM || pViewer->ubProfile != NO_PROFILE || pViewer->ubCivilianGroup != VR_KINGPIN_FORT_GROUP )
		return;

	// a group that is turning hostile anyway is 1.13's business
	if ( gTacticalStatus.fCivGroupHostile[ VR_KINGPIN_FORT_GROUP ] >= CIV_GROUP_WILL_BECOME_HOSTILE && pViewer->aiData.bNeutral )
		return;

	if ( pSeen->usSoldierFlagMask & ( SOLDIER_COVERT_CIV | SOLDIER_COVERT_SOLDIER ) )
		return;

	if ( IsOffLimits( pSeen->sGridNo ) )
		TurnsOnThePlayer( pViewer );
}

void VRFortDoorForced( SOLDIERTYPE* pSoldier )
{
	if ( !IsOffLimits( pSoldier->sGridNo ) )
		return;

	for ( SoldierID id = gTacticalStatus.Team[ CIV_TEAM ].bFirstID; id <= gTacticalStatus.Team[ CIV_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pGoon = id;
		if ( pGoon->ubCivilianGroup == VR_KINGPIN_FORT_GROUP && pGoon->bActive && pGoon->bInSector && pGoon->stats.bLife >= OKLIFE &&
			 pGoon->aiData.bOppList[ pSoldier->ubID ] == SEEN_CURRENTLY )
		{
			TurnsOnThePlayer( pGoon );
		}
	}
}

void VRFortWallDestroyed( INT32 sGridNo )
{
	UINT16 usRoom;

	if ( !FortIsLoaded() )
		return;

	// a wall stands on the edge of its room: on a tile of the room, or on the one north or west of it
	if ( InARoom( sGridNo, &usRoom ) || InARoom( sGridNo + DirectionInc( SOUTH ), &usRoom ) || InARoom( sGridNo + DirectionInc( EAST ), &usRoom ) )
		CivilianGroupChangesSides( VR_KINGPIN_FORT_GROUP );
}

BOOLEAN VRIsTouchyCivGroup( UINT8 ubCivilianGroup )
{
	return( ubCivilianGroup == VR_KINGPIN_FORT_GROUP );
}
