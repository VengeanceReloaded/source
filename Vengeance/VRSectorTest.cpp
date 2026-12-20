#include "VRSectorTest.h"
#include "laptop.h"
#include "LaptopSave.h"
#include "DropDown.h"
#include "PMC.h"
#include "Button System.h"
#include "GameSettings.h"
#include "Game Clock.h"
#include "strategicmap.h"
#include "strategic.h"
#include "Campaign Types.h"
#include "Queen Command.h"
#include "Quests.h"
#include "mapscreen.h"
#include "Map Screen Interface Map.h"
#include "Strategic Movement.h"
#include "Strategic Town Loyalty.h"
#include "Strategic Mines.h"
#include "Creature Spreading.h"
#include "Town Militia.h"
#include "finances.h"
#include "VRFacilities.h"
#include "Assignments.h"
#include "Overhead.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Soldier Init List.h"
#include "Interface.h"
#include "Items.h"
#include "World Items.h"
#include "Tactical Save.h"
#include "Keys.h"
#include "Handle Doors.h"
#include "Structure.h"
#include "PATHAI.h"
#include "Animation Control.h"
#include "Map Information.h"
#include "Render Fun.h"
#include "worlddef.h"
#include "Isometric Utils.h"
#include "environment.h"
#include "screenids.h"
#include "jascreens.h"
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <stdlib.h>

// 1.13's, which no header names
extern SECTOR_EXT_DATA SectorExternalData[ 256 ][ 4 ];
extern INT32 GetSittableGridNoInRoom( UINT16 usRoom, BOOLEAN fEnoughSpace );
extern void HourlyStealUpdate();
extern void HourlyFactoryUpdate();
extern INT32 GetAvailableWorkForceForMineForPlayer( INT8 bMineIndex );
extern INT32 GetFactoryLeftoverProgress( INT16 sSectorX, INT16 sSectorY, INT8 bSectorZ, UINT16 usFacilityType, UINT16 usProductionNumber );
extern void SetFacilityProductionState( INT16 sSectorX, INT16 sSectorY, INT8 bSectorZ, UINT16 usFacilityType, UINT16 usProductionNumber, BOOLEAN aOn );
extern void GoToWebPage( INT32 iPageId );
extern void SelectLinkRegionCallBack_PMC( MOUSE_REGION* pRegion, INT32 iReason );
extern void PMCButtonCallback( GUI_BUTTON* btn, INT32 reason );
extern void PMCTeamHireCallback( GUI_BUTTON* btn, INT32 reason );
extern INT32 gPMCButton[ 4 ];
extern BOOLEAN gPMCButtonCreated[ 4 ];
extern INT32 gPMCHireButton;
extern BOOLEAN gPMCHireButtonCreated;
template<> void DropDownTemplate<DROPDOWNNR_PMC_LOCATION>::SetRefresh();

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

static std::string SectorText( INT32 iSector )
{
	std::ostringstream out;
	out << (char)( 'A' + SECTORY( iSector ) - 1 ) << (INT32)SECTORX( iSector );
	return( out.str() );
}

static SOLDIERTYPE* MercOnTeam( INT32 iProfile )
{
	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)iProfile, FALSE );
	return( ( pSoldier && pSoldier->bActive && pSoldier->bTeam == OUR_TEAM ) ? pSoldier : NULL );
}

