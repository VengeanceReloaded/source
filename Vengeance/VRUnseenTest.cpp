#include "VRUnseenTest.h"
#include "laptop.h"
#include "LaptopSave.h"
#include "DropDown.h"
#include "MessageBoxScreen.h"
#include "GameSettings.h"
#include "Game Clock.h"
#include "Game Events.h"
#include "Game Event Hook.h"
#include "strategicmap.h"
#include "strategic.h"
#include "Campaign Types.h"
#include "Quests.h"
#include "mapscreen.h"
#include "Map Screen Interface.h"
#include "Map Screen Interface Map.h"
#include "Map Screen Interface Map Inventory.h"
#include "Town Militia.h"
#include "finances.h"
#include "Assignments.h"
#include "Squads.h"
#include "Overhead.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Soldier Add.h"
#include "soldier tile.h"
#include "Animation Control.h"
#include "Disease.h"
#include "DynamicDialogue.h"
#include "Rotting Corpses.h"
#include "Vehicles.h"
#include "Items.h"
#include "Weapons.h"
#include "Handle Items.h"
#include "World Items.h"
#include "Interface.h"
#include "Structure Wrap.h"
#include "structure.h"
#include "opplist.h"
#include "LOS.h"
#include "PATHAI.H"
#include "Isometric Utils.h"
#include "Render Fun.h"
#include "worldman.h"
#include "worlddef.h"
#include "environment.h"
#include "screenids.h"
#include "jascreens.h"
#include "input.h"
#include "english.h"
#include "SkillCheck.h"
#include "Soldier macros.h"
#include "Map Information.h"
#include "Text.h"
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <stdlib.h>
#include <string.h>

