#include "VROldCombatTest.h"
#include "VROldCombat.h"
#include "VRCoverDisplay.h"
#include "VRGameOptions.h"
#include "Overhead.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Soldier Add.h"
#include "soldier tile.h"
#include "Animation Data.h"
#include "Items.h"
#include "Weapons.h"
#include "Handle Items.h"
#include "Handle UI.h"
#include "DisplayCover.h"
#include "structure.h"
#include "Structure Internals.h"
#include "opplist.h"
#include "LOS.h"
#include "Isometric Utils.h"
#include "worldman.h"
#include "worlddef.h"
#include "Rotting Corpses.h"
#include "LightEffects.h"
#include "Explosion Control.h"
#include "Buildings.h"
#include "Game Clock.h"
#include "PATHAI.H"
#include "GameSettings.h"
#include "Map Information.h"
#include "strategicmap.h"
#include "worlddef.h"
#include "ai.h"
#include <string>
#include <vector>
#include <sstream>
#include <stdlib.h>
#include <string.h>

extern UINT8 gubMaterialArmour[];
extern LIGHTEFFECT gLightEffectData[];
extern UINT32 guiNumLightEffects;
UINT8 CalcEffVolume( SOLDIERTYPE* pSoldier, INT32 sGridNo, INT8 bLevel, UINT8 ubNoiseType, UINT8 ubBaseVolume, UINT8 ubTerrType1, UINT8 ubTerrType2 );

typedef std::vector<std::string> Line;

static Line Words( const char* szLine )
{
	Line words;
	std::istringstream in( szLine ? szLine : "" );
	std::string word;
	while ( in >> word )
		words.push_back( word );
	return( words );
}

static std::string Word( const Line& words, size_t i )
{
	return( i < words.size() ? words[ i ] : std::string() );
}

static INT32 Number( const Line& words, size_t i, INT32 iDefault )
{
	return( i < words.size() ? atoi( words[ i ].c_str() ) : iDefault );
}

static SOLDIERTYPE* Merc( const Line& words, size_t i, VROldCombatLog Log )
{
	const INT32 iProfile = Number( words, i, -1 );
	SOLDIERTYPE* pSoldier = ( iProfile >= 0 && iProfile < NUM_PROFILES ) ? FindSoldierByProfileID( (ProfileID)iProfile, FALSE ) : NULL;
	if ( pSoldier && pSoldier->bActive && gfWorldLoaded && pSoldier->bInSector )
		return( pSoldier );
	Log( "OLDCOMBAT %s: FAULT, profile %d is not in the loaded sector", Word( words, 0 ).c_str(), iProfile );
	return( NULL );
}