static std::vector<SOLDIERTYPE*> Team( UINT8 ubTeam )
{
	std::vector<SOLDIERTYPE*> list;
	for ( SoldierID id = gTacticalStatus.Team[ ubTeam ].bFirstID; id <= gTacticalStatus.Team[ ubTeam ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( pSoldier && pSoldier->bActive )
			list.push_back( pSoldier );
	}
	return( list );
}

static BOOLEAN SurfaceLoaded( void )
{
	return( gfWorldLoaded && !gbWorldSectorZ && gWorldSectorX > 0 && gWorldSectorY > 0 );
}

static BOOLEAN IsCell( UINT8 ubSector, UINT16 usRoom )
{
	const std::vector<UINT16>& rooms = SectorExternalData[ ubSector ][ 0 ].prisonroomvector;
	return( std::find( rooms.begin(), rooms.end(), usRoom ) != rooms.end() );
}

// --- Kerberus ---------------------------------------------------------------------------------------------------

static BOOLEAN PmcPageShown( void )
{
	return( guiCurrentScreen == LAPTOP_SCREEN && guiCurrentLaptopMode == LAPTOP_MODE_PMC_CONTRACT_MILITIA );
}

static void PmcReport( VRSectorLog Log )
{
	Log( "SECTORVAL pmc: day %d %02d:%02d, money %d, available %d regulars and %d veterans, hired so far %d and %d", (INT32)GetWorldDay(),
		(INT32)GetWorldHour(), (INT32)guiMin, (INT32)LaptopSaveInfo.iCurrentBalance, (INT32)gPMCData.usRegularsAvailable,
		(INT32)gPMCData.usVeteransAvailable, (INT32)gPMCData.usRegularsHired, (INT32)gPMCData.usVeteransHired );

	if ( PmcPageShown() )
	{
		// what the site itself put in its list: a key that is not in it leaves the choice where it was
		DropDownBase& list = DropDownTemplate<DROPDOWNNR_PMC_LOCATION>::getInstance();
		const INT16 sChosen = list.GetSelectedEntryKey();
		std::string places;
		for ( INT32 iSector = 0; list.HasEntries() && iSector < 256; ++iSector )
		{
			list.SetSelectedEntryKey( (INT16)iSector );
			if ( list.GetSelectedEntryKey() == iSector )
				places += " " + SectorText( iSector );
		}
		list.SetSelectedEntryKey( sChosen );
		Log( "SECTORVAL pmc: arrival places on the site:%s; order button %d", places.empty() ? " none" : places.c_str(), (INT32)gPMCHireButtonCreated );
	}
	else
		Log( "SECTORVAL pmc: the laptop does not show the contract page, so its list of arrival places is not there to read" );

	for ( size_t i = 0; i < gPMCHiringEvents.size(); ++i )
		Log( "SECTORVAL pmc: transport %d to %s with %d regulars and %d veterans, announced for day %d %02d:%02d", (INT32)gPMCHiringEvents[ i ].usId,
			SectorText( gPMCHiringEvents[ i ].usSectorToArrive ).c_str(), (INT32)gPMCHiringEvents[ i ].usRegulars, (INT32)gPMCHiringEvents[ i ].usVeterans,
			(INT32)( gPMCHiringEvents[ i ].usTimeToArrive / 1440 ), (INT32)( gPMCHiringEvents[ i ].usTimeToArrive % 1440 / 60 ),
			(INT32)( gPMCHiringEvents[ i ].usTimeToArrive % 60 ) );
	if ( gPMCHiringEvents.empty() )
		Log( "SECTORVAL pmc: no transport booked" );
}

static void PmcPage( const std::string& which, VRSectorLog Log )
{
	if ( guiCurrentScreen != LAPTOP_SCREEN )
	{
		Log( "SECTORVAL pmc page: FAULT, the laptop is not open" );
		return;
	}
	if ( which == "main" )
	{
		Log( "SECTORVAL pmc page: bookmark there %d", (INT32)IsBookMarkSet( PMC_BOOKMARK ) );
		GoToWebPage( PMC_BOOKMARK );
	}
	else if ( which == "contract" )
	{
		if ( guiCurrentLaptopMode != LAPTOP_MODE_PMC_MAIN )
		{
			Log( "SECTORVAL pmc page: FAULT, the laptop does not show the site's first page (page %d)", (INT32)guiCurrentLaptopMode );
			return;
		}
		// a click on the second of the site's links, which only reads the number the region carries
		MOUSE_REGION region;
		memset( &region, 0, sizeof( region ) );
		MSYS_SetRegionUserData( &region, 0, 1 );
		SelectLinkRegionCallBack_PMC( &region, MSYS_CALLBACK_REASON_LBUTTON_UP );
	}
	else
	{
		Log( "SECTORVAL pmc page: FAULT, main or contract expected" );
		return;
	}
	Log( "SECTORVAL pmc page %s: the laptop goes to page %d", which.c_str(), (INT32)guiCurrentLaptopMode );
}

static void PmcOrder( INT32 iRegulars, INT32 iVeterans, INT32 iColumn, INT32 iRow, VRSectorLog Log )
{
	if ( iRegulars < 0 || iRegulars > 50 || iVeterans < 0 || iVeterans > 50 || iRegulars + iVeterans == 0 || iColumn < 1 || iColumn > 16 || iRow < 1 || iRow > 16 )
	{
		Log( "SECTORVAL pmc order: FAULT, needs regulars, veterans, a column and a row" );
		return;
	}
	if ( !PmcPageShown() || !gPMCHireButtonCreated || !gPMCButtonCreated[ 0 ] || !gPMCButtonCreated[ 2 ] )
	{
		Log( "SECTORVAL pmc order: FAULT, the contract page is not shown or has no order button" );
		return;
	}
	DropDownBase& list = DropDownTemplate<DROPDOWNNR_PMC_LOCATION>::getInstance();
	list.SetSelectedEntryKey( (INT16)SECTOR( iColumn, iRow ) );
	if ( list.GetSelectedEntryKey() != SECTOR( iColumn, iRow ) )
	{
		Log( "SECTORVAL pmc order: FAULT, %s is not among the arrival places", SectorText( SECTOR( iColumn, iRow ) ).c_str() );
		return;
	}
	// forced: enough people are there to be hired
	gPMCData.usRegularsAvailable = max( gPMCData.usRegularsAvailable, (UINT8)iRegulars );
	gPMCData.usVeteransAvailable = max( gPMCData.usVeteransAvailable, (UINT8)iVeterans );

	const INT32 iBefore = LaptopSaveInfo.iCurrentBalance;
	const size_t uiBefore = gPMCHiringEvents.size();
	for ( INT32 i = 0; i < iRegulars + iVeterans; ++i )
	{
		const INT32 iButton = gPMCButton[ i < iRegulars ? 0 : 2 ];
		PMCButtonCallback( ButtonList[ iButton ], MSYS_CALLBACK_REASON_LBUTTON_DWN );
		PMCButtonCallback( ButtonList[ iButton ], MSYS_CALLBACK_REASON_LBUTTON_UP );
	}
	PMCTeamHireCallback( ButtonList[ gPMCHireButton ], MSYS_CALLBACK_REASON_LBUTTON_UP );
	Log( "SECTORVAL pmc order: %d regulars and %d veterans to %s; money %d before, %d after; transports %d before, %d after%s", iRegulars, iVeterans,
		SectorText( SECTOR( iColumn, iRow ) ).c_str(), iBefore, (INT32)LaptopSaveInfo.iCurrentBalance, (INT32)uiBefore, (INT32)gPMCHiringEvents.size(),
		gPMCHiringEvents.size() == uiBefore + 1 ? "" : " FAULT" );
}

// --- prisons ----------------------------------------------------------------------------------------------------

static void Cells( VRSectorLog Log )
{
	for ( INT32 iSector = 0; iSector < 256; ++iSector )
	{
		const std::vector<UINT16>& rooms = SectorExternalData[ iSector ][ 0 ].prisonroomvector;
		INT32 iCapacity = 0;
		for ( UINT16 usType = 0; usType < NUM_FACILITY_TYPES; ++usType )
			if ( gFacilityLocations[ iSector ][ usType ].fFacilityHere )
				iCapacity += gFacilityTypes[ usType ].AssignmentData[ FAC_INTERROGATE_PRISONERS ].usPrisonBaseLimit;
		if ( rooms.empty() && !iCapacity )
			continue;
		std::ostringstream out;
		for ( size_t i = 0; i < rooms.size(); ++i )
			out << " " << rooms[ i ];
		Log( "SECTORVAL cells %s: capacity %d, rooms%s%s", SectorText( iSector ).c_str(), iCapacity, rooms.empty() ? " none" : out.str().c_str(),
			( rooms.empty() || !iCapacity ) ? " (one without the other)" : "" );
	}
	if ( !SurfaceLoaded() )
		return;
	const UINT8 ubSector = (UINT8)SECTOR( gWorldSectorX, gWorldSectorY );
	const std::vector<UINT16>& rooms = SectorExternalData[ ubSector ][ 0 ].prisonroomvector;
	for ( size_t i = 0; i < rooms.size(); ++i )
	{
		INT32 iTiles = 0, iFree = 0;
		for ( INT32 iGridNo = 0; iGridNo < WORLD_MAX; ++iGridNo )
			if ( gusWorldRoomInfo[ iGridNo ] == rooms[ i ] )
			{
				++iTiles;
				iFree += IsLocationSittable( iGridNo, FALSE ) ? 1 : 0;
			}
		// the first tile the game would take, deep in the room and then anywhere in it (-1: none)
		Log( "SECTORVAL cells here: room %d has %d tiles, %d free; first tile deep in the room %d, first free tile %d", (INT32)rooms[ i ], iTiles, iFree,
			GetSittableGridNoInRoom( rooms[ i ], TRUE ), GetSittableGridNoInRoom( rooms[ i ], FALSE ) );
	}
}

static void Prisoners( INT32 iCount, VRSectorLog Log )
{
	if ( !SurfaceLoaded() || iCount < 1 || iCount > 200 )
	{
		Log( "SECTORVAL prisoners: FAULT, needs a loaded surface sector and a number from 1 to 200" );
		return;
	}
	const UINT8 ubSector = (UINT8)SECTOR( gWorldSectorX, gWorldSectorY );
	INT16 aHeld[ PRISONER_MAX ] = { 0 }, aNew[ PRISONER_MAX ] = { 0 };
	const INT32 iBefore = GetNumberOfPrisoners( &SectorInfo[ ubSector ], aHeld );
	aNew[ PRISONER_REGULAR ] = (INT16)iCount;		// forced: so many regular soldiers are held here
	ChangeNumberOfPrisoners( &SectorInfo[ ubSector ], aNew );
	SectorAddPrisonersofWar( gWorldSectorX, gWorldSectorY, gbWorldSectorZ );

	const std::vector<SOLDIERTYPE*> civs = Team( CIV_TEAM );
	INT32 iShown = 0, iOutside = 0;
	for ( size_t i = 0; i < civs.size(); ++i )
	{
		const SOLDIERTYPE* pSoldier = civs[ i ];
		if ( !pSoldier->bInSector || !( pSoldier->usSoldierFlagMask & SOLDIER_POW_PRISON ) || TileIsOutOfBounds( pSoldier->sGridNo ) )
			continue;
		const UINT16 usRoom = gusWorldRoomInfo[ pSoldier->sGridNo ];
		const BOOLEAN fCell = IsCell( ubSector, usRoom );
		++iShown;
		iOutside += fCell ? 0 : 1;
		Log( "SECTORVAL prisoner at tile %d, room %d%s", (INT32)pSoldier->sGridNo, (INT32)usRoom, fCell ? "" : ", FAULT: not a cell" );
	}
	Log( "SECTORVAL prisoners in %s: held %d before, %d now; shown %d, outside the cells %d (prisoner system on %d)%s", SectorText( ubSector ).c_str(), iBefore,
		(INT32)GetNumberOfPrisoners( &SectorInfo[ ubSector ], aHeld ), iShown, iOutside, (INT32)gGameExternalOptions.fAllowPrisonerSystem, iShown ? "" : " FAULT" );
}

static void Captives( VRSectorLog Log )
{
	const INT32 iPrison = SECTOR( gModSettings.ubTixaPrisonSectorX, gModSettings.ubTixaPrisonSectorY );
	Log( "SECTORVAL captives: quests Alma %d, Tixa %d, interrogation %d (0 not started, 1 running, 2 done); captured for rescue %d; Tixa's prison is %s",
		(INT32)gubQuest[ QUEST_HELD_IN_ALMA ], (INT32)gubQuest[ QUEST_HELD_IN_TIXA ], (INT32)gubQuest[ QUEST_INTERROGATION ],
		(INT32)gStrategicStatus.ubNumCapturedForRescue, SectorText( iPrison ).c_str() );

	const BOOLEAN fHere = SurfaceLoaded() && SECTOR( gWorldSectorX, gWorldSectorY ) == iPrison;
	const std::vector<SOLDIERTYPE*> mercs = Team( OUR_TEAM );
	INT32 iCaptives = 0;
	for ( size_t i = 0; i < mercs.size(); ++i )
	{
		SOLDIERTYPE* pSoldier = mercs[ i ];
		if ( pSoldier->bAssignment != ASSIGNMENT_POW )
			continue;
		++iCaptives;
		if ( fHere && pSoldier->bInSector && !TileIsOutOfBounds( pSoldier->sGridNo ) )
		{
			INT32 iPath[ 3 ];
			for ( INT32 k = 0; k < 3; ++k )
				iPath[ k ] = FindBestPath( pSoldier, gModSettings.iTixaPrisonPOWGetFreeGridNo[ k ], 0, WALKING, NO_COPYROUTE, PATH_THROUGH_PEOPLE );
			Log( "SECTORVAL captive %d \"%ls\": tile %d, room %d, a cell %d; path costs to the get-free tiles %d, %d, %d (0: none)", (INT32)pSoldier->ubProfile,
				pSoldier->GetName(), (INT32)pSoldier->sGridNo, (INT32)gusWorldRoomInfo[ pSoldier->sGridNo ],
				(INT32)IsCell( (UINT8)iPrison, gusWorldRoomInfo[ pSoldier->sGridNo ] ), iPath[ 0 ], iPath[ 1 ], iPath[ 2 ] );
		}
		else
			Log( "SECTORVAL captive %d \"%ls\": held in %s, to stand on tile %d when that sector is entered", (INT32)pSoldier->ubProfile, pSoldier->GetName(),
				( pSoldier->sSectorX > 0 && pSoldier->sSectorY > 0 ) ? SectorText( SECTOR( pSoldier->sSectorX, pSoldier->sSectorY ) ).c_str() : "?",
				(INT32)pSoldier->usStrategicInsertionData );
	}
	if ( !iCaptives )
		Log( "SECTORVAL captives: none" );

	// the gear: on the map if the prison is loaded, else in the sector's item file
	std::vector<WORLDITEM> items;
	if ( fHere )
		items = gWorldItems;
	else
	{
		UINT32 uiItems = 0;
		if ( GetNumberOfWorldItemsFromTempItemFile( gModSettings.ubTixaPrisonSectorX, gModSettings.ubTixaPrisonSectorY, 0, &uiItems, FALSE ) && uiItems )
		{
			items.resize( uiItems );
			if ( !LoadWorldItemsFromTempItemFile( gModSettings.ubTixaPrisonSectorX, gModSettings.ubTixaPrisonSectorY, 0, items ) )
				items.clear();
		}
	}
	for ( INT32 k = 0; k < 3; ++k )
	{
		const INT32 iTile = gModSettings.iTixaPrisonPOWItemGridNo[ k ];
		if ( ( k > 0 && iTile == gModSettings.iTixaPrisonPOWItemGridNo[ 0 ] ) || ( k > 1 && iTile == gModSettings.iTixaPrisonPOWItemGridNo[ 1 ] ) )
			continue;
		INT32 iCount = 0;
		for ( size_t i = 0; i < items.size(); ++i )
			iCount += ( items[ i ].fExists && items[ i ].sGridNo == iTile ) ? 1 : 0;
		Log( "SECTORVAL gear tile %d: %d items%s", iTile, iCount, fHere ? "" : " (the sector's item file)" );
	}
}

static void Capture( const std::vector<std::string>& words, VRSectorLog Log )
{
	if ( !SurfaceLoaded() || words.size() < 2 || words.size() > 4 )
	{
		Log( "SECTORVAL capture: FAULT, needs one to three profiles and a loaded surface sector" );
		return;
	}
	if ( SECTOR( gWorldSectorX, gWorldSectorY ) == SECTOR( gModSettings.ubTixaPrisonSectorX, gModSettings.ubTixaPrisonSectorY ) )
	{
		Log( "SECTORVAL capture: FAULT, the prison is the loaded sector, so the gear would not get there" );
		return;
	}
	// as a lost battle does it: begin, every captive, end (which starts the quest)
	BeginCaptureSquence();
	for ( size_t i = 1; i < words.size(); ++i )
	{
		SOLDIERTYPE* pSoldier = MercOnTeam( atoi( words[ i ].c_str() ) );
		if ( !pSoldier || !pSoldier->bInSector )
		{
			Log( "SECTORVAL capture %s: FAULT, not on the team in this sector", words[ i ].c_str() );
			continue;
		}
		EnemyCapturesPlayerSoldier( pSoldier );
		Log( "SECTORVAL capture %s: a captive now %d", words[ i ].c_str(), (INT32)( pSoldier->bAssignment == ASSIGNMENT_POW ) );
	}
	EndCaptureSequence();
	Captives( Log );
}

static void OpenDoor( INT32 iGridNo, VRSectorLog Log )
{
	STRUCTURE* pStructure = ( gfWorldLoaded && !TileIsOutOfBounds( iGridNo ) ) ? FindStructure( iGridNo, STRUCTURE_ANYDOOR ) : NULL;
	if ( !pStructure || ( pStructure->fFlags & STRUCTURE_OPEN ) )
	{
		Log( "SECTORVAL opendoor %d: FAULT, no closed door on that tile", iGridNo );
		return;
	}
	// a merc opens it, as in play: the player's mercs find their way by what the team knows of a door, and a door that nobody
	// opens and nobody sees stays closed for them
	SOLDIERTYPE* pOpener = NULL;
	const std::vector<SOLDIERTYPE*> mercs = Team( OUR_TEAM );
	for ( size_t i = 0; i < mercs.size() && !pOpener; ++i )
		if ( mercs[ i ]->bInSector && mercs[ i ]->bAssignment != ASSIGNMENT_POW && mercs[ i ]->stats.bLife >= OKLIFE )
			pOpener = mercs[ i ];
	if ( !pOpener )
	{
		Log( "SECTORVAL opendoor %d: FAULT, no free merc here to open it", iGridNo );
		return;
	}
	DOOR* pDoor = FindDoorInfoAtGridNo( iGridNo );
	const INT32 iLocked = pDoor ? (INT32)pDoor->fLocked : -1;
	if ( pDoor )
		pDoor->fLocked = FALSE;		// forced: the lock is open
	const auto ubNoise = pOpener->ubDoorOpeningNoise;
	pOpener->ubDoorOpeningNoise = 0;		// no noise: the merc stands elsewhere
	HandleDoorChangeFromGridNo( pOpener, iGridNo, FALSE );		// the game itself looks at the captives in here
	pOpener->ubDoorOpeningNoise = ubNoise;
	pStructure = FindStructure( iGridNo, STRUCTURE_ANYDOOR );
	DOOR_STATUS* pStatus = GetDoorStatus( iGridNo );
	Log( "SECTORVAL opendoor %d: opened by \"%ls\", locked before %d (-1: no lock), open now %d, known as open %d", iGridNo, pOpener->GetName(), iLocked,
		(INT32)( pStructure && ( pStructure->fFlags & STRUCTURE_OPEN ) ), pStatus ? (INT32)( ( pStatus->ubFlags & DOOR_PERCEIVED_OPEN ) != 0 ) : -1 );
	Captives( Log );
}

// as the cheat Ctrl+T of the strategic map does, for every group of the player's that is not travelling
static void SquadTo( INT32 iColumn, INT32 iRow, VRSectorLog Log )
{
	if ( guiCurrentScreen != MAP_SCREEN || iColumn < 1 || iColumn > 16 || iRow < 1 || iRow > 16 )
	{
		Log( "SECTORVAL squadto: FAULT, needs the strategic map, a column and a row" );
		return;
	}
	std::vector<UINT8> groups;
	const std::vector<SOLDIERTYPE*> mercs = Team( OUR_TEAM );
	for ( size_t i = 0; i < mercs.size(); ++i )
	{
		const SOLDIERTYPE* pSoldier = mercs[ i ];
		if ( pSoldier->bAssignment >= ON_DUTY || !pSoldier->ubGroupID || pSoldier->flags.fBetweenSectors || pSoldier->stats.bLife < OKLIFE ||
			 ( pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) || ( pSoldier->sSectorX == iColumn && pSoldier->sSectorY == iRow ) )
			continue;
		if ( std::find( groups.begin(), groups.end(), pSoldier->ubGroupID ) == groups.end() )
			groups.push_back( pSoldier->ubGroupID );
	}
	if ( groups.empty() )
	{
		Log( "SECTORVAL squadto: FAULT, no squad to move" );
		return;
	}
	// from the south, or from the north in the map's last row
	const INT16 sFromY = (INT16)( iRow < 16 ? iRow + 1 : iRow - 1 );
	for ( size_t i = 0; i < groups.size(); ++i )
		PlaceGroupInSector( groups[ i ], (INT16)iColumn, sFromY, (INT16)iColumn, (INT16)iRow, 0, TRUE );
	CheckAndHandleUnloadingOfCurrentWorld();
	ChangeSelectedMapSector( (INT16)iColumn, (INT16)iRow, 0 );
	Log( "SECTORVAL squadto %s: %d squads moved; sector chosen on the map %d, %d", SectorText( SECTOR( iColumn, iRow ) ).c_str(), (INT32)groups.size(),
		(INT32)sSelMapX, (INT32)sSelMapY );
}

// --- snakes and thieves -----------------------------------------------------------------------------------------

static void Values( BOOLEAN fSnakes, VRSectorLog Log )
{
	INT32 iSectors = 0;
	for ( INT32 iSector = 0; iSector < 256; ++iSector )
	{
		const SECTOR_EXT_DATA& data = SectorExternalData[ iSector ][ 0 ];
		if ( fSnakes ? !data.snakechance : !data.wealth )
			continue;
		++iSectors;
		CHAR16 szName[ 128 ];
		GetSectorIDString( SECTORX( iSector ), SECTORY( iSector ), 0, szName, TRUE );
		if ( fSnakes )
			Log( "SECTORVAL snakes %s: chance %d, number %d", SectorText( iSector ).c_str(), (INT32)data.snakechance, (INT32)data.numsnakes );
		else
			Log( "SECTORVAL wealth %s: %d (%ls)", SectorText( iSector ).c_str(), (INT32)data.wealth, szName );
	}
	if ( fSnakes )
		Log( "SECTORVAL snakes: %d sectors; snakes on %d", iSectors, (INT32)gGameExternalOptions.gfAllowSnakes );
	else
		Log( "SECTORVAL wealth: %d sectors", iSectors );
}

static void SnakeBite( INT32 iTimes, VRSectorLog Log )
{
	if ( !SurfaceLoaded() || iTimes < 1 || iTimes > 200 )
	{
		Log( "SECTORVAL snakebite: FAULT, needs a loaded surface sector and a number from 1 to 200" );
		return;
	}
	std::vector<SOLDIERTYPE*> mercs = Team( OUR_TEAM );
	for ( size_t i = mercs.size(); i-- > 0; )
		if ( !mercs[ i ]->bInSector || mercs[ i ]->stats.bLife <= 0 || ( mercs[ i ]->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
			mercs.erase( mercs.begin() + i );
	const size_t uiMercs = mercs.size();
	std::vector<INT32> start( uiMercs ), bitten( uiMercs, 0 ), beaten( uiMercs, 0 );
	for ( size_t i = 0; i < uiMercs; ++i )
		start[ i ] = mercs[ i ]->stats.bLife;
	for ( INT32 iRound = 0; iRound < iTimes; ++iRound )
	{
		std::vector<INT32> life( uiMercs ), breath( uiMercs );
		for ( size_t i = 0; i < uiMercs; ++i )
		{
			life[ i ] = mercs[ i ]->stats.bLife;
			breath[ i ] = mercs[ i ]->sBreathRed;
		}
		HandleEnvironmentHazard();
		for ( size_t i = 0; i < uiMercs; ++i )
		{
			// every attack costs breath; only a bite costs life
			if ( mercs[ i ]->stats.bLife < life[ i ] )
				++bitten[ i ];
			else if ( mercs[ i ]->sBreathRed != breath[ i ] )
				++beaten[ i ];
		}
	}
	for ( size_t i = 0; i < uiMercs; ++i )
		Log( "SECTORVAL snakebite %d rounds, %d \"%ls\": in water %d (terrain %d), defence %d%%; bitten %d times, snake beaten off %d times, life %d before, %d after",
			iTimes, (INT32)mercs[ i ]->ubProfile, mercs[ i ]->GetName(), (INT32)( TERRAIN_IS_WATER( mercs[ i ]->bOverTerrainType ) ? 1 : 0 ),
			(INT32)mercs[ i ]->bOverTerrainType, (INT32)mercs[ i ]->GetWaterSnakeDefenseChance(), bitten[ i ], beaten[ i ], start[ i ], (INT32)mercs[ i ]->stats.bLife );
}

static INT32 MoneyOn( SOLDIERTYPE* pSoldier )
{
	INT32 iMoney = 0;
	for ( size_t i = 0; i < pSoldier->inv.size(); ++i )
		if ( pSoldier->inv[ i ].exists() && Item[ pSoldier->inv[ i ].usItem ].usItemClass == IC_MONEY )
			iMoney += (INT32)pSoldier->inv[ i ][ 0 ]->data.money.uiMoneyAmount;
	return( iMoney );
}

static void Thief( INT32 iProfile, INT32 iTimes, VRSectorLog Log )
{
	SOLDIERTYPE* pSoldier = MercOnTeam( iProfile );
	if ( !pSoldier || guiCurrentScreen != MAP_SCREEN || iTimes < 1 || iTimes > 200 )
	{
		Log( "SECTORVAL thief: FAULT, needs a merc on the team, a number from 1 to 200 and the strategic map" );
		return;
	}
	const INT32 iSector = SECTOR( pSoldier->sSectorX, pSoldier->sSectorY );
	const UINT8 ubTown = GetTownIdForSector( pSoldier->sSectorX, pSoldier->sSectorY );
	const UINT16 usBackground = gMercProfiles[ iProfile ].usBackground;
	if ( !UsingBackGroundSystem() || usBackground >= NUM_BACKGROUND || pSoldier->bSectorZ )
	{
		Log( "SECTORVAL thief: FAULT, backgrounds are off or he is underground" );
		return;
	}
	// forced: his background makes him a thief for these hours
	const UINT64 uiFlags = zBackground[ usBackground ].uiFlags;
	zBackground[ usBackground ].uiFlags |= BACKGROUND_SCROUNGING;
	const INT32 iBefore = MoneyOn( pSoldier );
	const INT32 iLoyalty = ( ubTown != BLANK_SECTOR ) ? (INT32)gTownLoyalty[ ubTown ].ubRating : -1;
	INT32 iThefts = 0, iLeast = 0, iMost = 0, iMoney = iBefore;
	for ( INT32 i = 0; i < iTimes; ++i )
	{
		HourlyStealUpdate();
		const INT32 iNow = MoneyOn( pSoldier ), iGain = iNow - iMoney;
		iMoney = iNow;
		if ( iGain <= 0 )
			continue;
		iLeast = iThefts ? min( iLeast, iGain ) : iGain;
		iMost = max( iMost, iGain );
		++iThefts;
	}
	zBackground[ usBackground ].uiFlags = uiFlags;
	Log( "SECTORVAL thief %d \"%ls\" in %s, wealth %d: a thief by his own background %d, chance %d%%; %d of %d tries brought money, $%d to $%d; money on him %d before, %d after; town loyalty %d before, %d after (-1: no town)",
		iProfile, pSoldier->GetName(), SectorText( iSector ).c_str(), (INT32)SectorExternalData[ iSector ][ 0 ].wealth, ( uiFlags & BACKGROUND_SCROUNGING ) ? 1 : 0,
		(INT32)pSoldier->GetThiefStealMoneyChance(), iThefts, iTimes, iLeast, iMost, iBefore, iMoney, iLoyalty,
		( ubTown != BLANK_SECTOR ) ? (INT32)gTownLoyalty[ ubTown ].ubRating : -1 );
}

// --- 1.13's features that are off by default: raids, workers, volunteers, factories -------------------------------

static INT32 TownRating( INT32 iSector )
{
	const UINT8 ubTown = GetTownIdForSector( SECTORX( iSector ), SECTORY( iSector ) );
	return( ubTown != BLANK_SECTOR ? (INT32)gTownLoyalty[ ubTown ].ubRating : -1 );
}

static BOOLEAN IsThePlayers( INT32 iSector )
{
	return( !StrategicMap[ SECTOR_INFO_TO_STRATEGIC_INDEX( iSector ) ].fEnemyControlled );
}

// the rule of CreatureAttackTown_OtherCreatures: raiders come out of a neighbouring sector that is no town and can be crossed
static INT32 WaysIn( INT32 iSector )
{
	static const INT16 sDX[ 4 ] = { 0, 1, 0, -1 }, sDY[ 4 ] = { -1, 0, 1, 0 };		// north, east, south, west
	INT32 iWays = 0;
	for ( INT32 i = 0; i < 4; ++i )
	{
		const INT16 sX = SECTORX( iSector ) + sDX[ i ], sY = SECTORY( iSector ) + sDY[ i ];
		if ( sX < 1 || sX > 16 || sY < 1 || sY > 16 || GetTownIdForSector( sX, sY ) != BLANK_SECTOR )
			continue;
		const UINT8 ubGround = SectorInfo[ SECTOR( sX, sY ) ].ubTraversability[ i ];
		iWays += ( ubGround != GROUNDBARRIER && ubGround != TOWN && ubGround != WATER && ubGround != EDGEOFWORLD ) ? 1 : 0;
	}
	return( iWays );
}

static void Raids( VRSectorLog Log )
{
	static const char* const szKind[ 3 ] = { "bloodcats", "zombies", "bandits" };
	const BOOLEAN fOn[ 3 ] = { gGameExternalOptions.gRaid_Bloodcats, gGameExternalOptions.gRaid_Zombies, gGameExternalOptions.gRaid_Bandits };
	INT32 iReady[ 3 ];
	GetRaidPersonnel( iReady[ 0 ], iReady[ 1 ], iReady[ 2 ] );
	for ( INT32 k = 0; k < 3; ++k )
	{
		std::string targets, closed;
		INT32 iTargets = 0;
		for ( INT32 iSector = 0; iSector < 256; ++iSector )
			if ( SectorExternalData[ iSector ][ 0 ].usSectorFlagMask & ( SECTORFLAG_RAIDPOSSIBLE_BLOODCAT << k ) )
			{
				++iTargets;
				targets += " " + SectorText( iSector );
				if ( !WaysIn( iSector ) )
					closed += " " + SectorText( iSector );
			}
		Log( "SECTORVAL raids by %s: on %d, ready to raid %d, %d targets:%s%s%s", szKind[ k ], (INT32)fOn[ k ], iReady[ k ], iTargets, targets.c_str(),
			closed.empty() ? "" : "; FAULT, no way in:", closed.c_str() );
	}
}

static void Raid( const std::string& kind, INT32 iColumn, INT32 iRow, VRSectorLog Log )
{
	const INT32 k = ( kind == "bloodcats" ) ? 0 : ( kind == "zombies" ) ? 1 : ( kind == "bandits" ) ? 2 : -1;
	if ( k < 0 || iColumn < 1 || iColumn > 16 || iRow < 1 || iRow > 16 )
	{
		Log( "SECTORVAL raid: FAULT, needs bloodcats, zombies or bandits, a column and a row" );
		return;
	}
	const INT32 iSector = SECTOR( iColumn, iRow );
	AddRaidPersonnel( k == 0 ? 50 : 0, k == 1 ? 50 : 0, k == 2 ? 50 : 0 );		// forced: enough raiders are ready
	SectorInfo[ iSector ].ubDayOfLastCreatureAttack = 0;
	gubNumCreaturesAttackingTown = 0;
	const INT32 iLoyalty = TownRating( iSector );
	CreatureAttackTown_OtherCreatures( (UINT8)iSector, (UINT8)( k == 0 ? CREATURE_ATTACK_TYPE_BLOODCAT : k == 1 ? CREATURE_ATTACK_TYPE_ZOMBIE : CREATURE_ATTACK_TYPE_BANDIT ) );
	// a raid that happened leaves its day in the sector, whoever met it
	const BOOLEAN fRaid = SectorInfo[ iSector ].ubDayOfLastCreatureAttack != 0;
	Log( "SECTORVAL raid by %s on %s: happened %d, raiders %d, kind of battle %d; the player's %d, militia there %d, mercs there %d; town loyalty %d before, %d after%s",
		kind.c_str(), SectorText( iSector ).c_str(), (INT32)fRaid, (INT32)gubNumCreaturesAttackingTown, (INT32)gubCreatureBattleCode, (INT32)IsThePlayers( iSector ),
		(INT32)NumNonPlayerTeamMembersInSector( iColumn, iRow, MILITIA_TEAM ), (INT32)NumPlayerTeamMembersInSector( iColumn, iRow, 0 ), iLoyalty, TownRating( iSector ),
		fRaid ? "" : " (no raid)" );
}

static void Workers( INT32 iColumn, INT32 iRow, INT32 iAdd, VRSectorLog Log )
{
	if ( iColumn >= 1 && iColumn <= 16 && iRow >= 1 && iRow <= 16 )
	{
		const UINT8 ubTown = GetTownIdForSector( iColumn, iRow );
		if ( ubTown == BLANK_SECTOR )
			Log( "SECTORVAL workers: FAULT, no town there" );
		else
			AddTownWorkers( ubTown, (INT16)iAdd );		// as a merc training them does, here at once
	}
	Log( "SECTORVAL workers: mines need them %d, part there at once %.2f", (INT32)gGameExternalOptions.fMineRequiresWorkers, gGameExternalOptions.dInitialWorkerRate );
	for ( INT32 iSector = 0; iSector < 256; ++iSector )
		if ( SectorExternalData[ iSector ][ 0 ].maxworkers )
			Log( "SECTORVAL workers %s: room for %d, there %d, the player's %d", SectorText( iSector ).c_str(), (INT32)SectorExternalData[ iSector ][ 0 ].maxworkers,
				(INT32)SectorInfo[ iSector ].usWorkers, (INT32)IsThePlayers( iSector ) );
	for ( INT8 bMine = 0; bMine < (INT8)gMineStatus.size(); ++bMine )
	{
		const INT8 bTown = GetTownAssociatedWithMine( bMine );
		UINT16 usMost = 0;
		const UINT16 usThere = GetTownWorkers( bTown, usMost );
		Log( "SECTORVAL workers mine %d: town %d, workers %d of %d in the player's sectors, work force %d%%", (INT32)bMine, (INT32)bTown, (INT32)usThere, (INT32)usMost,
			(INT32)GetAvailableWorkForceForMineForPlayer( bMine ) );
	}
}

static void Volunteers( INT32 iHours, VRSectorLog Log )
{
	INT32 iSectors = 0, iPeople = 0, iOurs = 0;
	for ( INT32 iSector = 0; iSector < 256; ++iSector )
	{
		const INT32 iHere = SectorExternalData[ iSector ][ 0 ].usCivilianPopulation;
		iSectors += iHere ? 1 : 0;
		iPeople += iHere;
		if ( iHere && IsThePlayers( iSector ) )
		{
			iOurs += iHere;
			Log( "SECTORVAL volunteers %s: %d people, loyalty %d (-1: no town)", SectorText( iSector ).c_str(), iHere, TownRating( iSector ) );
		}
	}
	const FLOAT dBefore = LaptopSaveInfo.dMilitiaVolunteerPool, dGain = CalcHourlyVolunteerGain();
	for ( INT32 i = 0; i < iHours; ++i )
		UpdateVolunteers();
	Log( "SECTORVAL volunteers: pool on %d; %d people in %d sectors, %d of them in the player's; %.3f volunteers an hour; pool %.2f before, %.2f after %d hours, the game counts %d",
		(INT32)gGameExternalOptions.fMilitiaVolunteerPool, iPeople, iSectors, iOurs, dGain, dBefore, LaptopSaveInfo.dMilitiaVolunteerPool, iHours, (INT32)GetVolunteerPool() );
}

static INT32 ItemsIn( INT32 iSector, UINT16 usItem )
{
	std::vector<WORLDITEM> items;
	if ( SurfaceLoaded() && SECTOR( gWorldSectorX, gWorldSectorY ) == iSector )
		items = gWorldItems;
	else
	{
		UINT32 uiItems = 0;
		if ( GetNumberOfWorldItemsFromTempItemFile( SECTORX( iSector ), SECTORY( iSector ), 0, &uiItems, FALSE ) && uiItems )
		{
			items.resize( uiItems );
			if ( !LoadWorldItemsFromTempItemFile( SECTORX( iSector ), SECTORY( iSector ), 0, items ) )
				items.clear();
		}
	}
	INT32 iCount = 0;
	for ( size_t i = 0; i < items.size(); ++i )
		iCount += ( items[ i ].fExists && items[ i ].object.usItem == usItem ) ? (INT32)items[ i ].object.ubNumberOfObjects : 0;
	return( iCount );
}

static std::string LineName( const PRODUCTION_LINE& line )
{
	CHAR8 szName[ 96 ];
	sprintf( szName, "%.80ls", wcslen( line.szProductionName ) ? line.szProductionName : line.usItemToCreate != NOTHING ? Item[ line.usItemToCreate ].szItemName : L"--" );
	return( szName );
}

static void Factories( VRSectorLog Log )
{
	INT32 iLines = 0;
	for ( INT32 iSector = 0; iSector < 256; ++iSector )
		for ( UINT16 usType = 0; usType < NUM_FACILITY_TYPES; ++usType )
		{
			if ( !gFacilityLocations[ iSector ][ usType ].fFacilityHere )
				continue;
			const std::vector<PRODUCTION_LINE>& lines = gFacilityTypes[ usType ].ProductionData;
			for ( size_t i = 0; i < lines.size(); ++i )
			{
				if ( !VRProductionLineIsHere( lines[ i ], iSector ) )
					continue;
				++iLines;
				const INT32 iProgress = GetFactoryLeftoverProgress( SECTORX( iSector ), SECTORY( iSector ), 0, usType, (UINT16)i );
				const INT32 iLoyalty = TownRating( iSector );
				Log( "SECTORVAL factory %s type %d line %d \"%s\": the player's %d, %s, progress %d of %d minutes, $%d an hour, tile %d, loyalty %d of %d, staff needed %d, made so far %d",
					SectorText( iSector ).c_str(), (INT32)usType, (INT32)i, LineName( lines[ i ] ).c_str(), (INT32)IsThePlayers( iSector ),
					iProgress < -10 ? "closed by the script" : iProgress < 0 ? "off" : "on", iProgress, lines[ i ].sMinutesRequired, lines[ i ].sHourlyCost, lines[ i ].sGridNo_Creation,
					iLoyalty, (INT32)lines[ i ].usOptional_LoyaltyRequired, ( lines[ i ].usProductionFlags & REQUIRES_STAFFING ) ? 1 : 0,
					lines[ i ].usItemToCreate != NOTHING ? ItemsIn( iSector, lines[ i ].usItemToCreate ) : 0 );
			}
		}
	Log( "SECTORVAL factories: on %d, %d production lines", (INT32)gGameExternalOptions.fFactories, iLines );
}

static void Factory( INT32 iColumn, INT32 iRow, INT32 iType, INT32 iLine, const std::string& how, VRSectorLog Log )
{
	const INT32 iSector = ( iColumn >= 1 && iColumn <= 16 && iRow >= 1 && iRow <= 16 ) ? SECTOR( iColumn, iRow ) : -1;
	if ( iSector < 0 || iType < 0 || iType >= NUM_FACILITY_TYPES || !gFacilityLocations[ iSector ][ iType ].fFacilityHere || iLine < 0 ||
		 iLine >= (INT32)gFacilityTypes[ iType ].ProductionData.size() || !VRProductionLineIsHere( gFacilityTypes[ iType ].ProductionData[ iLine ], iSector ) || ( how != "on" && how != "off" ) )
	{
		Log( "SECTORVAL factory: FAULT, needs a column, a row, a facility type there, one of its lines, and on or off" );
		return;
	}
	// as a click on the laptop's production page does, which refuses what the script or the town's loyalty closes
	const PRODUCTION_LINE& line = gFacilityTypes[ iType ].ProductionData[ iLine ];
	const INT32 iBefore = GetFactoryLeftoverProgress( iColumn, iRow, 0, iType, iLine ), iLoyalty = TownRating( iSector );
	if ( !IsThePlayers( iSector ) || iBefore < -10 || ( iLoyalty >= 0 && iLoyalty < line.usOptional_LoyaltyRequired ) )
	{
		Log( "SECTORVAL factory %s type %d line %d \"%s\": refused; the player's %d, script %d, loyalty %d of %d", SectorText( iSector ).c_str(), iType, iLine,
			LineName( line ).c_str(), (INT32)IsThePlayers( iSector ), iBefore, iLoyalty, (INT32)line.usOptional_LoyaltyRequired );
		return;
	}
	SetFacilityProductionState( iColumn, iRow, 0, iType, iLine, how == "on" );
	const INT32 iAfter = GetFactoryLeftoverProgress( iColumn, iRow, 0, iType, iLine );
	Log( "SECTORVAL factory %s type %d line %d \"%s\": %s, progress %d before, %d after%s", SectorText( iSector ).c_str(), iType, iLine, LineName( line ).c_str(), how.c_str(),
		iBefore, iAfter, ( iAfter >= 0 ) == ( how == "on" ) ? "" : " FAULT" );
}

static void FactoryHours( INT32 iHours, VRSectorLog Log )
{
	if ( iHours < 1 || iHours > 100 )
	{
		Log( "SECTORVAL factoryhours: FAULT, needs a number from 1 to 100" );
		return;
	}
	const INT32 iBefore = LaptopSaveInfo.iCurrentBalance;
	for ( INT32 i = 0; i < iHours; ++i )
		HourlyFactoryUpdate();
	Log( "SECTORVAL factoryhours %d: money %d before, %d after", iHours, iBefore, (INT32)LaptopSaveInfo.iCurrentBalance );
}

// forced: things in quantity on the ground where a sector's factory makes its own, so that a line has what it uses up
static void Stock( INT32 iItem, INT32 iCount, INT32 iGridNo, VRSectorLog Log )
{
	if ( !SurfaceLoaded() || iItem < 1 || iItem >= (INT32)gMAXITEMS_READ || iCount < 1 || iCount > 50 || TileIsOutOfBounds( iGridNo ) )
	{
		Log( "SECTORVAL stock: FAULT, needs an item, a number from 1 to 50, a tile and a loaded surface sector" );
		return;
	}
	for ( INT32 i = 0; i < iCount; ++i )
	{
		OBJECTTYPE object;
		CreateItem( (UINT16)iItem, 100, &object );
		AddItemToPool( iGridNo, &object, VISIBLE, 0, WORLD_ITEM_REACHABLE, 0 );
	}
	Log( "SECTORVAL stock: %d of item %d put on tile %d", iCount, iItem, iGridNo );
}

void VRSectorTest( const char* szLine, VRSectorLog Log )
{
	const std::vector<std::string> words = Words( szLine );
	const std::string what = words.empty() ? "" : words[ 0 ];
	const std::string which = words.size() > 1 ? words[ 1 ] : "";

	if ( what == "pmc" && which.empty() )
		PmcReport( Log );
	else if ( what == "pmc" && which == "page" )
		PmcPage( words.size() > 2 ? words[ 2 ] : "", Log );
	else if ( what == "pmc" && which == "order" )
		PmcOrder( Number( words, 2, -1 ), Number( words, 3, -1 ), Number( words, 4, 0 ), Number( words, 5, 0 ), Log );
	else if ( what == "cells" )
		Cells( Log );
	else if ( what == "prisoners" )
		Prisoners( Number( words, 1, 0 ), Log );
	else if ( what == "capture" )
		Capture( words, Log );
	else if ( what == "captives" )
		Captives( Log );
	else if ( what == "opendoor" )
		OpenDoor( Number( words, 1, NOWHERE ), Log );
	else if ( what == "squadto" )
		SquadTo( Number( words, 1, 0 ), Number( words, 2, 0 ), Log );
	else if ( what == "snakes" )
		Values( TRUE, Log );
	else if ( what == "snakebite" )
		SnakeBite( Number( words, 1, 0 ), Log );
	else if ( what == "wealth" )
		Values( FALSE, Log );
	else if ( what == "raids" )
		Raids( Log );
	else if ( what == "raid" )
		Raid( which, Number( words, 2, 0 ), Number( words, 3, 0 ), Log );
	else if ( what == "workers" )
		Workers( Number( words, 1, 0 ), Number( words, 2, 0 ), Number( words, 3, 0 ), Log );
	else if ( what == "volunteers" )
		Volunteers( Number( words, 1, 0 ), Log );
	else if ( what == "factories" )
		Factories( Log );
	else if ( what == "factory" )
		Factory( Number( words, 1, 0 ), Number( words, 2, 0 ), Number( words, 3, -1 ), Number( words, 4, -1 ), words.size() > 5 ? words[ 5 ] : "", Log );
	else if ( what == "factoryhours" )
		FactoryHours( Number( words, 1, 0 ), Log );
	else if ( what == "stock" )
		Stock( Number( words, 1, 0 ), Number( words, 2, 0 ), Number( words, 3, NOWHERE ), Log );
	else if ( what == "thief" )
		Thief( Number( words, 1, -1 ), Number( words, 2, 0 ), Log );
	else
		Log( "SECTORVAL: FAULT, not understood: %s", szLine ? szLine : "" );
}