// 1.13's, which no header names
extern SECTOR_EXT_DATA SectorExternalData[ 256 ][ 4 ];
extern BOOLEAN fShowInventoryFlag;
extern BOOLEAN gfInMsgBox;
extern void GoToWebPage( INT32 iPageId );
extern void SelectLinkRegionCallBack_WHO( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectLinkRegionCallBack_WHO_Contract( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectLinkRegionCallBack_MercCompare( MOUSE_REGION* pRegion, INT32 iReason );
extern void WriteEquipmentTemplate( SOLDIERTYPE* pSoldier, STR16 name );
extern void ReadEquipmentTable( SOLDIERTYPE* pSoldier, std::string name );
extern BOOLEAN ApplyClothes( SOLDIERTYPE* pSoldier, UINT16 usItem, UINT16 usPointsToUse );
extern INT8 DecideHearing( SOLDIERTYPE* pSoldier );
template<> void DropDownTemplate<DROPDOWNNR_MSGBOX_1>::SetRefresh();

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

static std::string SectorText( INT32 iSector )
{
	std::ostringstream out;
	out << (char)( 'A' + SECTORY( iSector ) - 1 ) << (INT32)SECTORX( iSector );
	return( out.str() );
}

static BOOLEAN SurfaceLoaded( void )
{
	return( gfWorldLoaded && !gbWorldSectorZ && gWorldSectorX > 0 && gWorldSectorY > 0 );
}

static std::vector<SOLDIERTYPE*> TeamOf( INT32 iTeam )
{
	std::vector<SOLDIERTYPE*> list;
	for ( SoldierID id = gTacticalStatus.Team[ iTeam ].bFirstID; id <= gTacticalStatus.Team[ iTeam ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( pSoldier && pSoldier->bActive )
			list.push_back( pSoldier );
	}
	return( list );
}

// the merc (or the player's vehicle) with that profile; "here": in the loaded sector
static SOLDIERTYPE* Merc( const Line& words, size_t i, BOOLEAN fHere, VRUnseenLog Log )
{
	const INT32 iProfile = Number( words, i, -1 );
	SOLDIERTYPE* pSoldier = ( iProfile >= 0 && iProfile < NUM_PROFILES ) ? FindSoldierByProfileID( (ProfileID)iProfile, FALSE ) : NULL;
	if ( pSoldier && pSoldier->bActive && ( !fHere || ( gfWorldLoaded && pSoldier->bInSector ) ) )
		return( pSoldier );
	Log( "UNSEEN %s: FAULT, profile %d is not %s", Word( words, 0 ).c_str(), iProfile, fHere ? "in the loaded sector" : "there" );
	return( NULL );
}

// the soldiers of the army on the map who are still on their feet, without vehicles and robots
static std::vector<SOLDIERTYPE*> Enemies( void )
{
	std::vector<SOLDIERTYPE*> list;
	const std::vector<SOLDIERTYPE*> team = TeamOf( ENEMY_TEAM );
	for ( size_t i = 0; i < team.size(); ++i )
		if ( team[ i ]->bInSector && team[ i ]->stats.bLife >= OKLIFE && team[ i ]->ubProfile == NO_PROFILE && !ARMED_VEHICLE( team[ i ] ) && !ENEMYROBOT( team[ i ] ) )
			list.push_back( team[ i ] );
	return( list );
}

static SOLDIERTYPE* NearestEnemy( const SOLDIERTYPE* pTo )
{
	SOLDIERTYPE* pNearest = NULL;
	const std::vector<SOLDIERTYPE*> enemies = Enemies();
	for ( size_t i = 0; i < enemies.size(); ++i )
		if ( !pNearest || PythSpacesAway( enemies[ i ]->sGridNo, pTo->sGridNo ) < PythSpacesAway( pNearest->sGridNo, pTo->sGridNo ) )
			pNearest = enemies[ i ];
	return( pNearest );
}

static void Face( SOLDIERTYPE* pSoldier, UINT8 ubDirection )
{
	pSoldier->EVENT_SetSoldierDesiredDirection( ubDirection );
	pSoldier->EVENT_SetSoldierDirection( ubDirection );
}

static INT32 gsMarked = NOWHERE;	// the tile the last "plant" used

// a person, or a vehicle, as one line
static void State( SOLDIERTYPE* p, const std::string& label, VRUnseenLog Log )
{
	std::ostringstream hands;
	const INT32 iSlots[ 2 ] = { HANDPOS, SECONDHANDPOS };
	for ( INT32 i = 0; i < 2; ++i )
	{
		OBJECTTYPE& object = p->inv[ iSlots[ i ] ];
		if ( object.exists() )
			hands << " " << object.usItem << "(" << (INT32)object[ 0 ]->data.objectStatus << "%)";
		else
			hands << " -";
	}
	Log( "UNSEEN state %s: id %d profile %d \"%ls\" team %d side %d on tile %d facing %d; life %d of %d, breath %d of %d, action points %d, agility %d; in his hands%s, shield up %d; collapsed %d, at the wheel %d, passenger %d, disguise %d",
		label.c_str(), (INT32)p->ubID, (INT32)p->ubProfile, p->GetName(), (INT32)p->bTeam, (INT32)p->bSide, (INT32)p->sGridNo, (INT32)p->ubDirection,
		(INT32)p->stats.bLife, (INT32)p->stats.bLifeMax, (INT32)p->bBreath, (INT32)p->bBreathMax, (INT32)p->bActionPoints, (INT32)p->stats.bAgility,
		hands.str().c_str(), (INT32)p->IsRiotShieldEquipped(), (INT32)p->bCollapsed,
		(INT32)( ( p->flags.uiStatusFlags & SOLDIER_DRIVER ) != 0 ), (INT32)( ( p->flags.uiStatusFlags & SOLDIER_PASSENGER ) != 0 ),
		(INT32)( ( p->usSoldierFlagMask & SOLDIER_COVERT_CIV ) ? 1 : ( p->usSoldierFlagMask & SOLDIER_COVERT_SOLDIER ) ? 2 : 0 ) );
	OBJECTTYPE& held = p->inv[ HANDPOS ];
	if ( held.exists() )
	{
		std::ostringstream attached;
		INT32 iCount = 0;
		for ( attachmentList::iterator iter = held[ 0 ]->attachments.begin(); iter != held[ 0 ]->attachments.end(); ++iter )
		{
			if ( !iter->exists() )
				continue;
			attached << " " << iter->usItem << "(" << (INT32)( *iter )[ 0 ]->data.objectStatus << "%)";
			++iCount;
		}
		Log( "UNSEEN state %s: id %d, attached to item %d in his hand: %d item(s)%s", label.c_str(), (INT32)p->ubID, (INT32)held.usItem, iCount,
			attached.str().c_str() );
	}
}

// the nearest tile to another one, within a range, where this soldier can stand; with fSee both tiles see each other,
// with fClear nothing at all stands on it, with fPath he can walk (or drive) there
static INT32 FreeTile( SOLDIERTYPE* pWho, INT32 sFrom, INT16 sNear, INT16 sFar, BOOLEAN fSee, BOOLEAN fClear, BOOLEAN fPath )
{
	INT16 sX = 0, sY = 0;
	ConvertGridNoToXY( sFrom, &sX, &sY );
	for ( INT16 sRange = sNear; sRange <= sFar; ++sRange )
	{
		for ( INT16 dy = -sRange; dy <= sRange; ++dy )
		{
			for ( INT16 dx = -sRange; dx <= sRange; ++dx )
			{
				if ( sX + dx < 0 || sY + dy < 0 || sX + dx >= WORLD_COLS || sY + dy >= WORLD_ROWS )
					continue;
				const INT32 sTile = MAPROWCOLTOPOS( ( sY + dy ), ( sX + dx ) );
				if ( TileIsOutOfBounds( sTile ) || PythSpacesAway( sTile, sFrom ) != sRange || !GridNoOnVisibleWorldTile( sTile ) )
					continue;
				if ( !NewOKDestination( pWho, sTile, TRUE, 0 ) || WhoIsThere2( sTile, 0 ) != NOBODY || TERRAIN_IS_WATER( GetTerrainType( sTile ) ) )
					continue;
				if ( fClear && ( gpWorldLevelData[ sTile ].pStructureHead || gpWorldLevelData[ sTile ].pStructHead ) )
					continue;
				if ( fSee && ( !LocationToLocationLineOfSightTest( sTile, 0, sFrom, 0, TRUE, CALC_FROM_ALL_DIRS ) ||
							   !LocationToLocationLineOfSightTest( sFrom, 0, sTile, 0, TRUE, CALC_FROM_ALL_DIRS ) ) )
					continue;
				if ( fPath && !FindBestPath( pWho, sTile, 0, WALKING, NO_COPYROUTE, 0 ) )
					continue;
				return( sTile );
			}
		}
	}
	return( NOWHERE );
}

// --- people -----------------------------------------------------------------------------------------------------

// enemy <merc> <near> <far> [<n>]: forced: the army's n-th soldier on the map stands in sight of the merc, both face
// each other
static void BringEnemy( const Line& words, VRUnseenLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 1, TRUE, Log );
	if ( !pMerc )
		return;
	const std::vector<SOLDIERTYPE*> enemies = Enemies();
	const INT32 iWhich = Number( words, 4, 1 );
	if ( iWhich < 1 || iWhich > (INT32)enemies.size() )
	{
		Log( "UNSEEN enemy: FAULT, %d soldiers of the army are on their feet, number %d was asked for", (INT32)enemies.size(), iWhich );
		return;
	}
	SOLDIERTYPE* pEnemy = enemies[ iWhich - 1 ];
	INT32 sTile = FreeTile( pEnemy, pMerc->sGridNo, (INT16)Number( words, 2, 4 ), (INT16)Number( words, 3, 8 ), TRUE, FALSE, FALSE );
	if ( sTile == NOWHERE && ( pMerc->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
		sTile = FreeTile( pEnemy, pMerc->sGridNo, (INT16)Number( words, 2, 4 ), (INT16)Number( words, 3, 8 ), FALSE, FALSE, FALSE );	// the car itself may stand in the line of sight
	if ( sTile == NOWHERE || !TeleportSoldier( pEnemy, sTile, TRUE ) )
	{
		Log( "UNSEEN enemy: FAULT, no free tile in sight of profile %d", (INT32)pMerc->ubProfile );
		return;
	}
	Face( pEnemy, (UINT8)GetDirectionFromGridNo( pMerc->sGridNo, pEnemy ) );
	if ( !( pMerc->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
		Face( pMerc, (UINT8)GetDirectionFromGridNo( pEnemy->sGridNo, pMerc ) );
	HandleSight( pEnemy, SIGHT_LOOK | SIGHT_RADIO );
	HandleSight( pMerc, SIGHT_LOOK | SIGHT_RADIO );
	Log( "UNSEEN enemy %d: id %d on tile %d, %d tiles from profile %d; the army knows of an enemy here %d, in combat %d", iWhich, (INT32)pEnemy->ubID, sTile,
		(INT32)PythSpacesAway( sTile, pMerc->sGridNo ), (INT32)pMerc->ubProfile, (INT32)gTacticalStatus.Team[ ENEMY_TEAM ].bAwareOfOpposition,
		(INT32)( ( gTacticalStatus.uiFlags & INCOMBAT ) != 0 ) );
}

// face <profile> <other profile> to|away
static void FaceEachOther( const Line& words, VRUnseenLog Log )
{
	SOLDIERTYPE* pWho = Merc( words, 1, TRUE, Log );
	SOLDIERTYPE* pOther = pWho ? Merc( words, 2, TRUE, Log ) : NULL;
	if ( !pOther )
		return;
	const BOOLEAN fAway = Word( words, 3 ) == "away";
	UINT8 ubDirection = (UINT8)GetDirectionFromGridNo( pOther->sGridNo, pWho );
	if ( fAway )
		ubDirection = (UINT8)( ( ubDirection + NUM_WORLD_DIRECTIONS / 2 ) % NUM_WORLD_DIRECTIONS );
	Face( pWho, ubDirection );
	Log( "UNSEEN face: profile %d faces direction %d, %s profile %d, %d tiles away", (INT32)pWho->ubProfile, (INT32)ubDirection,
		fAway ? "away from" : "toward", (INT32)pOther->ubProfile, (INT32)PythSpacesAway( pWho->sGridNo, pOther->sGridNo ) );
}

// fire <merc> <profile>|enemy [gl]: one aimed shot with the gun in his hand, through the game's own handling of a gun
// used on a tile (HandleItem, as the army's soldiers fire); a player's click adds only the merc's refusals. With "gl" the
// grenade launcher attached to the gun fires, in its weapon mode, as a player's click does (Handle UI: HandleItem with the
// launcher in place of the gun)
static void Fire( const Line& words, VRUnseenLog Log )
{
	SOLDIERTYPE* pShooter = Merc( words, 1, TRUE, Log );
	if ( !pShooter )
		return;
	SOLDIERTYPE* pTarget = Word( words, 2 ) == "enemy" ? NearestEnemy( pShooter ) : Merc( words, 2, TRUE, Log );
	const UINT16 usGun = pShooter->inv[ HANDPOS ].exists() ? pShooter->inv[ HANDPOS ].usItem : (UINT16)NOTHING;
	if ( !pTarget || !( Item[ usGun ].usItemClass & IC_GUN ) )
	{
		Log( "UNSEEN fire: FAULT, no target, or no gun in the hand of profile %d (item %d)", (INT32)pShooter->ubProfile, (INT32)usGun );
		return;
	}
	const BOOLEAN fLauncher = Word( words, 3 ) == "gl";
	UINT16 usLauncher = NOTHING, usGrenade = NOTHING;
	if ( fLauncher )
	{
		usLauncher = IsGrenadeLauncherAttached( &pShooter->inv[ HANDPOS ] ) ? GetAttachedGrenadeLauncher( &pShooter->inv[ HANDPOS ] ) : (UINT16)NOTHING;
		OBJECTTYPE* pGrenade = ( usLauncher != NOTHING ) ? FindLaunchableAttachment( &pShooter->inv[ HANDPOS ], usLauncher ) : NULL;
		usGrenade = ( pGrenade && pGrenade->exists() ) ? pGrenade->usItem : (UINT16)NOTHING;
		Log( "UNSEEN fire gl: on item %d the launcher is item %d \"%ls\", its grenade item %d \"%ls\"", (INT32)usGun, (INT32)usLauncher,
			usLauncher != NOTHING ? Item[ usLauncher ].szItemName : L"-", (INT32)usGrenade, usGrenade != NOTHING ? Item[ usGrenade ].szItemName : L"-" );
		if ( usLauncher == NOTHING || usGrenade == NOTHING )
		{
			Log( "UNSEEN fire gl: FAULT, no grenade launcher with a grenade on the gun of profile %d", (INT32)pShooter->ubProfile );
			return;
		}
	}
	pShooter->bDoBurst = 0;
	pShooter->bDoAutofire = 0;
	pShooter->bWeaponMode = fLauncher ? WM_ATTACHED_GL : WM_NORMAL;
	pShooter->bAimShotLocation = AIM_SHOT_TORSO;
	pShooter->aiData.bAimTime = 4;
	pShooter->bTargetLevel = pTarget->pathing.bLevel;
	const INT32 iRounds = pShooter->inv[ HANDPOS ][ 0 ]->data.gun.ubGunShotsLeft;
	const INT32 iResult = HandleItem( pShooter, pTarget->sGridNo, pTarget->pathing.bLevel, fLauncher ? usLauncher : usGun, FALSE );
	Log( fLauncher ? "UNSEEN fire: profile %d fires the grenade launcher on item %d (gun's own rounds %d) at id %d, %d tiles away: %s (%d)"
		: "UNSEEN fire: profile %d fires item %d (%d rounds) at id %d, %d tiles away: %s (%d)", (INT32)pShooter->ubProfile, (INT32)usGun, iRounds, (INT32)pTarget->ubID,
		(INT32)PythSpacesAway( pShooter->sGridNo, pTarget->sGridNo ), iResult == ITEM_HANDLE_OK ? "under way" : "NOT FIRED", iResult );
}

// bare <merc>: forced: everything he carries lies at his feet
static void Bare( const Line& words, VRUnseenLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 1, TRUE, Log );
	if ( !pMerc )
		return;
	INT32 iItems = 0;
	const UINT16 usHeld = pMerc->inv[ HANDPOS ].exists() ? pMerc->inv[ HANDPOS ].usItem : (UINT16)NOTHING;
	for ( UINT32 i = 0; i < pMerc->inv.size(); ++i )
	{
		if ( !pMerc->inv[ i ].exists() )
			continue;
		AddItemToPool( pMerc->sGridNo, &pMerc->inv[ i ], 1, pMerc->pathing.bLevel, 0, -1 );
		DeleteObj( &pMerc->inv[ i ] );
		++iItems;
	}
	pMerc->ReLoadSoldierAnimationDueToHandItemChange( usHeld, NOTHING );
	Log( "UNSEEN bare: %d things of profile %d lie on tile %d", iItems, (INT32)pMerc->ubProfile, (INT32)pMerc->sGridNo );
}

// down <merc>: forced: he loses blood until he collapses with 10 life left. A merc who dies of a wound nobody inflicted
// while he still stands leaves no body in 1.13 (CheckForAndHandleSoldierDeath has no such animation), so "down" goes
// before "kill" where a body is wanted
static void Down( const Line& words, VRUnseenLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 1, TRUE, Log );
	if ( !pMerc )
		return;
	if ( pMerc->stats.bLife > 10 )
		pMerc->SoldierTakeDamage( ANIM_STAND, (INT16)( pMerc->stats.bLife - 10 ), 0, TAKE_DAMAGE_BLOODLOSS, NOBODY, NOWHERE, 0, TRUE );
	Log( "UNSEEN down: profile %d has %d life, collapsed %d; blood and gore on %d (without it he leaves no body)", (INT32)pMerc->ubProfile, (INT32)pMerc->stats.bLife,
		(INT32)pMerc->bCollapsed, (INT32)gGameSettings.fOptions[ TOPTION_BLOOD_N_GORE ] );
}

// clothes <merc> <item>: he puts on these clothes, as with a click on him, and is disguised by them if the game lets him
static void PutOnClothes( const Line& words, VRUnseenLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 1, TRUE, Log );
	const INT32 iItem = Number( words, 2, 0 );
	if ( !pMerc || iItem <= 0 || iItem >= MAXITEMS )
		return;
	const BOOLEAN fOn = ApplyClothes( pMerc, (UINT16)iItem, 100 );
	pMerc->Disguise();
	Log( "UNSEEN clothes: profile %d, item %d %ls: %s; disguised as %s; he would pass as a civilian %d; curfew value of the sector %d (2: civilians are always suspicious)",
		(INT32)pMerc->ubProfile, iItem, Item[ iItem ].szItemName, fOn ? "on" : "NOT PUT ON",
		( pMerc->usSoldierFlagMask & SOLDIER_COVERT_CIV ) ? "a civilian" : ( pMerc->usSoldierFlagMask & SOLDIER_COVERT_SOLDIER ) ? "a soldier" : "NOBODY",
		(INT32)pMerc->LooksLikeACivilian(), (INT32)SectorExternalData[ SECTOR( pMerc->sSectorX, pMerc->sSectorY ) ][ 0 ].usCurfewValue );
}

// assign <merc> <job>: as the assignment menu does it
static void Assign( const Line& words, VRUnseenLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 1, FALSE, Log );
	if ( !pMerc )
		return;
	const std::string job = Word( words, 2 );
	if ( job == "squad" )
	{
		AddCharacterToAnySquad( pMerc );
		Log( "UNSEEN assign: profile %d is back on squad %d", (INT32)pMerc->ubProfile, (INT32)pMerc->bAssignment + 1 );
		return;
	}
	INT32 iJob = -1;
	BOOLEAN fMay = FALSE;
	if ( job == "doctor" )			{ iJob = DOCTOR;				fMay = CanCharacterDoctor( pMerc ); }
	else if ( job == "patient" )	{ iJob = PATIENT;				fMay = CanCharacterPatient( pMerc ); }
	else if ( job == "diagnose" )	{ iJob = DISEASE_DIAGNOSE;		fMay = CanCharacterDiagnoseDisease( pMerc ); }
	else if ( job == "treat" )		{ iJob = DISEASE_DOCTOR_SECTOR;	fMay = CanCharacterTreatSectorDisease( pMerc ); }
	else if ( job == "bury" )		{ iJob = BURIAL;				fMay = CanCharacterBurial( pMerc ); }
	else if ( job == "fortify" )	{ iJob = FORTIFICATION;			fMay = CanCharacterFortify( pMerc ); }
	if ( iJob < 0 || !fMay )
	{
		Log( "UNSEEN assign: profile %d, \"%s\": %s", (INT32)pMerc->ubProfile, job.c_str(), iJob < 0 ? "FAULT, no such job" : "the game does NOT let him" );
		return;
	}
	pMerc->bOldAssignment = pMerc->bAssignment;
	SetTimeOfAssignmentChangeForMerc( pMerc );
	RemoveCharacterFromSquads( pMerc );
	ChangeSoldiersAssignment( pMerc, (INT8)iJob );
	AssignMercToAMovementGroup( pMerc );
	Log( "UNSEEN assign: profile %d is now on \"%ls\" (%d)", (INT32)pMerc->ubProfile, pAssignmentStrings[ pMerc->bAssignment ], (INT32)pMerc->bAssignment );
}

// --- disease ----------------------------------------------------------------------------------------------------

static void DiseaseReport( const std::string& label, VRUnseenLog Log )
{
	Log( "UNSEEN disease report %s: day %d %02d:%02d; disease on %d, in sectors %d, money %d, W.H.O. subscribed %d, its data open %d", label.c_str(), (INT32)GetWorldDay(),
		(INT32)GetWorldHour(), (INT32)guiMin, (INT32)gGameExternalOptions.fDisease, (INT32)gGameExternalOptions.fDiseaseStrategic, (INT32)LaptopSaveInfo.iCurrentBalance,
		(INT32)gubFact[ FACT_DISEASE_WHODATA_SUBSCRIBED ], (INT32)gubFact[ FACT_DISEASE_WHODATA_ACCESS ] );
	const std::vector<SOLDIERTYPE*> mercs = TeamOf( OUR_TEAM );
	for ( size_t i = 0; i < mercs.size(); ++i )
	{
		SOLDIERTYPE* p = mercs[ i ];
		if ( p->flags.uiStatusFlags & SOLDIER_VEHICLE )
			continue;
		std::ostringstream ill;
		for ( INT32 d = 0; d < NUM_DISEASES; ++d )
		{
			if ( p->sDiseasePoints[ d ] <= 0 )
				continue;
			char part[ 200 ];
			sprintf( part, "; %ls %d of %d%s%s", Disease[ d ].szName, (INT32)p->sDiseasePoints[ d ], (INT32)Disease[ d ].sInfectionPtsFull,
				( p->sDiseaseFlag[ d ] & SOLDIERDISEASE_DIAGNOSED ) ? ", known" : ", not known", ( p->sDiseaseFlag[ d ] & SOLDIERDISEASE_OUTBREAK ) ? ", broken out" : "" );
			ill << part;
		}
		Log( "UNSEEN   %d \"%ls\": life %d of %d, breath limit %d, morale %d, assignment %d (asleep %d)%s", (INT32)p->ubProfile, p->GetName(), (INT32)p->stats.bLife,
			(INT32)p->stats.bLifeMax, (INT32)p->bBreathMax, (INT32)p->aiData.bMorale, (INT32)p->bAssignment, (INT32)p->flags.fMercAsleep, ill.str().empty() ? "; healthy" : ill.str().c_str() );
	}
	if ( gWorldSectorX > 0 && gWorldSectorY > 0 )
	{
		const SECTORINFO& sector = SectorInfo[ SECTOR( gWorldSectorX, gWorldSectorY ) ];
		INT32 iCorpses = 0;
		for ( INT32 i = 0; i < giNumRottingCorpse; ++i )
			iCorpses += gRottingCorpse[ i ].fActivated ? 1 : 0;
		Log( "UNSEEN   sector %s: disease points %.1f of %.0f, known to the player %d, corpses on the map %d", SectorText( SECTOR( gWorldSectorX, gWorldSectorY ) ).c_str(),
			sector.fDiseasePoints, DISEASE_MAX_SECTOR, (INT32)( ( sector.usInfectionFlag & SECTORDISEASE_DIAGNOSED_PLAYER ) != 0 ), iCorpses );
	}
}

// the game's own check of an infection by a corpse, that many times; what he had before is put back
static void DiseaseOdds( const Line& words, VRUnseenLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 2, FALSE, Log );
	const INT32 iTimes = Number( words, 3, 20000 );
	if ( !pMerc || iTimes < 1 || iTimes > 100000 )
		return;
	INT16 sPoints[ NUM_DISEASES ];
	UINT8 ubFlags[ NUM_DISEASES ];
	INT32 iCaught[ NUM_DISEASES ];
	for ( INT32 d = 0; d < NUM_DISEASES; ++d )
	{
		sPoints[ d ] = pMerc->sDiseasePoints[ d ];
		ubFlags[ d ] = pMerc->sDiseaseFlag[ d ];
		iCaught[ d ] = 0;
	}
	for ( INT32 i = 0; i < iTimes; ++i )
	{
		for ( INT32 d = 0; d < NUM_DISEASES; ++d )
		{
			pMerc->sDiseasePoints[ d ] = 0;
			pMerc->sDiseaseFlag[ d ] = 0;
		}
		HandlePossibleInfection( pMerc, NULL, INFECTION_TYPE_CONTACT_CORPSE );
		for ( INT32 d = 0; d < NUM_DISEASES; ++d )
			iCaught[ d ] += pMerc->sDiseasePoints[ d ] > 0 ? 1 : 0;
	}
	std::ostringstream out;
	for ( INT32 d = 0; d < NUM_DISEASES; ++d )
	{
		pMerc->sDiseasePoints[ d ] = sPoints[ d ];
		pMerc->sDiseaseFlag[ d ] = ubFlags[ d ];
		const FLOAT dTable = Disease[ d ].dInfectionChance[ INFECTION_TYPE_CONTACT_CORPSE ];
		if ( dTable <= 0 && !iCaught[ d ] )
			continue;
		char part[ 200 ];
		sprintf( part, "; %ls %.2f%% (the table says %.2f)", Disease[ d ].szName, 100.0 * iCaught[ d ] / iTimes, dTable );
		out << part;
	}
	Log( "UNSEEN disease odds: profile %d handles a corpse %d times, protection %.0f%%, resistance %d%%%s", (INT32)pMerc->ubProfile, iTimes,
		100.0f * pMerc->GetDiseaseContactProtection(), (INT32)pMerc->GetDiseaseResistance(), out.str().c_str() );
}

static void DiseaseStep( const Line& words, VRUnseenLog Log )
{
	const std::string what = Word( words, 1 );
	if ( what == "report" )
		DiseaseReport( Word( words, 2 ), Log );
	else if ( what == "odds" )
		DiseaseOdds( words, Log );
	else if ( what == "infect" || what == "points" )
	{
		// forced: he catches it now (its first points), or has so many points more
		SOLDIERTYPE* pMerc = Merc( words, 2, FALSE, Log );
		const INT32 iDisease = Number( words, 3, -1 );
		if ( !pMerc || iDisease < 0 || iDisease >= NUM_DISEASES )
			return;
		if ( what == "infect" )
			pMerc->Infect( (UINT8)iDisease );
		else
			pMerc->AddDiseasePoints( (UINT8)iDisease, Number( words, 4, 0 ) );
		Log( "UNSEEN disease %s: profile %d has %d points of %ls, known %d, broken out %d", what.c_str(), (INT32)pMerc->ubProfile, (INT32)pMerc->sDiseasePoints[ iDisease ],
			Disease[ iDisease ].szName, (INT32)( ( pMerc->sDiseaseFlag[ iDisease ] & SOLDIERDISEASE_DIAGNOSED ) != 0 ),
			(INT32)( ( pMerc->sDiseaseFlag[ iDisease ] & SOLDIERDISEASE_OUTBREAK ) != 0 ) );
	}
	else if ( what == "age" )
	{
		// forced: every corpse on the map has lain there for so many hours more
		const UINT32 uiMinutes = (UINT32)Number( words, 2, 0 ) * 60;
		INT32 iCorpses = 0;
		for ( INT32 i = 0; i < giNumRottingCorpse; ++i )
		{
			if ( !gRottingCorpse[ i ].fActivated )
				continue;
			// 1.13 takes the difference from the clock without a sign, so the time of death may lie before the first day
			gRottingCorpse[ i ].def.uiTimeOfDeath -= uiMinutes;
			++iCorpses;
		}
		Log( "UNSEEN disease age: %d corpses are %d hours older; one is gone after %d hours", iCorpses, (INT32)( uiMinutes / 60 ),
			(INT32)( gGameExternalOptions.usCorpseDelayUntilDoneRotting / 60 ) );
	}
	else
		Log( "UNSEEN disease: FAULT, not understood" );
}

// --- the W.H.O.'s and MeLoDY's sites ----------------------------------------------------------------------------

static void SitePage( const Line& words, VRUnseenLog Log )
{
	const std::string site = Word( words, 0 ), page = Word( words, 1 );
	const BOOLEAN fWho = site == "who";
	if ( guiCurrentScreen != LAPTOP_SCREEN )
	{
		Log( "UNSEEN %s: FAULT, the laptop is not open", site.c_str() );
		return;
	}
	const INT32 iBookmark = fWho ? WHO_BOOKMARK : MERCCOMPARE_BOOKMARK;
	const INT32 iFirst = fWho ? LAPTOP_MODE_WHO_MAIN : LAPTOP_MODE_MERCCOMPARE_MAIN;
	const INT32 iLast = fWho ? LAPTOP_MODE_WHO_TIPS : LAPTOP_MODE_MERCCOMPARE_CUSTOMERS;
	MOUSE_REGION region;
	memset( &region, 0, sizeof( region ) );
	if ( page == "main" )
	{
		Log( "UNSEEN %s: bookmark there %d", site.c_str(), (INT32)IsBookMarkSet( iBookmark ) );
		GoToWebPage( iBookmark );
	}
	else if ( fWho && page == "press" )
	{
		// the subscription's button
		if ( guiCurrentLaptopMode != LAPTOP_MODE_WHO_CONTRACT )
		{
			Log( "UNSEEN who press: FAULT, the laptop does not show the subscription page (page %d)", (INT32)guiCurrentLaptopMode );
			return;
		}
		const INT32 iBefore = LaptopSaveInfo.iCurrentBalance;
		SelectLinkRegionCallBack_WHO_Contract( &region, MSYS_CALLBACK_REASON_LBUTTON_UP );
		Log( "UNSEEN who press: subscribed %d, data open %d, money %d, was %d", (INT32)gubFact[ FACT_DISEASE_WHODATA_SUBSCRIBED ],
			(INT32)gubFact[ FACT_DISEASE_WHODATA_ACCESS ], (INT32)LaptopSaveInfo.iCurrentBalance, iBefore );
		return;
	}
	else if ( page == "link" )
	{
		// a click on one of the links at the top of the site, which only reads the number the region carries
		const INT32 iLink = Number( words, 2, -1 );
		if ( (INT32)guiCurrentLaptopMode < iFirst || (INT32)guiCurrentLaptopMode > iLast || iLink < 0 || iLink > iLast - iFirst )
		{
			Log( "UNSEEN %s link: FAULT, the laptop shows page %d, the site's are %d to %d", site.c_str(), (INT32)guiCurrentLaptopMode, iFirst, iLast );
			return;
		}
		MSYS_SetRegionUserData( &region, 0, iLink );
		if ( fWho )
			SelectLinkRegionCallBack_WHO( &region, MSYS_CALLBACK_REASON_LBUTTON_UP );
		else
			SelectLinkRegionCallBack_MercCompare( &region, MSYS_CALLBACK_REASON_LBUTTON_UP );
	}
	else
	{
		Log( "UNSEEN %s: FAULT, not understood", site.c_str() );
		return;
	}
	Log( "UNSEEN %s %s: the laptop goes to page %d (the site's are %d to %d)", site.c_str(), page.c_str(), (INT32)guiCurrentLaptopMode, iFirst, iLast );
}

// --- opinions ---------------------------------------------------------------------------------------------------

// opinion <merc> <merc> [<label>]: what each thinks of the other, and how much of it comes from what happened
static void Opinion( const Line& words, VRUnseenLog Log )
{
	SOLDIERTYPE* pPair[ 2 ];
	pPair[ 0 ] = Merc( words, 1, FALSE, Log );
	pPair[ 1 ] = pPair[ 0 ] ? Merc( words, 2, FALSE, Log ) : NULL;
	if ( !pPair[ 1 ] )
		return;
	for ( INT32 i = 0; i < 2; ++i )
	{
		const ProfileID a = pPair[ i ]->ubProfile, b = pPair[ 1 - i ]->ubProfile;
		std::ostringstream events;
		for ( UINT8 ubEvent = 0; ubEvent < OPINIONEVENT_MAX; ++ubEvent )
		{
			const INT32 iWorth = GetDynamicOpinion( a, b, ubEvent );
			if ( iWorth )
				events << " " << (INT32)ubEvent << "(" << iWorth << ")";
		}
		Log( "UNSEEN opinion %s: \"%ls\" of \"%ls\": %d in all; by birth %d; from today %d, yesterday %d, two days ago %d, three %d, remembered for good %d; events, by number and worth:%s; morale %d",
			Word( words, 3 ).c_str(), gMercProfiles[ a ].zNickname, gMercProfiles[ b ].zNickname, (INT32)SoldierRelation( pPair[ i ], pPair[ 1 - i ] ),
			(INT32)gMercProfiles[ a ].bMercOpinion[ b ], (INT32)GetDynamicOpinionDay( a, b, 0 ), (INT32)GetDynamicOpinionDay( a, b, 1 ), (INT32)GetDynamicOpinionDay( a, b, 2 ),
			(INT32)GetDynamicOpinionDay( a, b, 3 ), (INT32)gMercProfiles[ a ].sDynamicOpinionLongTerm[ b ], events.str().empty() ? " none" : events.str().c_str(),
			(INT32)pPair[ i ]->aiData.bMorale );
	}
}

// --- weather ----------------------------------------------------------------------------------------------------

static const char* const gszWeather[] = { "none", "rain", "thunderstorm", "sandstorm", "snow" };
static_assert( sizeof( gszWeather ) / sizeof( gszWeather[ 0 ] ) == WEATHER_FORECAST_MAX, "1.13's list of weathers changed" );

// what the game has queued by its own daily forecast, and whether each sector may have it at all
static void Forecast( VRUnseenLog Log )
{
	const INT32 iEvents[ 4 ] = { EVENT_WEATHER_SHOWERS, EVENT_WEATHER_THUNDERSHOWERS, EVENT_WEATHER_SANDSTORM, EVENT_WEATHER_SNOW };
	for ( INT32 k = 0; k < 4; ++k )
	{
		std::ostringstream where;
		INT32 iCount = 0, iWrong = 0;
		for ( const STRATEGICEVENT* pEvent = gpEventList; pEvent; pEvent = pEvent->next )
		{
			if ( pEvent->ubCallbackID != iEvents[ k ] )
				continue;
			const INT32 iSector = (INT32)( pEvent->uiParam & 255 );
			const SECTOR_EXT_DATA& data = SectorExternalData[ iSector ][ 0 ];
			const INT32 iChance = k < 2 ? (INT32)data.rainchance : k == 2 ? (INT32)data.sandstormchance : (INT32)data.snowchance;
			++iCount;
			iWrong += iChance ? 0 : 1;
			const INT32 iMinutes = (INT32)( pEvent->uiTimeStamp / 60 );	// the queue counts in seconds
			char part[ 48 ];
			sprintf( part, " %s(day %d %02d:%02d)", SectorText( iSector ).c_str(), iMinutes / 1440, iMinutes % 1440 / 60, iMinutes % 60 );
			if ( iCount <= 25 )
				where << part;
		}
		Log( "UNSEEN weather forecast day %d: %s %d times%s%s", (INT32)GetWorldDay(), gszWeather[ k + 1 ], iCount, where.str().c_str(),
			iWrong ? " (FAULT: some of these sectors have no chance of it)" : "" );
	}
}

static void Weather( const Line& words, VRUnseenLog Log )
{
	const std::string what = Word( words, 1 );
	if ( what == "forecast" )
	{
		Forecast( Log );
		return;
	}
	if ( !SurfaceLoaded() )
	{
		Log( "UNSEEN weather: FAULT, no surface sector is loaded" );
		return;
	}
	const UINT8 ubSector = (UINT8)SECTOR( gWorldSectorX, gWorldSectorY );
	if ( what == "set" )
	{
		for ( UINT8 ub = 0; ub < WEATHER_FORECAST_MAX; ++ub )
		{
			if ( Word( words, 2 ) != gszWeather[ ub ] )
				continue;
			ChangeWeather( ubSector, ub );
			Log( "UNSEEN weather set: forced, as the game's event does it; in %s it is now \"%s\"", SectorText( ubSector ).c_str(), gszWeather[ GetWeatherInCurrentSector() ] );
			return;
		}
		Log( "UNSEEN weather set: FAULT, no such weather" );
		return;
	}
	if ( what != "report" )
	{
		Log( "UNSEEN weather: FAULT, not understood" );
		return;
	}
	const UINT8 ubNow = GetWeatherInCurrentSector();
	const SECTOR_EXT_DATA& data = SectorExternalData[ ubSector ][ 0 ];
	Log( "UNSEEN weather report %s: %s has \"%s\"; its chances: rain %d, sandstorm %d, snow %d; light %d; settings for this weather: sight -%.2f, hearing -%.2f, breath gained -%.2f, guns' reliability -%d",
		Word( words, 2 ).c_str(), SectorText( ubSector ).c_str(), gszWeather[ ubNow ], (INT32)data.rainchance, (INT32)data.sandstormchance,
		(INT32)data.snowchance, (INT32)GetTimeOfDayAmbientLightLevel(), gGameExternalOptions.dVisDistDecrease[ ubNow ],
		gGameExternalOptions.dHearingReduction[ ubNow ], gGameExternalOptions.dBreathGainReduction[ ubNow ], (INT32)gGameExternalOptions.ubWeaponReliabilityReduction[ ubNow ] );
	const std::vector<SOLDIERTYPE*> mercs = TeamOf( OUR_TEAM );
	for ( size_t i = 0; i < mercs.size(); ++i )
	{
		SOLDIERTYPE* p = mercs[ i ];
		if ( !p->bInSector || ( p->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
			continue;
		// toward a tile ten steps straight ahead of him
		INT32 sAhead = p->sGridNo;
		for ( INT32 n = 0; n < 10; ++n )
			sAhead = NewGridNo( sAhead, (UINT16)DirectionInc( p->ubDirection ) );
		Log( "UNSEEN   %d \"%ls\": sees %d tiles ahead, hearing %d, Survival trait %d", (INT32)p->ubProfile, p->GetName(), (INT32)p->GetMaxDistanceVisible( sAhead, 0, CALC_FROM_WANTED_DIR ),
			(INT32)DecideHearing( p ), (INT32)NUM_SKILL_TRAITS( p, SURVIVAL_NT ) );
	}
}

// --- traps and mines --------------------------------------------------------------------------------------------

static INT32 BombsAt( INT32 sTile )
{
	INT32 iBombs = 0;
	for ( UINT32 i = 0; gWorldBombs && i < guiNumWorldBombs; ++i )
		if ( gWorldBombs[ i ].fExists && gWorldItems[ gWorldBombs[ i ].iItemIndex ].sGridNo == sTile )
			++iBombs;
	return( iBombs );
}

// plant <merc> <item> <for profile> [hidden]: the merc is put beside a clear tile that the other one can reach, and lays
// the item there, as at the end of the planting animation; it can fail, then he tries again. "hidden": forced: the
// player's side forgets it and nobody finds it, because in 1.13 a merc always stops before a trap his side knows of
static void Plant( const Line& words, VRUnseenLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 1, TRUE, Log );
	const INT32 iItem = Number( words, 2, 0 );
	SOLDIERTYPE* pFor = pMerc ? Merc( words, 3, TRUE, Log ) : NULL;
	if ( !pFor || iItem <= 0 || iItem >= MAXITEMS )
		return;
	const INT32 sTile = FreeTile( pFor, pFor->sGridNo, 6, 14, FALSE, TRUE, TRUE );
	const INT32 sStand = sTile == NOWHERE ? NOWHERE : FreeTile( pMerc, sTile, 1, 2, FALSE, FALSE, FALSE );
	if ( sStand == NOWHERE || !TeleportSoldier( pMerc, sStand, TRUE ) )
	{
		Log( "UNSEEN plant: FAULT, no clear tile that profile %d can reach", (INT32)pFor->ubProfile );
		return;
	}
	Face( pMerc, (UINT8)GetDirectionFromGridNo( sTile, pMerc ) );
	INT32 iTries = 0;
	while ( !BombsAt( sTile ) && iTries < 10 && pMerc->stats.bLife >= OKLIFE )
	{
		++iTries;
		DeleteObj( &pMerc->inv[ HANDPOS ] );
		CreateItem( (UINT16)iItem, 100, &pMerc->inv[ HANDPOS ] );
		HandleSoldierDropBomb( pMerc, sTile );
	}
	const BOOLEAN fHidden = Word( words, 4 ) == "hidden";
	if ( fHidden )
	{
		RemoveBlueFlag( sTile, 0 );
		for ( UINT32 i = 0; gWorldBombs && i < guiNumWorldBombs; ++i )
		{
			if ( !gWorldBombs[ i ].fExists || gWorldItems[ gWorldBombs[ i ].iItemIndex ].sGridNo != sTile )
				continue;
			OBJECTTYPE& object = gWorldItems[ gWorldBombs[ i ].iItemIndex ].object;
			object.fFlags &= ~OBJECT_KNOWN_TO_BE_TRAPPED;
			object[ 0 ]->data.bTrap = 100;	// above what any merc can notice
		}
	}
	// he steps aside, out of the blast
	const INT32 sAway = FreeTile( pMerc, sTile, 9, 16, FALSE, FALSE, FALSE );
	if ( sAway != NOWHERE )
		TeleportSoldier( pMerc, sAway, TRUE );
	gsMarked = sTile;
	Log( "UNSEEN plant: profile %d lays item %d %ls on tile %d: %s after %d tries; the player knows of it %d", (INT32)pMerc->ubProfile, iItem, Item[ iItem ].szItemName, sTile,
		BombsAt( sTile ) ? "armed" : "FAULT, NOT ARMED", iTries, (INT32)( ( gpWorldLevelData[ sTile ].uiFlags & MAPELEMENT_PLAYER_MINE_PRESENT ) != 0 ) );
}

static void PlantReport( const Line& words, VRUnseenLog Log )
{
	if ( gsMarked == NOWHERE )
	{
		Log( "UNSEEN planted: FAULT, nothing was planted" );
		return;
	}
	std::ostringstream items;
	for ( UINT32 i = 0; i < guiNumWorldItems; ++i )
		if ( gWorldItems[ i ].fExists && gWorldItems[ i ].sGridNo == gsMarked )
			items << " " << gWorldItems[ i ].object.usItem << ( ( gWorldItems[ i ].usFlags & WORLD_ITEM_ARMED_BOMB ) ? "(armed)" : "" );
	const SoldierID id = WhoIsThere2( gsMarked, 0 );
	Log( "UNSEEN planted %s: tile %d: armed things %d; on the ground there:%s; someone stands on it: %d (-1: nobody)", Word( words, 1 ).c_str(), gsMarked, BombsAt( gsMarked ),
		items.str().empty() ? " nothing" : items.str().c_str(), id == NOBODY ? -1 : (INT32)id );
}

// aside <merc> [<merc> ...]: forced: they stand 14 to 24 tiles from the tile last planted, out of the way and the blast
static void Aside( const Line& words, VRUnseenLog Log )
{
	for ( size_t i = 1; i < words.size(); ++i )
	{
		SOLDIERTYPE* pMerc = Merc( words, i, TRUE, Log );
		if ( !pMerc )
			continue;
		const INT32 sTile = gsMarked == NOWHERE ? NOWHERE : FreeTile( pMerc, gsMarked, 14, 24, FALSE, FALSE, FALSE );
		const BOOLEAN fGone = sTile != NOWHERE && TeleportSoldier( pMerc, sTile, TRUE );
		Log( "UNSEEN aside: profile %d %s tile %d", (INT32)pMerc->ubProfile, fGone ? "stands on" : "FAULT, stays on", (INT32)pMerc->sGridNo );
	}
}

// go <profile>|enemy planted|enemy|far|<tile> [ram]: a merc walks there, or the player's vehicle drives there, as a click
// sends them (with "ram" as a click with Shift held: through people and weak things)
static void Go( const Line& words, VRUnseenLog Log )
{
	SOLDIERTYPE* pWho = NULL;
	if ( Word( words, 1 ) == "enemy" )
	{
		const std::vector<SOLDIERTYPE*> enemies = Enemies();
		pWho = enemies.empty() ? NULL : enemies[ 0 ];
		if ( !pWho )
			Log( "UNSEEN go: FAULT, no soldier of the army is on his feet" );
	}
	else
		pWho = Merc( words, 1, TRUE, Log );
	if ( !pWho )
		return;
	const std::string where = Word( words, 2 );
	const BOOLEAN fVehicle = ( pWho->flags.uiStatusFlags & SOLDIER_VEHICLE ) != 0;
	const BOOLEAN fRam = fVehicle && Word( words, 3 ) == "ram";
	INT32 sTile = NOWHERE;
	if ( where == "planted" )
		sTile = gsMarked;
	else if ( where == "enemy" )
	{
		const SOLDIERTYPE* pEnemy = NearestEnemy( pWho );
		sTile = pEnemy ? pEnemy->sGridNo : NOWHERE;
	}
	else if ( where == "far" )
		sTile = FreeTile( pWho, pWho->sGridNo, 5, 12, FALSE, FALSE, TRUE );
	else
		sTile = Number( words, 2, NOWHERE );
	if ( sTile == NOWHERE || TileIsOutOfBounds( sTile ) )
	{
		Log( "UNSEEN go: FAULT, nowhere to go" );
		return;
	}
	if ( fVehicle )
	{
		if ( !DoesVehicleHaveAnyPassengers( pWho->bVehicleID ) )
		{
			Log( "UNSEEN go: FAULT, nobody is in the vehicle" );
			return;
		}
		if ( fRam )
			pWho->usSoldierFlagMask2 |= SOLDIER_RAM_THROUGH_OBSTACLES;
		else
			pWho->usSoldierFlagMask2 &= ~SOLDIER_RAM_THROUGH_OBSTACLES;
	}
	// the path finder looks at the Shift key itself
	const BOOLEAN fShift = gfKeyState[ SHIFT ];
	gfKeyState[ SHIFT ] = fRam ? TRUE : fShift;
	const INT32 iCost = FindBestPath( pWho, sTile, pWho->pathing.bLevel, WALKING, NO_COPYROUTE, 0 );
	pWho->usUIMovementMode = WALKING;
	const INT32 sFrom = pWho->sGridNo;
	const BOOLEAN fOff = pWho->EVENT_InternalGetNewSoldierPath( sTile, WALKING, pWho->bTeam == OUR_TEAM, TRUE );
	gfKeyState[ SHIFT ] = fShift;
	Log( "UNSEEN go: id %d, profile %d, from tile %d to tile %d, %d tiles%s; the path costs %d (0: there is none); %s; action points %d", (INT32)pWho->ubID, (INT32)pWho->ubProfile,
		sFrom, sTile, (INT32)PythSpacesAway( sFrom, sTile ), fRam ? ", ramming" : "", iCost, fOff ? "off" : "FAULT, HE DOES NOT GO", (INT32)pWho->bActionPoints );
	if ( fOff )
		return;
	// who may be in the way
	for ( INT32 iTeam = 0; iTeam < MAXTEAMS; ++iTeam )
	{
		const std::vector<SOLDIERTYPE*> team = TeamOf( iTeam );
		for ( size_t i = 0; i < team.size(); ++i )
			if ( team[ i ] != pWho && team[ i ]->bInSector && PythSpacesAway( team[ i ]->sGridNo, sTile ) <= 4 )
				Log( "UNSEEN   near that tile: id %d, profile %d, on tile %d", (INT32)team[ i ]->ubID, (INT32)team[ i ]->ubProfile, (INT32)team[ i ]->sGridNo );
	}
}

// --- turncoats --------------------------------------------------------------------------------------------------

static void TurncoatReport( const std::string& label, VRUnseenLog Log )
{
	const std::vector<SOLDIERTYPE*> enemies = TeamOf( ENEMY_TEAM ), militia = TeamOf( MILITIA_TEAM );
	INT32 iSecret = 0, iMilitia = 0;
	for ( size_t i = 0; i < enemies.size(); ++i )
	{
		const SOLDIERTYPE* p = enemies[ i ];
		if ( !p->bInSector )
			continue;
		const BOOLEAN fSecret = ( p->usSoldierFlagMask2 & SOLDIER_TURNCOAT ) != 0;
		iSecret += fSecret ? 1 : 0;
		Log( "UNSEEN   enemy id %d on tile %d: life %d, level %d, class %d, a turncoat %d, alert %d", (INT32)p->ubID, (INT32)p->sGridNo, (INT32)p->stats.bLife,
			(INT32)p->stats.bExpLevel, (INT32)p->ubSoldierClass, (INT32)fSecret, (INT32)p->aiData.bAlertStatus );
	}
	for ( size_t i = 0; i < militia.size(); ++i )
		iMilitia += ( militia[ i ]->bInSector && militia[ i ]->stats.bLife > 0 ) ? 1 : 0;
	Log( "UNSEEN turncoat report %s: turncoats %d among the enemies here, militia %d; the setting is on %d; the army knows of an enemy here %d, in combat %d; money %d, intel %.0f",
		label.c_str(), iSecret, iMilitia, (INT32)gSkillTraitValues.fCOTurncoats, (INT32)gTacticalStatus.Team[ ENEMY_TEAM ].bAwareOfOpposition,
		(INT32)( ( gTacticalStatus.uiFlags & INCOMBAT ) != 0 ), (INT32)LaptopSaveInfo.iCurrentBalance, GetIntel() );
}

static void Turncoat( const Line& words, VRUnseenLog Log )
{
	const std::string what = Word( words, 1 );
	if ( what == "report" )
	{
		TurncoatReport( Word( words, 2 ), Log );
		return;
	}
	if ( what == "choose" )
	{
		// the box of the talk: its list, and its first button
		const INT32 iChoice = Number( words, 2, 0 );
		if ( !gfInMsgBox || !( gMsgBox.usFlags & MSG_BOX_FLAG_DROPDOWN_1 ) )
		{
			Log( "UNSEEN turncoat choose: FAULT, no box asks" );
			return;
		}
		DropDownTemplate<DROPDOWNNR_MSGBOX_1>::getInstance().SetSelectedEntryKey( (INT16)iChoice );
		const INT32 iKey = DropDownTemplate<DROPDOWNNR_MSGBOX_1>::getInstance().GetSelectedEntryKey();
		gMsgBox.bHandled = iKey == iChoice ? MSG_BOX_RETURN_YES : MSG_BOX_RETURN_NO;
		Log( "UNSEEN turncoat choose %d: %s", iChoice, iKey == iChoice ? "done" : "FAULT, the list does not offer it; the box is closed" );
		return;
	}
	const BOOLEAN fSwitch = what == "switch";
	if ( what != "ask" && !fSwitch )
	{
		Log( "UNSEEN turncoat: FAULT, not understood" );
		return;
	}
	SOLDIERTYPE* pMerc = Merc( words, 2, TRUE, Log );
	if ( !pMerc )
		return;
	// the nearest soldier who is (for the sign) or is not yet (for the talk) a turncoat
	SOLDIERTYPE* pTarget = NULL;
	const std::vector<SOLDIERTYPE*> enemies = Enemies();
	for ( size_t i = 0; i < enemies.size(); ++i )
	{
		const BOOLEAN fSecret = ( enemies[ i ]->usSoldierFlagMask2 & SOLDIER_TURNCOAT ) != 0;
		if ( ( fSecret != FALSE ) != ( fSwitch != FALSE ) )
			continue;
		if ( !pTarget || PythSpacesAway( enemies[ i ]->sGridNo, pMerc->sGridNo ) < PythSpacesAway( pTarget->sGridNo, pMerc->sGridNo ) )
			pTarget = enemies[ i ];
	}
	if ( !pTarget )
	{
		Log( "UNSEEN turncoat %s: FAULT, there is nobody for it", what.c_str() );
		return;
	}
	gusSelectedSoldier = pMerc->ubID;
	gsInterfaceLevel = 0;
	const INT8 bSkill = fSwitch ? SKILLS_ACTIVATE_TURNCOATS : SKILLS_CREATE_TURNCOAT;
	const BOOLEAN fMay = pMerc->CanUseSkill( bSkill, TRUE, pTarget->sGridNo );
	if ( fSwitch )
		Log( "UNSEEN turncoat switch: profile %d gives id %d the sign; the game allows it %d", (INT32)pMerc->ubProfile, (INT32)pTarget->ubID, (INT32)fMay );
	else
	{
		// 1.13 decides by the soldier's own values, so the same man always answers the same (TurnCoatAttemptMessageBoxCallBack)
		const INT32 iNumber = ( 23 * EffectiveAgility( pTarget, FALSE ) + 83 * EffectiveExplosive( pTarget ) + 19 * EffectiveMarksmanship( pTarget ) + 92 * pTarget->stats.bLifeMax ) % 100;
		Log( "UNSEEN turncoat ask: profile %d (leadership %d) and id %d, %d tiles apart; the chances: 1 recruit %d, 2 seduce %d, 3 money %d, 4 intel %d; he agrees to one above %d%s; the game allows the talk %d",
			(INT32)pMerc->ubProfile, (INT32)pMerc->stats.bLeadership, (INT32)pTarget->ubID, (INT32)PythSpacesAway( pMerc->sGridNo, pTarget->sGridNo ),
			(INT32)pMerc->GetTurncoatConvinctionChance( pTarget->ubID, 1 ), (INT32)pMerc->GetTurncoatConvinctionChance( pTarget->ubID, 2 ),
			(INT32)pMerc->GetTurncoatConvinctionChance( pTarget->ubID, 3 ), (INT32)pMerc->GetTurncoatConvinctionChance( pTarget->ubID, 4 ), iNumber,
			( pTarget->usSoldierFlagMask & SOLDIER_VIP ) ? " (he is a VIP and never agrees)" : "", (INT32)fMay );
	}
	if ( fMay )
		pMerc->UseSkill( (UINT8)bSkill, pTarget->sGridNo, pTarget->ubID );
}

// --- computers --------------------------------------------------------------------------------------------------

// use <merc> <tile>: a click on a computer, a shelf, a tap: he walks up to it and uses it (HandleItem does the same)
static void Use( const Line& words, VRUnseenLog Log )
{
	SOLDIERTYPE* pMerc = Merc( words, 1, TRUE, Log );
	const INT32 sTile = Number( words, 2, NOWHERE );
	if ( !pMerc || TileIsOutOfBounds( sTile ) )
		return;
	UINT16 usRow = 0;
	const UINT16 usAction = InteractiveActionPossibleAtGridNo( sTile, pMerc->pathing.bLevel, usRow );
	if ( usAction == INTERACTIVE_STRUCTURE_NO_ACTION )
	{
		Log( "UNSEEN use: FAULT, tile %d offers nothing", sTile );
		return;
	}
	UINT8 ubDirection = 0;
	INT32 sAdjusted = sTile;
	const INT32 sStand = FindAdjacentGridEx( pMerc, sTile, &ubDirection, &sAdjusted, TRUE, FALSE );
	Log( "UNSEEN use: tile %d offers action %d (1: hacking) by row %d: %s, difficulty %d, script action %d; the skill of profile %d is %d; he is on tile %d and uses it from tile %d, the path costs %d",
		sTile, (INT32)usAction, (INT32)usRow, gInteractiveStructure[ usRow ].szTileSetName, (INT32)gInteractiveStructure[ usRow ].difficulty, (INT32)gInteractiveStructure[ usRow ].luaactionid,
		(INT32)pMerc->ubProfile, (INT32)pMerc->GetInteractiveActionSkill( sTile, pMerc->pathing.bLevel, usAction ), (INT32)pMerc->sGridNo, sStand,
		( sStand == NOWHERE || sStand == pMerc->sGridNo ) ? 0 : (INT32)FindBestPath( pMerc, sStand, pMerc->pathing.bLevel, WALKING, NO_COPYROUTE, 0 ) );
	if ( sStand == NOWHERE )
		Log( "UNSEEN use: FAULT, no tile beside it that he can reach" );
	else if ( sStand == pMerc->sGridNo )
		pMerc->EVENT_SoldierInteractiveAction( sTile, usAction );
	else
	{
		pMerc->aiData.ubPendingAction = MERC_INTERACTIVEACTION;
		pMerc->aiData.sPendingActionData2 = sTile;
		pMerc->aiData.bPendingActionData3 = (INT8)usAction;
		pMerc->aiData.ubPendingActionAnimCount = 0;
		if ( !pMerc->EVENT_InternalGetNewSoldierPath( sStand, WALKING, FALSE, TRUE ) )
			Log( "UNSEEN use: FAULT, he does not go" );
	}
}

// --- gear templates ---------------------------------------------------------------------------------------------

struct KitPiece { INT32 iSlot; UINT16 usItem; INT32 iAttached; };
static std::vector<KitPiece> gKit;	// what the merc carried when the template was saved

static std::vector<KitPiece> KitOf( SOLDIERTYPE* pMerc )
{
	std::vector<KitPiece> kit;
	for ( UINT32 i = 0; i < pMerc->inv.size(); ++i )
	{
		OBJECTTYPE& object = pMerc->inv[ i ];
		if ( !object.exists() )
			continue;
		KitPiece piece = { (INT32)i, object.usItem, 0 };
		for ( attachmentList::iterator it = object[ 0 ]->attachments.begin(); it != object[ 0 ]->attachments.end(); ++it )
			piece.iAttached += it->exists() ? 1 : 0;
		kit.push_back( piece );
	}
	return( kit );
}

static void KitCompare( SOLDIERTYPE* pMerc, const std::string& label, VRUnseenLog Log )
{
	const std::vector<KitPiece> now = KitOf( pMerc );
	INT32 iSame = 0;
	std::ostringstream other;
	for ( size_t i = 0; i < gKit.size(); ++i )
	{
		const KitPiece* pHere = NULL;
		for ( size_t k = 0; k < now.size() && !pHere; ++k )
			if ( now[ k ].iSlot == gKit[ i ].iSlot && now[ k ].usItem == gKit[ i ].usItem )
				pHere = &now[ k ];
		iSame += pHere ? 1 : 0;
		if ( !pHere )
			other << " slot " << gKit[ i ].iSlot << " without " << gKit[ i ].usItem << ";";
		else if ( pHere->iAttached != gKit[ i ].iAttached )
			other << " slot " << gKit[ i ].iSlot << ", " << gKit[ i ].usItem << ": " << pHere->iAttached << " attachments, was " << gKit[ i ].iAttached << ";";
	}
	Log( "UNSEEN kit compare %s: profile %d has %d of the template's %d things in their slots, %d slots filled; different:%s", label.c_str(), (INT32)pMerc->ubProfile,
		iSame, (INT32)gKit.size(), (INT32)now.size(), other.str().empty() ? " nothing" : other.str().c_str() );
}

static void KitOpen( SOLDIERTYPE* pMerc, VRUnseenLog Log )
{
	if ( guiCurrentScreen != MAP_SCREEN )
	{
		Log( "UNSEEN kit open: FAULT, needs the strategic map" );
		return;
	}
	ChangeSelectedMapSector( pMerc->sSectorX, pMerc->sSectorY, pMerc->bSectorZ );
	for ( INT16 i = 0; i < giMAXIMUM_NUMBER_OF_PLAYER_SLOTS; ++i )
	{
		if ( gCharactersList[ i ].fValid && gCharactersList[ i ].usSolID == pMerc->ubID )
		{
			ChangeSelectedInfoChar( i, TRUE );
			break;
		}
	}
	// as 1.13's key E on the map screen does it
	fShowMapInventoryPool = TRUE;
	CreateDestroyMapInventoryPoolButtons( TRUE );
	fShowInventoryFlag = TRUE;
	Log( "UNSEEN kit open: the inventory of the sector and of profile %d are open; places in the sector's list %d", (INT32)pMerc->ubProfile, (INT32)pInventoryPoolList.size() );
}

static void Kit( const Line& words, VRUnseenLog Log )
{
	const std::string what = Word( words, 1 ), name = Word( words, 3 );
	SOLDIERTYPE* pMerc = Merc( words, 2, FALSE, Log );
	if ( !pMerc )
		return;
	if ( what == "save" )
	{
		CHAR16 szName[ 64 ];
		size_t n = 0;
		for ( ; n < name.size() && n < 63; ++n )
			szName[ n ] = (CHAR16)name[ n ];
		szName[ n ] = 0;
		gKit = KitOf( pMerc );
		WriteEquipmentTemplate( pMerc, szName );
		Log( "UNSEEN kit save: \"%s\" from profile %d, %d slots filled", name.c_str(), (INT32)pMerc->ubProfile, (INT32)gKit.size() );
	}
	else if ( what == "open" )
		KitOpen( pMerc, Log );
	else if ( what == "compare" )
		KitCompare( pMerc, name, Log );
	else if ( !fShowMapInventoryPool )
		Log( "UNSEEN kit %s: FAULT, the sector's inventory is not open", what.c_str() );
	else if ( what == "strip" )
	{
		// forced; from the last pocket to the first, so that nothing is left in the pockets of a vest already gone
		INT32 iItems = 0;
		for ( INT32 i = (INT32)pMerc->inv.size() - 1; i >= 0; --i )
		{
			if ( !pMerc->inv[ i ].exists() )
				continue;
			AutoPlaceObjectInInventoryStash( &pMerc->inv[ i ], pMerc->sGridNo, pMerc->pathing.bLevel );
			DeleteObj( &pMerc->inv[ i ] );
			++iItems;
		}
		fTeamPanelDirty = TRUE;
		fMapPanelDirty = TRUE;
		fCharacterInfoPanelDirty = TRUE;
		Log( "UNSEEN kit strip: %d things of profile %d lie in the sector's inventory", iItems, (INT32)pMerc->ubProfile );
	}
	else if ( what == "load" )
	{
		ReadEquipmentTable( pMerc, name + ".txt" );
		Log( "UNSEEN kit load: profile %d takes up \"%s\"", (INT32)pMerc->ubProfile, name.c_str() );
	}
	else
		Log( "UNSEEN kit: FAULT, not understood" );
}

// --- fortifying by plan -----------------------------------------------------------------------------------------

static INT32 ConstructOf( INT32 iItem )
{
	for ( INT32 i = 0; i < STRUCTURE_CONSTRUCT_MAX; ++i )
		if ( iItem > 0 && gStructureConstruct[ i ].usCreationItem == iItem && !gStructureConstruct[ i ].northtilevector.empty() )
			return( i );
	return( -1 );
}

static void PlanReport( const std::string& label, VRUnseenLog Log )
{
	const SECTORINFO& sector = SectorInfo[ SECTOR( gWorldSectorX, gWorldSectorY ) ];
	const GetAllForticationGridNoResult nodes = GetAllForticationGridNo();
	std::ostringstream out;
	INT32 iStanding = 0;
	for ( size_t i = 0; i < nodes.size(); ++i )
	{
		const BOOLEAN fStands = gpWorldLevelData[ nodes[ i ].first ].pStructureHead != NULL;
		iStanding += fStands ? 1 : 0;
		// kind 0: to be taken down (DisplayCover.h)
		out << " " << nodes[ i ].first << ( nodes[ i ].second.first == 0 ? "(take down, " : "(build, " ) << ( fStands ? "something stands there)" : "empty)" );
	}
	Log( "UNSEEN plan report %s: day %d %02d:%02d; %d tiles on the plan, something stands on %d; work done and not used %.1f, still to do %.1f;%s", label.c_str(), (INT32)GetWorldDay(),
		(INT32)GetWorldHour(), (INT32)guiMin, (INT32)nodes.size(), iStanding, sector.dFortification_UnappliedProgress, sector.dFortification_MaxPossible, out.str().c_str() );
}

static BOOLEAN ClearForPlan( INT32 iX, INT32 iY )
{
	if ( iX < 1 || iY < 1 || iX >= WORLD_COLS || iY >= WORLD_ROWS )
		return( FALSE );
	const INT32 sTile = MAPROWCOLTOPOS( iY, iX );
	if ( !GridNoOnVisibleWorldTile( sTile ) || gpWorldLevelData[ sTile ].pStructureHead || gpWorldLevelData[ sTile ].pStructHead || WhoIsThere2( sTile, 0 ) != NOBODY ||
		 TERRAIN_IS_WATER( GetTerrainType( sTile ) ) )
		return( FALSE );
	const GetAllForticationGridNoResult nodes = GetAllForticationGridNo();
	for ( size_t k = 0; k < nodes.size(); ++k )
		if ( nodes[ k ].first == sTile )
			return( FALSE );
	return( TRUE );
}

static void Plan( const Line& words, VRUnseenLog Log )
{
	const std::string what = Word( words, 1 );
	if ( !SurfaceLoaded() )
	{
		Log( "UNSEEN plan: FAULT, no surface sector is loaded" );
		return;
	}
	if ( what == "report" )
	{
		PlanReport( Word( words, 2 ), Log );
		return;
	}
	if ( what == "clear" )
	{
		// marking a tile that is on the plan takes it off; 1.13 keeps a plan beside the saves, so a run finds the last run's
		const GetAllForticationGridNoResult nodes = GetAllForticationGridNo();
		const INT32 iAny = ConstructOf( 1541 );
		for ( size_t i = 0; i < nodes.size() && iAny >= 0; ++i )
			AddFortificationPlanNode( nodes[ i ].first, nodes[ i ].second.second, (INT16)iAny, gStructureConstruct[ iAny ].northtilevector[ 0 ], TRUE );
		Log( "UNSEEN plan clear: %d tiles were on the plan, now %d", (INT32)nodes.size(), (INT32)GetAllForticationGridNo().size() );
		return;
	}
	if ( what == "take" )
	{
		// forced: every one of these lying in the sector is gone
		const INT32 iGone = Number( words, 2, 0 );
		INT32 iTaken = 0;
		for ( UINT32 i = 0; i < guiNumWorldItems && iGone > 0; ++i )
		{
			if ( !gWorldItems[ i ].fExists || gWorldItems[ i ].object.usItem != iGone )
				continue;
			if ( gWorldItems[ i ].sGridNo != NOWHERE )
				RemoveItemFromPool( gWorldItems[ i ].sGridNo, (INT32)i, gWorldItems[ i ].ubLevel );
			gWorldItems[ i ].fExists = FALSE;
			++iTaken;
		}
		Log( "UNSEEN plan take: %d heaps of item %d are gone from the sector", iTaken, iGone );
		return;
	}
	if ( what == "demolish" )
	{
		// every tile of the plan becomes one to take down: the first mark takes it off the plan, the second puts it on again
		const GetAllForticationGridNoResult nodes = GetAllForticationGridNo();
		for ( size_t i = 0; i < nodes.size(); ++i )
		{
			AddFortificationPlanNode( nodes[ i ].first, nodes[ i ].second.second, 0, 0, FALSE );
			AddFortificationPlanNode( nodes[ i ].first, nodes[ i ].second.second, 0, 0, FALSE );
		}
		PlanReport( "demolish", Log );
		return;
	}
	SOLDIERTYPE* pMerc = Merc( words, 2, TRUE, Log );
	const INT32 iItem = Number( words, 3, 0 ), iCount = Number( words, 4, 1 );
	if ( !pMerc || iItem <= 0 || iItem >= MAXITEMS || iCount < 1 || iCount > 20 )
		return;
	if ( what == "supply" )
	{
		// forced: so many of the things lie at his feet
		for ( INT32 i = 0; i < iCount; ++i )
		{
			OBJECTTYPE object;
			CreateItem( (UINT16)iItem, 100, &object );
			AddItemToPool( pMerc->sGridNo, &object, 1, 0, 0, -1 );
		}
		Log( "UNSEEN plan supply: %d of item %d %ls on tile %d", iCount, iItem, Item[ iItem ].szItemName, (INT32)pMerc->sGridNo );
		return;
	}
	const INT32 iBuild = ConstructOf( iItem );
	if ( what != "add" || iBuild < 0 )
	{
		Log( "UNSEEN plan: FAULT, not understood, or nothing is built with item %d", iItem );
		return;
	}
	// a row of clear tiles from north to south near the merc, three to fifteen columns east or west of him
	INT16 sX = 0, sY = 0;
	ConvertGridNoToXY( pMerc->sGridNo, &sX, &sY );
	for ( INT32 iTry = 0; iTry < 26 * 21; ++iTry )
	{
		const INT32 iColumn = iTry % 26, iRow = iTry / 26;
		const INT32 iX = sX + ( iColumn < 13 ? 3 + iColumn : 10 - iColumn ), iY = sY + ( ( iRow % 2 ) ? iRow / 2 + 1 : -( iRow / 2 ) );
		BOOLEAN fRow = TRUE;
		for ( INT32 i = 0; i < iCount && fRow; ++i )
			fRow = ClearForPlan( iX, iY + i );
		if ( !fRow )
			continue;
		const size_t uiBefore = GetAllForticationGridNo().size();
		for ( INT32 i = 0; i < iCount; ++i )
			AddFortificationPlanNode( MAPROWCOLTOPOS( ( iY + i ), iX ), 0, (INT16)iBuild, gStructureConstruct[ iBuild ].northtilevector[ 0 ], TRUE );
		Log( "UNSEEN plan add: %d of \"%s\" in a row from tile %d; on the plan now %d tiles, before %d", iCount, gStructureConstruct[ iBuild ].szTileSetDisplayName,
			(INT32)MAPROWCOLTOPOS( iY, iX ), (INT32)GetAllForticationGridNo().size(), (INT32)uiBefore );
		return;
	}
	Log( "UNSEEN plan add: FAULT, no clear row of %d tiles near profile %d", iCount, (INT32)pMerc->ubProfile );
}

// ----------------------------------------------------------------------------------------------------------------

void VRUnseenTest( const char* szLine, VRUnseenLog Log )
{
	const Line words = Words( szLine );
	const std::string what = Word( words, 0 );

	if ( what == "state" && Word( words, 1 ) == "enemies" )
	{
		const std::vector<SOLDIERTYPE*> enemies = TeamOf( ENEMY_TEAM );
		for ( size_t i = 0; i < enemies.size(); ++i )
			if ( enemies[ i ]->bInSector )
				State( enemies[ i ], Word( words, 2 ), Log );
		Log( "UNSEEN state %s: %d of the army are on their feet", Word( words, 2 ).c_str(), (INT32)Enemies().size() );
	}
	else if ( what == "state" )
	{
		SOLDIERTYPE* pSoldier = Merc( words, 1, FALSE, Log );
		if ( pSoldier )
			State( pSoldier, Word( words, 2 ), Log );
	}
	else if ( what == "enemy" )
		BringEnemy( words, Log );
	else if ( what == "face" )
		FaceEachOther( words, Log );
	else if ( what == "fire" )
		Fire( words, Log );
	else if ( what == "bare" )
		Bare( words, Log );
	else if ( what == "down" )
		Down( words, Log );
	else if ( what == "clothes" )
		PutOnClothes( words, Log );
	else if ( what == "assign" )
		Assign( words, Log );
	else if ( what == "disease" )
		DiseaseStep( words, Log );
	else if ( what == "who" || what == "melody" )
		SitePage( words, Log );
	else if ( what == "opinion" )
		Opinion( words, Log );
	else if ( what == "weather" )
		Weather( words, Log );
	else if ( what == "plant" )
		Plant( words, Log );
	else if ( what == "planted" )
		PlantReport( words, Log );
	else if ( what == "aside" )
		Aside( words, Log );
	else if ( what == "go" )
		Go( words, Log );
	else if ( what == "fight" )
	{
		EnterCombatMode( OUR_TEAM );
		Log( "UNSEEN fight: in combat %d", (INT32)( ( gTacticalStatus.uiFlags & INCOMBAT ) != 0 ) );
	}
	else if ( what == "turncoat" )
		Turncoat( words, Log );
	else if ( what == "use" )
		Use( words, Log );
	else if ( what == "kit" )
		Kit( words, Log );
	else if ( what == "plan" )
		Plan( words, Log );
	else
		Log( "UNSEEN: FAULT, not understood: %s", szLine ? szLine : "" );
}