static SOLDIERTYPE* NearestEnemy( const SOLDIERTYPE* pTo )
{
	SOLDIERTYPE* pNearest = NULL;
	for ( SoldierID id = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; id <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* p = id;
		if ( !p || !p->bActive || !p->bInSector || p->stats.bLife < OKLIFE || ( p->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
			continue;
		if ( !pNearest || PythSpacesAway( p->sGridNo, pTo->sGridNo ) < PythSpacesAway( pNearest->sGridNo, pTo->sGridNo ) )
			pNearest = p;
	}
	return( pNearest );
}

static void Face( SOLDIERTYPE* pSoldier, UINT8 ubDirection )
{
	pSoldier->EVENT_SetSoldierDesiredDirection( ubDirection );
	pSoldier->EVENT_SetSoldierDirection( ubDirection );
}

// tiles sNear to sFar from sFrom where pWho may stand, nearest first
static std::vector<INT32> StandTiles( SOLDIERTYPE* pWho, INT32 sFrom, INT16 sNear, INT16 sFar )
{
	std::vector<INT32> tiles;
	INT16 sX = 0, sY = 0;
	ConvertGridNoToXY( sFrom, &sX, &sY );
	for ( INT16 sRange = sNear; sRange <= sFar; ++sRange )
		for ( INT16 dy = -sRange; dy <= sRange; ++dy )
			for ( INT16 dx = -sRange; dx <= sRange; ++dx )
			{
				if ( sX + dx < 0 || sY + dy < 0 || sX + dx >= WORLD_COLS || sY + dy >= WORLD_ROWS )
					continue;
				const INT32 sTile = MAPROWCOLTOPOS( ( sY + dy ), ( sX + dx ) );
				if ( TileIsOutOfBounds( sTile ) || PythSpacesAway( sTile, sFrom ) != sRange || !GridNoOnVisibleWorldTile( sTile ) )
					continue;
				if ( !NewOKDestination( pWho, sTile, TRUE, 0 ) || WhoIsThere2( sTile, 0 ) != NOBODY || TERRAIN_IS_WATER( GetTerrainType( sTile ) ) )
					continue;
				tiles.push_back( sTile );
			}
	return( tiles );
}

// --- bullets chip weak structures ---

static INT32 gsChipTile = NOWHERE;
static UINT16 gusChipStructure = INVALID_STRUCTURE_ID;

static STRUCTURE* ChipStructure( void )
{
	return( TileIsOutOfBounds( gsChipTile ) ? NULL : FindStructureByID( gsChipTile, gusChipStructure ) );
}

static INT32 MaterialArmour( STRUCTURE* pStructure )
{
	return( gubMaterialArmour[ pStructure->pDBStructureRef->pDBStructure->ubArmour ] );
}

// chip find <merc>: the nearest weak structure he sees
static void ChipFind( const Line& words, VROldCombatLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 2, Log );
	if ( !pMerc )
		return;
	gsChipTile = NOWHERE;
	INT16 sX = 0, sY = 0;
	ConvertGridNoToXY( pMerc->sGridNo, &sX, &sY );
	for ( INT16 sRange = 3; sRange <= 12 && gsChipTile == NOWHERE; ++sRange )
		for ( INT16 dy = -sRange; dy <= sRange && gsChipTile == NOWHERE; ++dy )
			for ( INT16 dx = -sRange; dx <= sRange && gsChipTile == NOWHERE; ++dx )
			{
				if ( sX + dx < 0 || sY + dy < 0 || sX + dx >= WORLD_COLS || sY + dy >= WORLD_ROWS )
					continue;
				const INT32 sTile = MAPROWCOLTOPOS( ( sY + dy ), ( sX + dx ) );
				if ( TileIsOutOfBounds( sTile ) || PythSpacesAway( sTile, pMerc->sGridNo ) != sRange )
					continue;
				for ( STRUCTURE* p = gpWorldLevelData[ sTile ].pStructureHead; p; p = p->pNext )
				{
					if ( ( p->fFlags & ( STRUCTURE_PERSON | STRUCTURE_CORPSE ) ) || p->sCubeOffset != STRUCTURE_ON_GROUND || !( p->fFlags & STRUCTURE_BASE_TILE ) )
						continue;
					const INT32 iArmour = MaterialArmour( p );
					if ( iArmour <= 0 || iArmour >= 75 )
						continue;
					if ( !LocationToLocationLineOfSightTest( pMerc->sGridNo, 0, sTile, 0, TRUE, CALC_FROM_ALL_DIRS ) )
						continue;
					gsChipTile = sTile;
					gusChipStructure = p->usStructureID;
					break;
				}
			}
	if ( gsChipTile == NOWHERE )
	{
		Log( "OLDCOMBAT chip find: FAULT, no weak structure in sight within 12 tiles of profile %d", (INT32)pMerc->ubProfile );
		return;
	}
	Face( pMerc, (UINT8)GetDirectionFromGridNo( gsChipTile, pMerc ) );
	STRUCTURE* p = ChipStructure();
	Log( "OLDCOMBAT chip find: tile %d, %d tiles from profile %d; material %d, armour %d, hit points %d, flags 0x%x",
		gsChipTile, (INT32)PythSpacesAway( gsChipTile, pMerc->sGridNo ), (INT32)pMerc->ubProfile,
		(INT32)p->pDBStructureRef->pDBStructure->ubArmour, MaterialArmour( p ), (INT32)p->ubHitPoints, (UINT32)p->fFlags );
}

// chip roll <impact> <times>: how often the rule lets that impact through
static void ChipRoll( const Line& words, VROldCombatLog Log )
{
	STRUCTURE* p = ChipStructure();
	if ( !p )
	{
		Log( "OLDCOMBAT chip roll: FAULT, no structure (chip find first)" );
		return;
	}
	const INT32 iImpact = Number( words, 2, 30 ), iTimes = Number( words, 3, 1000 ), iArmour = MaterialArmour( p );
	INT32 iPassed = 0;
	for ( INT32 i = 0; i < iTimes; ++i )
		if ( VRGunfireStructureImpact( p, iImpact ) )
			++iPassed;
	const INT32 iExpected = ( iImpact > iArmour / 2 ) ? min( 100, 20 + 20 * iImpact / iArmour ) : 0;
	Log( "OLDCOMBAT chip roll: impact %d against armour %d, %d of %d passed (rule: %d%%); TOTAL_DESTRUCTION %d",
		iImpact, iArmour, iPassed, iTimes, gVRExternalOptions.fTotalDestruction ? iExpected : 0, (INT32)gVRExternalOptions.fTotalDestruction );
}

// chip fire <merc>: one aimed shot at the structure's tile
static void ChipFire( const Line& words, VROldCombatLog Log )
{
	SOLDIERTYPE* pShooter = Merc( words, 2, Log );
	if ( !pShooter )
		return;
	const UINT16 usGun = pShooter->inv[ HANDPOS ].exists() ? pShooter->inv[ HANDPOS ].usItem : (UINT16)NOTHING;
	if ( TileIsOutOfBounds( gsChipTile ) || !( Item[ usGun ].usItemClass & IC_GUN ) )
	{
		Log( "OLDCOMBAT chip fire: FAULT, no structure, or no gun in the hand of profile %d (item %d)", (INT32)pShooter->ubProfile, (INT32)usGun );
		return;
	}
	pShooter->bDoBurst = 0;
	pShooter->bDoAutofire = 0;
	pShooter->bWeaponMode = WM_NORMAL;
	pShooter->bAimShotLocation = AIM_SHOT_TORSO;
	pShooter->aiData.bAimTime = 4;
	pShooter->bTargetLevel = 0;
	pShooter->bActionPoints = 100;
	pShooter->inv[ HANDPOS ][ 0 ]->data.gun.ubGunState |= GS_CARTRIDGE_IN_CHAMBER;	// [forced] a bolt-action rifle needs it worked
	const INT32 iResult = HandleItem( pShooter, gsChipTile, 0, usGun, FALSE );
	Log( "OLDCOMBAT chip fire: profile %d fires item %d (%d rounds) at tile %d: %s (%d)", (INT32)pShooter->ubProfile, (INT32)usGun,
		(INT32)pShooter->inv[ HANDPOS ][ 0 ]->data.gun.ubGunShotsLeft, gsChipTile, iResult == ITEM_HANDLE_OK ? "under way" : "NOT FIRED", iResult );
}

// chip look [<label>]: is the structure still there
static void ChipLook( const Line& words, VROldCombatLog Log )
{
	STRUCTURE* p = ChipStructure();
	STRUCTURE* pBase = p ? FindBaseStructure( p ) : NULL;
	Log( "OLDCOMBAT chip look %s: tile %d, structure %s, hit points %d, tile marked damaged %d", Word( words, 2 ).c_str(), gsChipTile,
		p ? "still there" : "GONE", pBase ? (INT32)pBase->ubHitPoints : 0,
		TileIsOutOfBounds( gsChipTile ) ? 0 : (INT32)( ( gpWorldLevelData[ gsChipTile ].uiFlags & MAPELEMENT_STRUCTURE_DAMAGED ) != 0 ) );
}

// --- noise locator ---

// the squad's mercs in the sector, conscious
static std::vector<SOLDIERTYPE*> Squad( void )
{
	std::vector<SOLDIERTYPE*> list;
	for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* p = id;
		if ( p && p->bActive && p->bInSector && p->stats.bLife >= OKLIFE && !( p->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
			list.push_back( p );
	}
	return( list );
}

// how loud the noise is for the merc who hears it loudest, and who that is
static INT32 LoudestHeard( const std::vector<SOLDIERTYPE*>& squad, SOLDIERTYPE* pEnemy, UINT8 ubVolume, UINT8 ubTerrain, SOLDIERTYPE** ppWho )
{
	INT32 iMax = -1;
	for ( size_t m = 0; m < squad.size(); ++m )
	{
		const INT32 iHeard = CalcEffVolume( squad[ m ], pEnemy->sGridNo, pEnemy->pathing.bLevel, NOISE_MOVEMENT, ubVolume, squad[ m ]->bOverTerrainType, ubTerrain );
		if ( iHeard > iMax )
		{
			iMax = iHeard;
			*ppWho = squad[ m ];
		}
	}
	return( max( 0, iMax ) );
}

// noise <merc> <volume> [reach]: the nearest enemy, [forced] out of the squad's sight, makes a noise
static void Noise( const Line& words, VROldCombatLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 1, Log );
	SOLDIERTYPE* pEnemy = pMerc ? NearestEnemy( pMerc ) : NULL;
	if ( !pEnemy )
	{
		if ( pMerc )
			Log( "OLDCOMBAT noise: FAULT, no enemy on his feet in the sector" );
		return;
	}
	if ( ( gTacticalStatus.uiFlags & INCOMBAT ) && gTacticalStatus.ubCurrentTeam == OUR_TEAM )
	{
		Log( "OLDCOMBAT noise: FAULT, combat on the squad's own turn, when 1.13 lets nobody of the squad hear a movement" );
		return;
	}

	// a tile where neither he nor any of the squad sees the other, tested without looking, so nobody is alerted
	const std::vector<SOLDIERTYPE*> squad = Squad();
	const std::vector<INT32> tiles = StandTiles( pEnemy, pMerc->sGridNo, 4, 10 );
	const INT32 sOldTile = pEnemy->sGridNo;
	INT32 sTile = NOWHERE;
	for ( size_t i = 0; i < tiles.size() && sTile == NOWHERE && i < 400; ++i )
	{
		BOOLEAN fSeen = FALSE;
		for ( size_t m = 0; m < squad.size() && !fSeen; ++m )
			fSeen = LocationToLocationLineOfSightTest( tiles[ i ], 0, squad[ m ]->sGridNo, squad[ m ]->pathing.bLevel, TRUE, CALC_FROM_ALL_DIRS )
				|| LocationToLocationLineOfSightTest( squad[ m ]->sGridNo, squad[ m ]->pathing.bLevel, tiles[ i ], 0, TRUE, CALC_FROM_ALL_DIRS );
		if ( !fSeen )
			sTile = tiles[ i ];
	}
	if ( sTile == NOWHERE || !TeleportSoldier( pEnemy, sTile, TRUE ) )
	{
		Log( "OLDCOMBAT noise: FAULT, no tile 4 to 10 tiles from profile %d out of the whole squad's sight (enemy id %d stays on tile %d)", (INT32)pMerc->ubProfile, (INT32)pEnemy->ubID, sOldTile );
		return;
	}
	for ( size_t m = 0; m < squad.size(); ++m )
		HandleSight( squad[ m ], SIGHT_LOOK );

	// [forced] as if the squad had neither seen nor heard him this turn, or the noise goes unreported
	gbPublicOpplist[ OUR_TEAM ][ pEnemy->ubID ] = NOT_HEARD_OR_SEEN;
	for ( size_t m = 0; m < squad.size(); ++m )
	{
		squad[ m ]->ubMovementNoiseHeard = 0;
		squad[ m ]->aiData.bOppList[ pEnemy->ubID ] = NOT_HEARD_OR_SEEN;
	}

	// the merc who hears it loudest is the one who reports it
	const UINT8 ubSourceTerrain = gpWorldLevelData[ pEnemy->sGridNo ].ubTerrainID;
	SOLDIERTYPE* pLoudest = NULL;
	UINT8 ubVolume = (UINT8)Number( words, 2, 10 );
	const BOOLEAN fReach = Word( words, 3 ) == "reach";
	const INT32 iWanted = ubVolume;
	if ( fReach )
	{
		for ( ubVolume = 1; ubVolume < 100; ++ubVolume )
		{
			pLoudest = NULL;
			if ( LoudestHeard( squad, pEnemy, ubVolume, ubSourceTerrain, &pLoudest ) >= iWanted )
				break;
		}
	}
	pLoudest = NULL;
	const INT32 iLoudest = LoudestHeard( squad, pEnemy, ubVolume, ubSourceTerrain, &pLoudest );
	struct Band { static INT32 Of( INT32 i ) { return( i < 4 ? 0 : i < 8 ? 1 : i < 12 ? 2 : 3 ); } };
	if ( fReach && Band::Of( iLoudest ) != Band::Of( iWanted ) )
	{
		Log( "OLDCOMBAT noise: FAULT, no volume reaches the squad as loud as %d (at volume %d the loudest is %d); no noise made", iWanted, (INT32)ubVolume, iLoudest );
		return;
	}

	MakeNoise( pEnemy->ubID, pEnemy->sGridNo, pEnemy->pathing.bLevel, ubSourceTerrain, ubVolume, NOISE_MOVEMENT );
	Log( "OLDCOMBAT noise: [forced] enemy id %d on tile %d, %d tiles from profile %d, unseen (visible %d), makes a noise of volume %d; loudest where profile %d stands (hearing aid %d): %d (4-7 moderate, 8+ loud); noise locator %d, flashing %d, cycles %d; in combat %d; SHOW_NOISE_LOCATOR %d",
		(INT32)pEnemy->ubID, (INT32)pEnemy->sGridNo, (INT32)PythSpacesAway( pEnemy->sGridNo, pMerc->sGridNo ), (INT32)pMerc->ubProfile,
		(INT32)pEnemy->bVisible, (INT32)ubVolume, pLoudest ? (INT32)pLoudest->ubProfile : -1, pLoudest ? (INT32)( FindHearingAid( pLoudest ) != NO_SLOT ) : 0, iLoudest,
		(INT32)VRNoiseLocatorOn( pEnemy->ubID ), (INT32)pEnemy->flags.fFlashLocator, (INT32)pEnemy->ubNumLocateCycles,
		(INT32)( ( gTacticalStatus.uiFlags & INCOMBAT ) != 0 ), (INT32)gVRExternalOptions.fShowNoiseLocator );
}

// calm: [forced] every enemy goes where nobody of the squad and he see each other, unalerted and forgotten; combat ends
static void Calm( VROldCombatLog Log )
{
	const std::vector<SOLDIERTYPE*> squad = Squad();
	if ( squad.empty() )
	{
		Log( "OLDCOMBAT calm: FAULT, no merc in the sector" );
		return;
	}
	const BOOLEAN fWasInCombat = ( gTacticalStatus.uiFlags & INCOMBAT ) != 0;
	INT32 iMoved = 0, iStuck = 0;
	for ( SoldierID id = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; id <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pEnemy = id;
		if ( !pEnemy || !pEnemy->bActive || !pEnemy->bInSector || pEnemy->stats.bLife < OKLIFE )
			continue;
		INT32 sTile = NOWHERE;
		const std::vector<INT32> tiles = StandTiles( pEnemy, squad[ 0 ]->sGridNo, 12, 30 );
		for ( size_t i = 0; i < tiles.size() && sTile == NOWHERE && i < 2000; ++i )
		{
			BOOLEAN fSeen = FALSE;
			for ( size_t m = 0; m < squad.size() && !fSeen; ++m )
				fSeen = LocationToLocationLineOfSightTest( tiles[ i ], 0, squad[ m ]->sGridNo, squad[ m ]->pathing.bLevel, TRUE, CALC_FROM_ALL_DIRS )
					|| LocationToLocationLineOfSightTest( squad[ m ]->sGridNo, squad[ m ]->pathing.bLevel, tiles[ i ], 0, TRUE, CALC_FROM_ALL_DIRS );
			if ( !fSeen )
				sTile = tiles[ i ];
		}
		if ( sTile == NOWHERE || !TeleportSoldier( pEnemy, sTile, TRUE ) )
		{
			++iStuck;
			continue;
		}
		++iMoved;
		pEnemy->aiData.bAlertStatus = STATUS_GREEN;
		gbPublicOpplist[ OUR_TEAM ][ pEnemy->ubID ] = NOT_HEARD_OR_SEEN;
		for ( size_t m = 0; m < squad.size(); ++m )
		{
			squad[ m ]->aiData.bOppList[ pEnemy->ubID ] = NOT_HEARD_OR_SEEN;
			pEnemy->aiData.bOppList[ squad[ m ]->ubID ] = NOT_HEARD_OR_SEEN;
			gbPublicOpplist[ ENEMY_TEAM ][ squad[ m ]->ubID ] = NOT_HEARD_OR_SEEN;
		}
		pEnemy->aiData.bOppCnt = 0;
	}
	for ( size_t m = 0; m < squad.size(); ++m )
	{
		squad[ m ]->aiData.bOppCnt = 0;
		HandleSight( squad[ m ], SIGHT_LOOK );
	}
	gTacticalStatus.Team[ ENEMY_TEAM ].bAwareOfOpposition = FALSE;
	if ( gTacticalStatus.uiFlags & INCOMBAT )
		ExitCombatMode();
	Log( "OLDCOMBAT calm: [forced] %d enemies moved out of the squad's sight, %d found no such tile; in combat before %d, after %d",
		iMoved, iStuck, (INT32)fWasInCombat, (INT32)( ( gTacticalStatus.uiFlags & INCOMBAT ) != 0 ) );
}

// aid on|off: [forced] every merc of the squad gets an Extended Ear (210) in his second face slot, or loses it
static void Aid( const Line& words, VROldCombatLog Log )
{
	const BOOLEAN fOn = Word( words, 1 ) == "on";
	const std::vector<SOLDIERTYPE*> squad = Squad();
	for ( size_t m = 0; m < squad.size(); ++m )
	{
		OBJECTTYPE& slot = squad[ m ]->inv[ HEAD2POS ];
		if ( fOn )
			CreateItem( EXTENDEDEAR, 100, &slot );
		else if ( slot.exists() && slot.usItem == EXTENDEDEAR )
			DeleteObj( &slot );
	}
	Log( "OLDCOMBAT aid: [forced] %d merc(s) %s an Extended Ear", (INT32)squad.size(), fOn ? "wear" : "took off" );
}

// locator: who has a noise locator now
static void Locators( VROldCombatLog Log )
{
	INT32 iCount = 0;
	for ( SoldierID id = 0; id < TOTAL_SOLDIERS; ++id )
	{
		SOLDIERTYPE* p = id;
		if ( p && p->bActive && VRNoiseLocatorOn( id ) )
		{
			Log( "OLDCOMBAT locator: id %d team %d visible %d, flashing %d", (INT32)id, (INT32)p->bTeam, (INT32)p->bVisible, (INT32)p->flags.fFlashLocator );
			++iCount;
		}
	}
	Log( "OLDCOMBAT locator: %d noise locator(s)", iCount );
}

// --- cover display ---

// cover <merc> [hover] [spot <tiles away>]: his view of the tiles around him, counted by the stance seen
static void Cover( const Line& words, VROldCombatLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 1, Log );
	if ( !pMerc )
		return;
	BOOLEAN fHover = FALSE;
	INT32 sSpot = NOWHERE;
	for ( size_t i = 2; i < words.size(); ++i )
	{
		if ( words[ i ] == "hover" )
			fHover = TRUE;
		else if ( words[ i ] == "spot" )
		{
			const std::vector<INT32> tiles = StandTiles( pMerc, pMerc->sGridNo, (INT16)Number( words, i + 1, 4 ), (INT16)Number( words, i + 1, 4 ) );
			for ( size_t t = 0; t < tiles.size() && sSpot == NOWHERE; ++t )
				if ( IsLocationSittableExcludingPeople( tiles[ t ], FALSE ) )
					sSpot = tiles[ t ];
		}
	}

	const BOOLEAN fOldFound = gfUIFullTargetFound;
	const SoldierID usOldTarget = gusUIFullTargetID;
	SOLDIERTYPE* pEnemy = NearestEnemy( pMerc );
	if ( fHover )
	{
		if ( !pEnemy || pEnemy->bVisible == -1 )
		{
			Log( "OLDCOMBAT cover: FAULT, no enemy the squad sees, to put the mouse over" );
			return;
		}
		gfUIFullTargetFound = TRUE;
		gusUIFullTargetID = pEnemy->ubID;
	}
	VRCoverTestSpot( sSpot );

	INT32 iCount[ 4 ] = { 0, 0, 0, 0 };
	for ( INT32 sTile : StandTiles( pMerc, pMerc->sGridNo, 1, 15 ) )
	{
		INT8 bOverlay = MAX_COVER;
		CalculateCoverFromSoldier( pMerc, sTile, FALSE, bOverlay );
		if ( bOverlay >= 0 && bOverlay <= 3 )
			++iCount[ bOverlay ];
	}

	// enemy view: how many opponents count
	INT32 iSeen = 0, iCounted = 0;
	for ( SoldierID id = 0; id < TOTAL_SOLDIERS; ++id )
	{
		SOLDIERTYPE* p = id;
		if ( !p || !p->bActive || !p->bInSector || p->stats.bLife < OKLIFE || CONSIDERED_NEUTRAL( pMerc, p ) || p->bSide == pMerc->bSide )
			continue;
		if ( pMerc->aiData.bOppList[ p->ubID ] != SEEN_CURRENTLY && gbPublicOpplist[ OUR_TEAM ][ p->ubID ] != SEEN_CURRENTLY )
			continue;
		++iSeen;
		if ( !VRCoverSkipOpponent( pMerc, p ) )
			++iCounted;
	}

	VRCoverTestSpot( NOWHERE );
	gfUIFullTargetFound = fOldFound;
	gusUIFullTargetID = usOldTarget;

	Log( "OLDCOMBAT cover: profile %d on tile %d facing %d%s%s; tiles within 15 seen down to prone %d, crouching %d, standing %d, not at all %d; enemy view counts %d of %d seen opponents; stance effectiveness %d",
		(INT32)pMerc->ubProfile, (INT32)pMerc->sGridNo, (INT32)pMerc->ubDirection,
		fHover ? ( std::string( ", mouse [forced] over enemy id " ) + std::to_string( (INT32)pEnemy->ubID ) ).c_str() : "",
		sSpot != NOWHERE ? ( std::string( ", Shift [forced] with the cursor on tile " ) + std::to_string( sSpot ) ).c_str() : "",
		iCount[ 0 ], iCount[ 1 ], iCount[ 2 ], iCount[ 3 ], iCounted, iSeen, (INT32)gGameExternalOptions.ubStanceEffectiveness );
}

