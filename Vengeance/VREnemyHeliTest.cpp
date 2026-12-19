#include "VREnemyHeliTest.h"
#include "ASD.h"
#include "VREnemyHeli.h"
#include "GameSettings.h"
#include "Game Clock.h"
#include "Game Events.h"
#include "Game Event Hook.h"
#include "strategicmap.h"
#include "strategic.h"
#include "Campaign Types.h"
#include "Queen Command.h"
#include "Player Command.h"
#include "Map Information.h"
#include "PreBattle Interface.h"
#include "Overhead.h"
#include "Soldier Control.h"
#include "Soldier Init List.h"
#include "Isometric Utils.h"
#include "Render Fun.h"
#include "renderworld.h"
#include "worlddef.h"
#include "Explosion Control.h"
#include "Items.h"
#include <string>
#include <vector>
#include <sstream>
#include <stdlib.h>

// Strategic/ASD.cpp keeps these to itself
#define HELI_DESTROYED			0x00000001
#define HELI_GOTODESTINATION	0x00000002
#define HELI_KNOWNBYINTEL		0x00000004
#define HELI_KNOWNTOPLAYER		0x00000008
#define HELI_DROPTROOPS			0x00000010
#define HELI_REPAIRING			0x00000040
#define HELI_REFUELING			0x00000080
#define HELI_SHOTDOWN			0x00000100
#define HELI_CAPTURED			0x00000200
#define HELI_PARKING_PLACES		2
#define HELI_RUN_LIMIT			( 3 * 24 * 60 )		// "run" never moves the clock further than this many minutes
extern INT32 gASDResource[ ASD_RESOURCE_MAX ];
extern INT32 gASDResource_Ordered[ ASD_RESOURCE_MAX ];
extern UINT32 gASD_Flags;
extern UINT32 gEnemyHeliTravelTimePerSector;
extern UINT8 gEnemyHeliMaxTroops;

static std::vector<std::string> Words( const char* szLine )
{
	std::vector<std::string> words;
	std::istringstream in( szLine ? szLine : "" );
	std::string word;
	while ( in >> word )
		words.push_back( word );
	return( words );
}

static INT32 Number( const std::vector<std::string>& words, size_t i, INT32 iDefault )
{
	return( i < words.size() ? atoi( words[ i ].c_str() ) : iDefault );
}

static std::string SectorText( UINT8 ubSector )
{
	std::ostringstream out;
	out << (char)( 'A' + SECTORY( ubSector ) - 1 ) << (INT32)SECTORX( ubSector );
	return( out.str() );
}

static std::string HeliText( size_t i )
{
	const ENEMY_HELI& heli = gEnemyHeliVector[ i ];
	std::ostringstream out;
	out << "number " << i << " over " << SectorText( heli.sector_current ) << ", home " << SectorText( heli.sector_home );
	if ( heli.flagmask & HELI_GOTODESTINATION )
		out << ", on its way to " << SectorText( heli.sector_destination ) << " by " << SectorText( heli.sector_waypoint );
	out << ", hit points " << (INT32)heli.hp << ", fuel " << (INT32)heli.fuel << ", troops " << (INT32)heli.troopcount << ",";
	if ( heli.flagmask & HELI_DESTROYED )		out << " destroyed";
	if ( heli.flagmask & HELI_SHOTDOWN )		out << " shot-down";
	if ( heli.flagmask & HELI_CAPTURED )		out << " captured";
	if ( heli.flagmask & HELI_DROPTROOPS )		out << " to-drop-troops";
	if ( heli.flagmask & HELI_REPAIRING )		out << " repairing";
	if ( heli.flagmask & HELI_REFUELING )		out << " refuelling";
	if ( heli.flagmask & HELI_KNOWNBYINTEL )	out << " known-by-intel";
	if ( heli.flagmask & HELI_KNOWNTOPLAYER )	out << " known-to-the-player";
	return( out.str() );
}

