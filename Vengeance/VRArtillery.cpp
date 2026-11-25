#include "VRArtillery.h"
#include "VRStoryNumbers.h"
#include "Quests.h"
#include "history.h"
#include "Game Clock.h"
#include "strategicmap.h"
#include "Overhead.h"
#include "Handle Items.h"
#include "World Items.h"
#include "Items.h"
#include "Item Types.h"
#include "Weapons.h"
#include "physics.h"
#include "Map Information.h"
#include "Isometric Utils.h"
#include "message.h"
#include "Font Control.h"
#include "Text.h"
#include "GameSettings.h"
#include "random.h"

// What the old executable ordered each time: four tubes' worth of 120 shells, as
// 1.13 counts a militia strike; and what it fired when a wave's time was up.
#define ARTILLERY_TUBES					4
#define ARTILLERY_SHELLS_ORDERED		120
#define ARTILLERY_SHELLS_PER_WAVE		8
#define ARTILLERY_SPREAD_TILES			10
#define ARTILLERY_SHELL_ITEM			140		// 1.13's mortar HE shell
#define ARTILLERY_MAX_TARGETS			4

struct VRSupportSector
{
	INT16	sSectorX, sSectorY;
	UINT16	usFact;									// the support is there once this fact is set
	UINT8	ubNumTargets;
	INT32	sTargets[ ARTILLERY_MAX_TARGETS ];		// tiles of V:R's map of the sector
};

static const VRSupportSector gSupportSectors[] =
{
	{ 15, MAP_ROW_N, VR_FACT_MLRS_UNLOCKED, 4, { 11451, 9685, 9541, 8411 } },
	{ 16, MAP_ROW_N, VR_FACT_MLRS_UNLOCKED, 4, { 11316, 12225, 12247, 12843 } },
	{ 14, MAP_ROW_H, VR_FACT_SCUD_UNLOCKED, 1, { 20401 } },
	{ 14, MAP_ROW_I, VR_FACT_SCUD_UNLOCKED, 3, { 11426, 10469, 9992 } },
};
#define NUM_SUPPORT_SECTORS	( sizeof( gSupportSectors ) / sizeof( gSupportSectors[0] ) )

static UINT32 guiStrikesOrdered = 0;
static UINT32 guiShellsFired = 0;

// The loaded sector, if the allied artillery supports the player there now.
static const VRSupportSector* SupportedSector( void )
{
	if ( gbWorldSectorZ != 0 )
		return( NULL );

	for ( UINT32 i = 0; i < NUM_SUPPORT_SECTORS; ++i )
	{
		if ( gSupportSectors[i].sSectorX == gWorldSectorX && gSupportSectors[i].sSectorY == gWorldSectorY &&
			 CheckFact( gSupportSectors[i].usFact, NO_PROFILE ) )
			return( &gSupportSectors[i] );
	}

	return( NULL );
}

// Leaves timed shells at the map's north entry point, one object for each wave.
static void OrderStrike( void )
{
	INT32 sStartingGridNo = gMapInformation.sNorthGridNo;

	if ( TileIsOutOfBounds( sStartingGridNo ) )
	{
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, New113Message[ MSG113_INCORRECT_GRIDNO_ARTILLERY ] );
		return;
	}

	// 1.13's option says how many shells a "mortar point" is worth
	INT32 iShellsPerWave = gSkillTraitValues.usVOMortarShellDivisor * ARTILLERY_TUBES;
	INT32 iWaves = ( iShellsPerWave > 0 ) ? ARTILLERY_SHELLS_ORDERED / iShellsPerWave : 0;
	if ( iWaves < 1 )
	{
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, New113Message[ MSG113_NOT_ENOUGH_MORTAR_SHELLS ] );
		return;
	}

	OBJECTTYPE shell;
	CreateItem( ARTILLERY_SHELL_ITEM, 100, &shell );

	shell.fFlags |= OBJECT_ARMED_BOMB;
	shell[0]->data.misc.bDetonatorType = BOMB_TIMED;
	shell[0]->data.misc.usBombItem = shell.usItem;
	shell[0]->data.misc.ubBombOwner = 0;	// nobody: that is how the shells are told from a radio operator's
	shell[0]->data.ubWireNetworkFlag = ARTILLERY_STRIKE_COUNT_4;

	// one turn; two outside turn-based combat, as for 1.13's own strikes
	shell[0]->data.misc.bDelay = 1;
	if ( !( ( gTacticalStatus.uiFlags & TURNBASED ) && ( gTacticalStatus.uiFlags & INCOMBAT ) ) )
		shell[0]->data.misc.bDelay += 1;

	for ( INT32 i = 0; i < iWaves; ++i )
	{
		AddItemToPool( sStartingGridNo, &shell, HIDDEN_ITEM, 1, WORLD_ITEM_ARMED_BOMB, 0 );

		// 1.13's option: each wave a turn later
		if ( gSkillTraitValues.fROArtilleryDistributedOverTurns )
			shell[0]->data.misc.bDelay += 1;
	}

	++guiStrikesOrdered;
}

void VRArtilleryTeamTurnBegins( UINT8 ubTeam )
{
	(void)ubTeam;	// every team's turn, as in the old executable

	if ( SupportedSector() )
		OrderStrike();
}

BOOLEAN VRAlliedArtilleryFires( UINT16 usShellItem, BOOLEAN fHasOwner, INT32 sFromGridNo )
{
	const VRSupportSector* pSector = SupportedSector();

	if ( fHasOwner || !pSector )
		return( FALSE );

	INT32 sTarget = pSector->sTargets[ PreRandom( pSector->ubNumTargets ) ];

	for ( INT32 i = 0; i < ARTILLERY_SHELLS_PER_WAVE; ++i )
	{
		ArtilleryStrike( usShellItem, NOBODY, sFromGridNo, RandomGridFromRadius( sTarget, 1, ARTILLERY_SPREAD_TILES ) );
		++guiShellsFired;
	}

	return( TRUE );
}

void VRArtilleryItemMerged( UINT16 usResultingItem )
{
	if ( usResultingItem != VR_ITEM_SCUD_AUTHORISATION || CheckFact( VR_FACT_SCUD_UNLOCKED, NO_PROFILE ) )
		return;

	SetFactTrue( VR_FACT_SCUD_UNLOCKED );
	AddHistoryToPlayersLog( VR_HISTORY_SCUD_ACCESS, 0, GetWorldTotalMin(), gWorldSectorX, gWorldSectorY );
}

BOOLEAN VRArtilleryDoAction( ProfileID ubTargetNPC, UINT16 usActionCode )
{
	(void)ubTargetNPC;

	switch ( usActionCode )
	{
		case VR_NPC_ACTION_HISTORY_ENRICO:
			AddHistoryToPlayersLog( VR_HISTORY_ENRICO, 0, GetWorldTotalMin(), gWorldSectorX, gWorldSectorY );
			return( TRUE );

		case VR_NPC_ACTION_HISTORY_TRACONA_ACCESS:
			SetFactTrue( VR_FACT_MLRS_UNLOCKED );
			AddHistoryToPlayersLog( VR_HISTORY_TRACONA_ACCESS, 0, GetWorldTotalMin(), gWorldSectorX, gWorldSectorY );
			return( TRUE );
	}

	return( FALSE );
}

void VRArtilleryCounts( UINT32* puiStrikesOrdered, UINT32* puiShellsFired )
{
	*puiStrikesOrdered = guiStrikesOrdered;
	*puiShellsFired = guiShellsFired;
}