// --- tank wreck lights ---

static INT32 LightRadiusAt( INT32 sGridNo )
{
	for ( UINT32 i = 0; i < guiNumLightEffects; ++i )
		if ( gLightEffectData[ i ].fAllocated && gLightEffectData[ i ].sGridNo == sGridNo )
			return( gLightEffectData[ i ].bRadius );
	return( 0 );
}

// tank place <merc> [<minutes ago>]: [forced] a destroyed tank near him
static void TankPlace( const Line& words, VROldCombatLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 2, Log );
	if ( !pMerc )
		return;
	const std::vector<INT32> tiles = StandTiles( pMerc, pMerc->sGridNo, 4, 8 );
	if ( tiles.empty() )
	{
		Log( "OLDCOMBAT tank place: FAULT, no free tile near profile %d", (INT32)pMerc->ubProfile );
		return;
	}
	ROTTING_CORPSE_DEFINITION Corpse;
	memset( &Corpse, 0, sizeof( Corpse ) );
	Corpse.ubType = TANK1_DEAD;
	Corpse.ubBodyType = TANK_NW;
	Corpse.sGridNo = tiles[ 0 ];
	INT16 sX = 0, sY = 0;
	ConvertGridNoToCenterCellXY( tiles[ 0 ], &sX, &sY );
	Corpse.dXPos = sX;	// 1.13 always draws a corpse at these
	Corpse.dYPos = sY;
	Corpse.ubDirection = NORTHWEST;
	Corpse.uiTimeOfDeath = GetWorldTotalMin() - (UINT32)Number( words, 3, 0 );
	Corpse.usFlags = ROTTING_CORPSE_VEHICLE;
	Corpse.bVisible = 1;
	Corpse.ubProfile = NO_PROFILE;
	const INT32 iCorpse = AddRottingCorpse( &Corpse );
	Log( "OLDCOMBAT tank place: [forced] wreck %d on tile %d, %d tiles from profile %d, destroyed %d minutes ago", iCorpse, tiles[ 0 ],
		(INT32)PythSpacesAway( tiles[ 0 ], pMerc->sGridNo ), (INT32)pMerc->ubProfile, Number( words, 3, 0 ) );
}