static void Report( VREnemyHeliLog Log )
{
	const INT16 sX = gModSettings.usEnemyHeliBaseSectorX, sY = gModSettings.usEnemyHeliBaseSectorY;
	Log( "ARMYHELIS active %d, unlocked %d, ordered %d; money %d, fuel %d; base %c%d, the enemy's %d, parking tiles %d and %d; %d on the list (day %d %02d:%02d)",
		(INT32)( gGameExternalOptions.fASDActive && gGameExternalOptions.fEnemyHeliActive ), ( gASD_Flags & ASDFACT_HELI_UNLOCKED ) ? 1 : 0,
		gASDResource_Ordered[ ASD_HELI ], gASDResource[ ASD_MONEY ], gASDResource[ ASD_FUEL ], (char)( 'A' + sY - 1 ), (INT32)sX,
		(INT32)IsSectorEnemyControlled( sX, sY, 0 ), gModSettings.sEnemyHeliBaseParkGridno[ 0 ], gModSettings.sEnemyHeliBaseParkGridno[ 1 ],
		(INT32)gEnemyHeliVector.size(), (INT32)GetWorldDay(), (INT32)GetWorldHour(), (INT32)guiMin );
	const INT32 iBase = VREnemyHeliBase();
	Log( "ARMYHELIS base in use now: %s, meant for %d; fuel arrives %d", iBase == VR_NO_HELI_BASE ? "none" : SectorText( (UINT8)iBase ).c_str(),
		VREnemyHeliMax( iBase ), (INT32)VREnemyFuelArrives() );
	for ( size_t i = 0; i < gEnemyHeliVector.size(); ++i )
		Log( "ARMYHELIS %s", HeliText( i ).c_str() );
}

static BOOLEAN BaseIsLoaded( void )
{
	return( gfWorldLoaded && !gbWorldSectorZ && VREnemyHeliIsBase( SECTOR( gWorldSectorX, gWorldSectorY ) ) );
}

static void DrawIfLoaded( void )
{
	if ( BaseIsLoaded() )
		HandleEnemyHelicopterOnGroundGraphic();
}

// deliver: a new helicopter comes as one that was ordered does, to the base in use
static void Deliver( VREnemyHeliLog Log )
{
	const size_t uiBefore = gEnemyHeliVector.size();
	if ( VREnemyHeliBase() == VR_NO_HELI_BASE )
	{
		Log( "ARMYHELIS deliver FAULT: the enemy has no base" );
		return;
	}
	AddStrategicAIResources( ASD_HELI, 1 );
	DrawIfLoaded();
	Log( "ARMYHELIS deliver: one came to %s; the list had %d places, now %d", SectorText( (UINT8)VREnemyHeliBase() ).c_str(), (INT32)uiBefore, (INT32)gEnemyHeliVector.size() );
	Report( Log );
}

// base <count>: so many helicopters stand at the base, whole and full, unknown to the player; nothing else is on the list
static void Base( INT32 iCount, VREnemyHeliLog Log )
{
	gEnemyHeliVector.clear();
	DeleteAllStrategicEventsOfType( EVENT_ENEMY_HELI_UPDATE );
	DeleteAllStrategicEventsOfType( EVENT_ENEMY_HELI_REPAIR );
	DeleteAllStrategicEventsOfType( EVENT_ENEMY_HELI_REFUEL );
	// a mini event's question box would stop a script that runs over days, and its answer can send a merc away
	DeleteAllStrategicEventsOfType( EVENT_MINIEVENT );
	for ( INT32 i = 0; i < iCount && i < HELI_PARKING_PLACES; ++i )
	{
		ENEMY_HELI heli;
		heli.flagmask = 0;
		heli.sector_home = SECTOR( gModSettings.usEnemyHeliBaseSectorX, gModSettings.usEnemyHeliBaseSectorY );
		heli.sector_current = heli.sector_home;
		heli.sector_destination = 0;
		heli.sector_waypoint = 0;
		heli.troopcount = 0;
		heli.hp = gGameExternalOptions.gEnemyHeliMaxHP;
		heli.fuel = (UINT8)gGameExternalOptions.gEnemyHeliMaxFuel;
		gEnemyHeliVector.push_back( heli );
	}
	DrawIfLoaded();
	Log( "ARMYHELIS base: %d put there, %s", (INT32)gEnemyHeliVector.size(), BaseIsLoaded() ? "drawn now" : "drawn when the sector is loaded" );
	Report( Log );
}

