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
	DOOR* pDoor = FindDoorInfoAtGridNo( iGridNo );
	const INT32 iLocked = pDoor ? (INT32)pDoor->fLocked : -1;
	if ( pDoor )
		pDoor->fLocked = FALSE;		// forced: the lock is open
	HandleDoorChangeFromGridNo( NULL, iGridNo, TRUE );
	pStructure = FindStructure( iGridNo, STRUCTURE_ANYDOOR );
	Log( "SECTORVAL opendoor %d: locked before %d (-1: no lock), open now %d", iGridNo, iLocked, (INT32)( pStructure && ( pStructure->fFlags & STRUCTURE_OPEN ) ) );
	// the door's own code looks only at what was open before its picture changed, so the captives are looked at once more
	DoPOWPathChecks();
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
	else if ( what == "thief" )
		Thief( Number( words, 1, -1 ), Number( words, 2, 0 ), Log );
	else
		Log( "SECTORVAL: FAULT, not understood: %s", szLine ? szLine : "" );
}