// tank state [<label>]: every tank wreck and the light on its tile
static void TankState( const Line& words, VROldCombatLog Log )
{
	INT32 iCount = 0;
	for ( INT32 cnt = 0; cnt < giNumRottingCorpse; ++cnt )
	{
		ROTTING_CORPSE* p = &gRottingCorpse[ cnt ];
		if ( !p->fActivated || ( p->def.ubBodyType != TANK_NE && p->def.ubBodyType != TANK_NW ) )
			continue;
		Log( "OLDCOMBAT tank %s: wreck %d on tile %d, level %d, destroyed %d minutes ago; light on the tile %d, radius %d",
			Word( words, 2 ).c_str(), cnt, (INT32)p->def.sGridNo, (INT32)p->def.bLevel, (INT32)( GetWorldTotalMin() - p->def.uiTimeOfDeath ),
			(INT32)IsLightEffectAtTile( p->def.sGridNo ), LightRadiusAt( p->def.sGridNo ) );
		++iCount;
	}
	Log( "OLDCOMBAT tank %s: %d wreck(s); day %d %02d:%02d, night light %d, light level %d", Word( words, 2 ).c_str(), iCount,
		(INT32)GetWorldDay(), (INT32)GetWorldHour(), (INT32)guiMin, (INT32)NightLight(), (INT32)gubEnvLightValue );
}