// raid <number> <column> <row>: the orders ASDDecideHeliOperations gives, without its choice of a target
static void Raid( INT32 iHeli, INT32 iX, INT32 iY, VREnemyHeliLog Log )
{
	ENEMY_HELI& heli = gEnemyHeliVector[ iHeli ];
	const INT32 iContacts = heli.SetHeliFlightPath( (UINT8)SECTOR( iX, iY ) );
	heli.troopcount = gEnemyHeliMaxTroops;
	heli.flagmask |= HELI_DROPTROOPS;
	AddStrategicEvent( EVENT_ENEMY_HELI_UPDATE, GetWorldTotalMin() + gEnemyHeliTravelTimePerSector, (UINT32)iHeli );
	Log( "ARMYHELIS raid: %d sectors under the player's SAM sites on the way; %s", iContacts, HeliText( iHeli ).c_str() );
}

static INT32 EnemiesInLoadedSector( void )
{
	return( gfWorldLoaded ? (INT32)NumNonPlayerTeamMembersInSector( gWorldSectorX, gWorldSectorY, ENEMY_TEAM ) : 0 );
}

// run <minutes>: the clock in steps of five minutes, every change of a helicopter written; never through a fight
static void Run( INT32 iMinutes, VREnemyHeliLog Log )
{
	const INT32 iEnemiesBefore = EnemiesInLoadedSector();
	std::vector<std::string> last;
	const char* szWhy = "the time is up";
	if ( iMinutes > HELI_RUN_LIMIT )
	{
		iMinutes = HELI_RUN_LIMIT;
		szWhy = "the step's own limit of three days is reached";
	}
	if ( iMinutes <= 0 )
	{
		Log( "ARMYHELIS run FAULT: for how many minutes?" );
		return;
	}
	INT32 iWaited = 0;
	while ( iWaited < iMinutes )
	{
		WarpGameTime( 5 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY );
		iWaited += 5;
		last.resize( gEnemyHeliVector.size() );
		for ( size_t i = 0; i < gEnemyHeliVector.size(); ++i )
		{
			const std::string now = HeliText( i );
			if ( now != last[ i ] )
				Log( "ARMYHELIS day %d %02d:%02d %s", (INT32)GetWorldDay(), (INT32)GetWorldHour(), (INT32)guiMin, now.c_str() );
			last[ i ] = now;
		}
		if ( IsPreBattleInterfaceActive() )
		{
			szWhy = "the pre-battle panel is up";
			break;
		}
		if ( EnemiesInLoadedSector() > iEnemiesBefore )
		{
			szWhy = "enemies have come into the loaded sector";
			break;
		}
	}
	Log( "ARMYHELIS run: %d minutes, stopped because %s; enemies in the loaded sector %d, %d before", iWaited, szWhy, EnemiesInLoadedSector(), iEnemiesBefore );
}

// pilot: the loaded sector counts as one where a helicopter was shot down; the game's own chance (75 of 100) is
// tried until a pilot stands there
static void Pilot( VREnemyHeliLog Log )
{
	if ( !gfWorldLoaded || gbWorldSectorZ )
	{
		Log( "ARMYHELIS pilot FAULT: no surface sector is loaded" );
		return;
	}
	for ( INT32 iTry = 1; iTry <= 20; ++iTry )
	{
		SectorInfo[ SECTOR( gWorldSectorX, gWorldSectorY ) ].usSectorInfoFlag |= SECTORINFO_ENEMYHELI_SHOTDOWN;
		SectorAddDownedPilot( gWorldSectorX, gWorldSectorY, gbWorldSectorZ );
		for ( SoldierID id = gTacticalStatus.Team[ CIV_TEAM ].bFirstID; id <= gTacticalStatus.Team[ CIV_TEAM ].bLastID; ++id )
		{
			SOLDIERTYPE* pPilot = id;
			if ( pPilot->bActive && pPilot->bInSector && pPilot->ubCivilianGroup == DOWNEDPILOT_CIV_GROUP )
			{
				LocateGridNo( pPilot->sGridNo );
				Log( "ARMYHELIS pilot after %d tries: id %d at tile %d, body %d, life %d of %d, side %d, neutral %d; hostile groups: pilots %d, the player's prisoners %d",
					iTry, (INT32)pPilot->ubID, pPilot->sGridNo, (INT32)pPilot->ubBodyType, (INT32)pPilot->stats.bLife, (INT32)pPilot->stats.bLifeMax,
					(INT32)pPilot->bSide, (INT32)pPilot->aiData.bNeutral, (INT32)gTacticalStatus.fCivGroupHostile[ DOWNEDPILOT_CIV_GROUP ],
					(INT32)gTacticalStatus.fCivGroupHostile[ POW_PRISON_CIV_GROUP ] );
				return;
			}
		}
	}
	Log( "ARMYHELIS pilot FAULT: none after 20 tries" );
}

