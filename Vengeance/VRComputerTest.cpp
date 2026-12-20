#include "types.h"
#include "VRComputerTest.h"
#include "Overhead.h"
#include "Soldier Control.h"
#include "Handle Items.h"
#include "Structure Internals.h"
#include "Structure Wrap.h"
#include "LuaInitNPCs.h"
#include "Soldier Profile.h"
#include "Isometric Utils.h"
#include "tiledef.h"
#include "worlddef.h"
#include "Tactical Save.h"
#include "Map Information.h"
#include "Render Fun.h"
#include "strategicmap.h"
#include "strategic.h"
#include "Campaign Types.h"
#include "Queen Command.h"
#include "Strategic Movement.h"
#include "Assignments.h"
#include "mapscreen.h"
#include "Map Screen Interface Map.h"
#include "screenids.h"
#include "jascreens.h"
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <stdlib.h>

extern INT32 iCurrentMapSectorZ;

static const char* ActionName( UINT16 usAction )
{
	switch ( usAction )
	{
		case INTERACTIVE_STRUCTURE_HACKABLE:	return( "hacking" );
		case INTERACTIVE_STRUCTURE_READFILE:	return( "reading" );
	}
	return( "another action" );
}

// What a click on the tile offers, and with a skill (0 or more) the end of the finished hack or read: what
// SOLDIERTYPE::UpdateMultiTurnAction does after a hack and DoInteractiveAction after a read.
static void Use( INT32 iTile, INT32 iSkill, VRComputerLog Log )
{
	if ( !gfWorldLoaded || TileIsOutOfBounds( iTile ) )
	{
		Log( "COMPUTER %d: FAULT, no map is loaded or no such tile", iTile );
		return;
	}

	UINT16 usRow = 0;
	const UINT16 usAction = InteractiveActionPossibleAtGridNo( iTile, 0, usRow );
	if ( usAction == INTERACTIVE_STRUCTURE_NO_ACTION )
	{
		Log( "COMPUTER %d: room %u, NO ACTION", iTile, (UINT32)gusWorldRoomInfo[ iTile ] );
		return;
	}
	const INTERACTIVE_STRUCTURE& row = gInteractiveStructure[ usRow ];
	const BOOLEAN fOwnTile = std::find( row.gridnovector.begin(), row.gridnovector.end(), iTile ) != row.gridnovector.end();
	Log( "COMPUTER %d: room %u, %s by row %u of the table (%s), file %s, difficulty %d, script action %d", iTile,
		(UINT32)gusWorldRoomInfo[ iTile ], ActionName( usAction ), (UINT32)usRow,
		fOwnTile ? "this tile" : ( row.sector >= 0 ? "the sector" : "everywhere" ), row.szTileSetName, row.difficulty, row.luaactionid );
	if ( iSkill < 0 )
		return;

	SOLDIERTYPE* pMerc = NULL;
	for ( SoldierID id = gTacticalStatus.Team[ gbPlayerNum ].bFirstID; id <= gTacticalStatus.Team[ gbPlayerNum ].bLastID && !pMerc; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( pSoldier && pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife >= OKLIFE && !( pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
			pMerc = pSoldier;
	}
	if ( !pMerc )
	{
		Log( "COMPUTER %d: FAULT, no merc in the sector", iTile );
		return;
	}
	if ( row.luaactionid < 0 )
	{
		DoInteractiveActionDefaultResult( iTile, pMerc->ubID, iSkill >= row.difficulty );
		Log( "COMPUTER %d: skill %d, the ordinary answer", iTile, iSkill );
		return;
	}
	LuaHandleInteractiveActionResult( gWorldSectorX, gWorldSectorY, gbWorldSectorZ, iTile, 0, pMerc->ubID, usAction, row.luaactionid, row.difficulty,
		(UINT16)iSkill );
	Log( "COMPUTER %d: skill %d, the script ran for action %d", iTile, iSkill, row.luaactionid );
}

// Forced, on the strategic map: the squads that stand in a sector are on one of its lower levels, each merc on a free
// tile near the given one, and the army has nobody there. ESC then enters it.
static void Below( INT32 iColumn, INT32 iRow, INT32 iLevel, INT32 iTile, VRComputerLog Log )
{
	UNDERGROUND_SECTORINFO* pBelow = FindUnderGroundSector( (INT16)iColumn, (INT16)iRow, (UINT8)iLevel );
	if ( guiCurrentScreen != MAP_SCREEN || iLevel < 1 || !pBelow )
	{
		Log( "COMPUTER below: FAULT, needs the strategic map and a sector with that level" );
		return;
	}
	std::vector<UINT8> groups;
	for ( SoldierID id = gTacticalStatus.Team[ gbPlayerNum ].bFirstID; id <= gTacticalStatus.Team[ gbPlayerNum ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( !pSoldier || !pSoldier->bActive || pSoldier->bAssignment >= ON_DUTY || !pSoldier->ubGroupID || pSoldier->flags.fBetweenSectors ||
			 ( pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) || pSoldier->sSectorX != iColumn || pSoldier->sSectorY != iRow || pSoldier->bSectorZ != 0 )
			continue;
		pSoldier->ubStrategicInsertionCode = INSERTION_CODE_GRIDNO;
		pSoldier->usStrategicInsertionData = iTile;
		if ( std::find( groups.begin(), groups.end(), pSoldier->ubGroupID ) == groups.end() )
			groups.push_back( pSoldier->ubGroupID );
	}
	if ( groups.empty() )
	{
		Log( "COMPUTER below: FAULT, no squad in that sector" );
		return;
	}
	const INT32 iArmy = pBelow->ubNumAdmins + pBelow->ubNumTroops + pBelow->ubNumElites;
	pBelow->ubNumAdmins = pBelow->ubNumTroops = pBelow->ubNumElites = 0;
	pBelow->ubNumTanks = pBelow->ubNumJeeps = pBelow->ubNumRobots = 0;
	for ( size_t i = 0; i < groups.size(); ++i )
		SetGroupSectorValue( (INT16)iColumn, (INT16)iRow, (INT16)iLevel, groups[ i ] );
	CheckAndHandleUnloadingOfCurrentWorld();
	ChangeSelectedMapSector( (INT16)iColumn, (INT16)iRow, (INT8)iLevel );
	Log( "COMPUTER below: %d squads on level %d of column %d, row %d; %d soldiers of the army taken away; chosen on the map: level %d",
		(INT32)groups.size(), iLevel, iColumn, iRow, iArmy, iCurrentMapSectorZ );
}

void VRComputerTest( const char* szLine, VRComputerLog Log )
{
	std::vector<std::string> words;
	std::istringstream line( szLine ? szLine : "" );
	for ( std::string word; line >> word; )
		words.push_back( word );

	if ( words.size() == 5 && words[ 0 ] == "below" )
		Below( atoi( words[ 1 ].c_str() ), atoi( words[ 2 ].c_str() ), atoi( words[ 3 ].c_str() ), atoi( words[ 4 ].c_str() ), Log );
	else if ( words.size() == 1 || words.size() == 2 )
		Use( atoi( words[ 0 ].c_str() ), words.size() == 2 ? atoi( words[ 1 ].c_str() ) : -1, Log );
	else
		Log( "COMPUTER: FAULT, not understood: %s", szLine ? szLine : "" );
}