// --- flashbangs, hand items ---

// senses <profile> [<label>]: blinded and deafened
static void Senses( const Line& words, VROldCombatLog Log )
{
	SOLDIERTYPE* p = Merc( words, 1, Log );
	if ( !p )
		return;
	Log( "OLDCOMBAT senses %s: profile %d blinded %d, deafened %d; head items %d %d %d", Word( words, 2 ).c_str(), (INT32)p->ubProfile,
		(INT32)p->bBlindedCounter, (INT32)p->bDeafenedCounter, (INT32)p->inv[ HEAD1POS ].usItem, (INT32)p->inv[ HEAD2POS ].usItem, (INT32)p->inv[ HELMETPOS ].usItem );
}

// clearsenses <profile>: [forced] sees and hears again
static void ClearSenses( const Line& words, VROldCombatLog Log )
{
	SOLDIERTYPE* p = Merc( words, 1, Log );
	if ( !p )
		return;
	p->bBlindedCounter = 0;
	p->bDeafenedCounter = 0;
	Log( "OLDCOMBAT clearsenses: [forced] profile %d sees and hears again", (INT32)p->ubProfile );
}

// hurt <profile> <damage> <times>: [forced] wounds by gunfire, life given back after each; does the hand item stay
static void Hurt( const Line& words, VROldCombatLog Log )
{
	SOLDIERTYPE* p = Merc( words, 1, Log );
	if ( !p )
		return;
	const INT32 iDamage = Number( words, 2, 10 ), iTimes = Number( words, 3, 20 );
	const UINT16 usBefore = p->inv[ HANDPOS ].exists() ? p->inv[ HANDPOS ].usItem : (UINT16)NOTHING;
	INT32 iDropped = 0;
	for ( INT32 i = 0; i < iTimes; ++i )
	{
		if ( !p->inv[ HANDPOS ].exists() )
			break;
		p->SoldierTakeDamage( 0, (INT16)iDamage, 0, TAKE_DAMAGE_GUNFIRE, NOBODY, NOWHERE, 0, FALSE );
		p->stats.bLife = p->stats.bLifeMax;
		p->bBleeding = 0;
		if ( !p->inv[ HANDPOS ].exists() )
			++iDropped;
	}
	Log( "OLDCOMBAT hurt: [forced] profile %d team %d, %d wounds of %d, item %d in hand before, %d after; dropped %d", (INT32)p->ubProfile,
		(INT32)p->bTeam, iTimes, iDamage, (INT32)usBefore, p->inv[ HANDPOS ].exists() ? (INT32)p->inv[ HANDPOS ].usItem : 0, iDropped );
}