void VREnemyHeliTest( const char* szLine, VREnemyHeliLog Log )
{
	const std::vector<std::string> words = Words( szLine );
	if ( words.empty() )
	{
		Log( "ARMYHELIS FAULT: no word given" );
		return;
	}
	const std::string& what = words[ 0 ];

	if ( what == "report" )
		Report( Log );
	else if ( what == "unlock" )
	{
		SetASDFlag( ASDFACT_HELI_UNLOCKED );
		Report( Log );
	}
	else if ( what == "base" )
		Base( Number( words, 1, HELI_PARKING_PLACES ), Log );
	else if ( what == "deliver" )
		Deliver( Log );
	else if ( what == "run" )
		Run( Number( words, 1, 0 ), Log );
	else if ( what == "pilot" )
		Pilot( Log );
	else
	{
		const INT32 iHeli = Number( words, 1, -1 );
		if ( iHeli < 0 || iHeli >= (INT32)gEnemyHeliVector.size() )
		{
			Log( "ARMYHELIS FAULT: not understood, or no such helicopter: %s", szLine );
			return;
		}
		ENEMY_HELI& heli = gEnemyHeliVector[ iHeli ];
		if ( what == "set" && words.size() == 5 )
		{
			heli.hp = (UINT8)Number( words, 2, 0 );
			heli.fuel = (UINT8)Number( words, 3, 0 );
			heli.flagmask &= ~( HELI_KNOWNBYINTEL | HELI_KNOWNTOPLAYER );
			if ( Number( words, 4, 0 ) )
				heli.flagmask |= HELI_KNOWNTOPLAYER;
			Log( "ARMYHELIS set: %s", HeliText( iHeli ).c_str() );
		}
		else if ( what == "raid" && words.size() == 4 && Number( words, 2, 0 ) >= 1 && Number( words, 2, 0 ) <= 16 && Number( words, 3, 0 ) >= 1 && Number( words, 3, 0 ) <= 16 )
			Raid( iHeli, Number( words, 2, 0 ), Number( words, 3, 0 ), Log );
		else if ( what == "sam" )
		{
			const BOOLEAN fCover = ( StrategicMap[ CALCULATE_STRATEGIC_INDEX( SECTORX( heli.sector_current ), SECTORY( heli.sector_current ) ) ].usAirType & AIRSPACE_PLAYER_ACTIVE ) != 0;
			const INT32 iBefore = heli.hp;
			EnemyHeliCheckPlayerKnowledge( (INT16)iHeli );
			EnemyHeliSAMCheck( (INT16)iHeli );
			Log( "ARMYHELIS sam: the player's working SAM sites cover the sector %d; hit points %d -> %d; %s", (INT32)fCover, iBefore, (INT32)heli.hp, HeliText( iHeli ).c_str() );
		}
		else if ( ( what == "look" || what == "blast" ) && BaseIsLoaded() && VREnemyHeliParkTile( SECTOR( gWorldSectorX, gWorldSectorY ), iHeli, heli.sector_home ) >= 0 )
		{
			const INT32 sTile = VREnemyHeliParkTile( SECTOR( gWorldSectorX, gWorldSectorY ), iHeli, heli.sector_home );
			if ( what == "look" )
			{
				LocateGridNo( sTile );
				SetRenderFlags( RENDER_FLAG_FULL );
				Log( "ARMYHELIS look: the view goes to tile %d", sTile );
			}
			else
			{
				const INT32 iItem = Number( words, 2, 0 );
				if ( iItem <= 0 || iItem >= MAXITEMS )
				{
					Log( "ARMYHELIS blast FAULT: no such item" );
					return;
				}
				INT16 sX = 0, sY = 0;
				ConvertGridNoToCenterCellXY( sTile, &sX, &sY );
				Log( "ARMYHELIS blast: item %d goes off on tile %d; before: %s", iItem, sTile, HeliText( iHeli ).c_str() );
				IgniteExplosion( NOBODY, sX, sY, 0, sTile, (UINT16)iItem, 0 );
			}
		}
		else
			Log( "ARMYHELIS FAULT: not understood, or the base is not loaded: %s", szLine );
	}
}