// --- attached explosives ---

// attach <item> <attachment>: does the rule let it on, as table rule and on a new item
static void Attach( const Line& words, VROldCombatLog Log )
{
	const UINT16 usItem = (UINT16)Number( words, 1, 0 ), usAttachment = (UINT16)Number( words, 2, 0 );
	OBJECTTYPE object;
	if ( !usItem || !usAttachment || !CreateItem( usItem, 100, &object ) )
	{
		Log( "OLDCOMBAT attach: FAULT, items %d and %d", (INT32)usItem, (INT32)usAttachment );
		return;
	}
	Log( "OLDCOMBAT attach: item %d \"%ls\" takes %d \"%ls\": by the rule %d, on the item %d; new attachment system %d, ALLOW_EXPLOSIVE_ATTACHMENTS %d",
		(INT32)usItem, Item[ usItem ].szItemName, (INT32)usAttachment, Item[ usAttachment ].szItemName,
		(INT32)VRExplosiveAttachment( usAttachment, usItem ), (INT32)ValidAttachment( usAttachment, &object ),
		(INT32)UsingNewAttachmentSystem(), (INT32)gGameExternalOptions.bAllowExplosiveAttachments );
}

// bundle <profile> <tiles away>: [forced] what he holds goes off that far in front of him, attachments with it
static void Bundle( const Line& words, VROldCombatLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 1, Log );
	if ( !pMerc )
		return;
	OBJECTTYPE* pObj = &pMerc->inv[ HANDPOS ];
	if ( !pObj->exists() || !( Item[ pObj->usItem ].usItemClass & IC_EXPLOSV ) )
	{
		Log( "OLDCOMBAT bundle: FAULT, no explosive in the hand of profile %d", (INT32)pMerc->ubProfile );
		return;
	}
	const std::vector<INT32> tiles = StandTiles( pMerc, pMerc->sGridNo, (INT16)Number( words, 2, 8 ), (INT16)Number( words, 2, 8 ) + 4 );
	if ( tiles.empty() )
	{
		Log( "OLDCOMBAT bundle: FAULT, no free tile" );
		return;
	}
	const INT32 sTile = tiles[ 0 ];
	const UINT16 usItem = pObj->usItem;
	const BOOLEAN fBinder = FindBinderAttachment( pObj ), fDetonator = CheckExplosiveTypeAsDetonator( Explosive[ Item[ usItem ].ubClassIndex ].ubType );
	std::ostringstream along;
	INT32 iAlong = 0;
	for ( attachmentList::iterator iter = ( *pObj )[ 0 ]->attachments.begin(); iter != ( *pObj )[ 0 ]->attachments.end(); ++iter )
	{
		if ( !iter->exists() )
			continue;
		const BOOLEAN fExplosive = ( Item[ iter->usItem ].usItemClass & IC_EXPLOSV ) != 0;
		const BOOLEAN fGoes = fExplosive ? ( ( ItemHasTripwireActivation( usItem ) && ItemHasTripwireActivation( iter->usItem ) )
			|| ( fBinder && fDetonator && Explosive[ Item[ iter->usItem ].ubClassIndex ].ubVolatility > 0 ) )
			: ( fBinder && fDetonator && gGameExternalOptions.bAllowSpecialExplosiveAttachments && ( Item[ iter->usItem ].usItemClass & IC_MISC )
				&& ( ItemIsGascan( iter->usItem ) || Item[ iter->usItem ].alcohol > 0.0f || ItemIsMarbles( iter->usItem ) ) );
		along << " " << iter->usItem << ( fGoes ? "(goes off)" : "(stays)" );
		if ( fGoes )
			++iAlong;
	}
	INT16 sX = 0, sY = 0;
	ConvertGridNoToCenterCellXY( sTile, &sX, &sY );
	OBJECTTYPE bundle = *pObj;
	DeleteObj( pObj );
	Log( "OLDCOMBAT bundle: [forced] item %d \"%ls\" goes off on tile %d, %d tiles from profile %d; binder %d, sets off others %d; attached:%s; %d go off with it",
		(INT32)usItem, Item[ usItem ].szItemName, sTile, (INT32)PythSpacesAway( sTile, pMerc->sGridNo ), (INT32)pMerc->ubProfile,
		(INT32)fBinder, (INT32)fDetonator, along.str().c_str(), iAlong );
	IgniteExplosion( pMerc->ubID, sX, sY, 0, sTile, usItem, 0, DIRECTION_IRRELEVANT, &bundle );
}

// blastfront <profile> <item> <tiles>: [forced] the explosive goes off that far in the direction he faces
static void BlastFront( const Line& words, VROldCombatLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 1, Log );
	if ( !pMerc )
		return;
	const UINT16 usItem = (UINT16)Number( words, 2, 0 );
	if ( !usItem || !( Item[ usItem ].usItemClass & IC_EXPLOSV ) )
	{
		Log( "OLDCOMBAT blastfront: FAULT, item %d is no explosive", (INT32)usItem );
		return;
	}
	INT32 sTile = pMerc->sGridNo;
	for ( INT32 i = Number( words, 3, 3 ); i > 0; --i )
		sTile = NewGridNo( sTile, DirectionInc( pMerc->ubDirection ) );
	INT16 sX = 0, sY = 0;
	ConvertGridNoToCenterCellXY( sTile, &sX, &sY );
	Log( "OLDCOMBAT blastfront: [forced] item %d \"%ls\" goes off on tile %d, %d tiles in front of profile %d (facing %d); night %d, in a building %d",
		(INT32)usItem, Item[ usItem ].szItemName, sTile, (INT32)PythSpacesAway( sTile, pMerc->sGridNo ), (INT32)pMerc->ubProfile,
		(INT32)pMerc->ubDirection, (INT32)NightTime(), (INT32)InBuilding( pMerc->sGridNo ) );
	IgniteExplosion( NOBODY, sX, sY, 0, sTile, usItem, 0 );
}

void VROldCombatTest( const char* szLine, VROldCombatLog Log )
{
	const Line words = Words( szLine );
	const std::string what = Word( words, 0 ), sub = Word( words, 1 );
	if ( what == "options" )
		Log( "OLDCOMBAT options: TOTAL_DESTRUCTION %d, SHOW_NOISE_LOCATOR %d, ALLOW_EXPLOSIVE_ATTACHMENTS %d, ALLOW_SPECIAL_EXPLOSIVE_ATTACHMENTS %d, DEFEAT_MODE %d", (INT32)gVRExternalOptions.fTotalDestruction, (INT32)gVRExternalOptions.fShowNoiseLocator, (INT32)gGameExternalOptions.bAllowExplosiveAttachments, (INT32)gGameExternalOptions.bAllowSpecialExplosiveAttachments, (INT32)gGameExternalOptions.ubDefeatMode );
	else if ( what == "chip" && sub == "find" )
		ChipFind( words, Log );
	else if ( what == "chip" && sub == "roll" )
		ChipRoll( words, Log );
	else if ( what == "chip" && sub == "fire" )
		ChipFire( words, Log );
	else if ( what == "chip" && sub == "look" )
		ChipLook( words, Log );
	else if ( what == "noise" )
		Noise( words, Log );
	else if ( what == "calm" )
		Calm( Log );
	else if ( what == "aid" )
		Aid( words, Log );
	else if ( what == "locator" )
		Locators( Log );
	else if ( what == "cover" )
		Cover( words, Log );
	else if ( what == "coverview" )
	{
		if ( sub == "merc" )
			SwitchToMercView();
		else if ( sub == "enemy" )
			SwitchToEnemyView();
		else
			SwitchViewOff();
		Log( "OLDCOMBAT coverview: %s", sub.c_str() );
	}
	else if ( what == "tank" && sub == "place" )
		TankPlace( words, Log );
	else if ( what == "tank" && sub == "state" )
		TankState( words, Log );
	else if ( what == "tank" && sub == "tick" )
	{
		VRTankWreckLights();
		Log( "OLDCOMBAT tank tick: the end-of-turn rule once" );
	}
	else if ( what == "senses" )
		Senses( words, Log );
	else if ( what == "clearsenses" )
		ClearSenses( words, Log );
	else if ( what == "hurt" )
		Hurt( words, Log );
	else if ( what == "attach" )
		Attach( words, Log );
	else if ( what == "bundle" )
		Bundle( words, Log );
	else if ( what == "blastfront" )
		BlastFront( words, Log );
	else
		Log( "OLDCOMBAT: FAULT, unknown step \"%s\"", szLine ? szLine : "" );
}
