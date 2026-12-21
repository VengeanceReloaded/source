#include "VROldSave.h"
#include "VRSaveGame.h"
#include "VRGameOptions.h"
#include "VRText.h"
#include "message.h"
#include "Rebel Command.h"
#include "Strategic Town Loyalty.h"
#include "Font Control.h"
#include <string>
#include "VROldSaveStructs.h"
#include "VRProfiles.h"
#include "Overhead.h"
#include "GameSettings.h"
#include "BufferMan.h"
#include "strategicmap.h"
#include "Soldier Profile.h"
#include "Game Event Hook.h"
#include "Game Events.h"
#include "Game Clock.h"
#include "VRCivGroups.h"
#include "strategic.h"
#include "Strategic Status.h"
#include "laptopsave.h"
#include <cstddef>
#include <cstring>

// Header as old V:R wrote it. Its game options are also 515 bytes, but a few mean something else
// (VRFixOldGameOptions).
typedef struct
{
	UINT32			uiSavedGameVersion;
	CHAR8			zGameVersionNumber[ GAME_VERSION_LENGTH ];
	CHAR16			sSavedGameDesc[ SIZE_OF_SAVE_GAME_DESC ];
	UINT32			uiFlags;
	UINT32			uiDay;
	UINT8			ubHour;
	UINT8			ubMin;
	INT16			sSectorX;
	INT16			sSectorY;
	INT8			bSectorZ;
	UINT8			ubNumOfMercsOnPlayersTeam;	// two bytes today
	INT32			iCurrentBalance;
	UINT32			uiCurrentScreen;
	BOOLEAN			fAlternateSector;
	BOOLEAN			fWorldLoaded;
	UINT8			ubLoadScreenID;
	GAME_OPTIONS	sInitialGameOptions;
	UINT32			uiRandom;
	UINT8			ubFiller[500];
} VROldSavedGameHeader;

static_assert( sizeof( GAME_OPTIONS ) == 515, "GAME_OPTIONS changed size; the old header no longer matches" );
static_assert( offsetof( VROldSavedGameHeader, ubNumOfMercsOnPlayersTeam ) == 291, "old save header layout" );
static_assert( offsetof( VROldSavedGameHeader, iCurrentBalance ) == 292, "old save header layout" );
static_assert( offsetof( VROldSavedGameHeader, sInitialGameOptions ) == 303, "old save header layout" );
static_assert( offsetof( VROldSavedGameHeader, uiRandom ) == 820, "old save header layout" );
static_assert( sizeof( VROldSavedGameHeader ) == sizeof( SAVED_GAME_HEADER ), "old and new save headers differ in size" );

// Byte 20 was Die Hard (iron man level today); 11, 13 and 15 to 19 held settings since moved out of
// the options. Returns the old Die Hard setting.
static BOOLEAN VRFixOldGameOptions( GAME_OPTIONS* pOptions )
{
	BOOLEAN fDieHard = ( pOptions->ubIronManMode != 0 );

	pOptions->ubIronManMode = 0;
	pOptions->ubFiller1 = 0;
	pOptions->ubFiller2 = 0;
	pOptions->ubFiller3 = 0;
	pOptions->ubFiller4 = 0;
	pOptions->ubFiller5 = 0;
	pOptions->ubFiller6 = 0;
	pOptions->ubFiller7 = 0;

	return( fDieHard );
}

// Six settings kept with each campaign then, in settings files today; for VRTellAboutOldSettings.
struct VROldSetting { VRTextId text; BOOLEAN fOld; BOOLEAN fNow; };
static VROldSetting gVROldSettings[ 6 ];

void VRTakeOldGameOptions( GAME_OPTIONS* pOptions )
{
	const VROldSetting settings[ 6 ] = {
		{ VR_TEXT_SETTING_NCTH, pOptions->ubFiller7 != 0, UsingNewCTHSystem() },
		{ VR_TEXT_SETTING_INTERRUPTS, pOptions->ubFiller4 != 0, gGameExternalOptions.fImprovedInterruptSystem },
		{ VR_TEXT_SETTING_BACKGROUNDS, pOptions->ubFiller5 != 0, gGameExternalOptions.fBackGround },
		{ VR_TEXT_SETTING_FOOD, pOptions->ubFiller6 != 0, gGameExternalOptions.fFoodSystem },
		{ VR_TEXT_SETTING_INVENTORY_AP, pOptions->ubFiller3 != 0, gGameExternalOptions.fInventoryCostsAP },
		{ VR_TEXT_SETTING_ENEMIES_DROP_ALL, pOptions->ubFiller2 != 0, gGameExternalOptions.fEnemiesDropAllItems != 0 } };
	memcpy( gVROldSettings, settings, sizeof( gVROldSettings ) );

	// V:R's own bytes, read before they are cleared
	gVRGameOptions.ubMaxIMPCharacters = pOptions->ubFiller1;
	gVRGameOptions.fDieHardMode = VRFixOldGameOptions( pOptions );
	gVRGameOptions.fIncrementalIMPPrice = FALSE;
}

BOOLEAN VRIsOldVRSaveHeader( const SAVED_GAME_HEADER* pHeader )
{
	return( pHeader->uiSavedGameVersion == VR_OLD_VR_SAVE_GAME_VERSION && pHeader->ubVRSaveGameVersion == VR_SAVE_PLAIN_113 );
}

void VRReadOldSaveHeader( SAVED_GAME_HEADER* pHeader )
{
	if ( !VRIsOldVRSaveHeader( pHeader ) )
		return;

	VROldSavedGameHeader old;
	memcpy( &old, pHeader, sizeof( old ) );

	memset( pHeader, 0, sizeof( *pHeader ) );
	pHeader->uiSavedGameVersion = old.uiSavedGameVersion;
	memcpy( pHeader->zGameVersionNumber, old.zGameVersionNumber, sizeof( pHeader->zGameVersionNumber ) );
	memcpy( pHeader->sSavedGameDesc, old.sSavedGameDesc, sizeof( pHeader->sSavedGameDesc ) );
	pHeader->uiFlags = old.uiFlags;
	pHeader->uiDay = old.uiDay;
	pHeader->ubHour = old.ubHour;
	pHeader->ubMin = old.ubMin;
	pHeader->sSectorX = old.sSectorX;
	pHeader->sSectorY = old.sSectorY;
	pHeader->bSectorZ = old.bSectorZ;
	pHeader->ubNumOfMercsOnPlayersTeam = old.ubNumOfMercsOnPlayersTeam;
	pHeader->iCurrentBalance = old.iCurrentBalance;
	pHeader->uiCurrentScreen = old.uiCurrentScreen;
	pHeader->fAlternateSector = old.fAlternateSector;
	pHeader->fWorldLoaded = old.fWorldLoaded;
	pHeader->ubLoadScreenID = old.ubLoadScreenID;
	pHeader->sInitialGameOptions = old.sInitialGameOptions;
	VRFixOldGameOptions( &pHeader->sInitialGameOptions );
	pHeader->uiRandom = old.uiRandom;
	pHeader->ubVRSaveGameVersion = VR_SAVE_PLAIN_113;
}


// Loading, and the maps from old numbers to today's

static BOOLEAN gfVRLoadingOldSave = FALSE;

static ProfileID gusVROldProfileMap[ 256 ];

// player, enemy, creatures, militia, civilians, planning team; slots from the save's tactical status
#define VR_OLD_TEAMS			6
#define VR_OLD_TOTAL_SOLDIERS	254		// old NOBODY; 255 meant nobody too
static UINT32 guiVROldTeamFirst[ VR_OLD_TEAMS ] = { 0, 38, 102, 142, 206, 246 };
static UINT32 guiVROldTeamLast[ VR_OLD_TEAMS ] = { 37, 101, 141, 205, 245, 253 };

extern UINT16 bDefaultTeamRanges[ MAXTEAMS_SP ][ 2 ];

static INT16 gsVROldWorldSectorX = 0;
static INT16 gsVROldWorldSectorY = 0;
static INT8 gbVROldWorldSectorZ = 0;

BOOLEAN VRLoadingOldSave( void )
{
	return( gfVRLoadingOldSave );
}

// Where each block began, for "oldsave report" (compare tools/oldsave_reader.py) and the end check.
#define VR_MAX_OLD_BLOCKS	64
static const CHAR8* gszVROldBlock[ VR_MAX_OLD_BLOCKS ];
static INT32 giVROldBlockStart[ VR_MAX_OLD_BLOCKS ];
static UINT32 guiVROldBlocks = 0;
static BOOLEAN gfVROldSaveUnreadable = FALSE;

void VRNoteOldBlock( const CHAR8* szName, CHAR8** ppBuffer )
{
	// once per block, though called per record
	if ( guiVROldBlocks > 0 && !strcmp( gszVROldBlock[ guiVROldBlocks - 1 ], szName ) )
		return;
	if ( guiVROldBlocks < VR_MAX_OLD_BLOCKS )
	{
		gszVROldBlock[ guiVROldBlocks ] = szName;
		giVROldBlockStart[ guiVROldBlocks ] = (INT32)( *ppBuffer - gpLoadBufferStart );
		++guiVROldBlocks;
	}
}

BOOLEAN VROldSaveReadToItsEnd( CHAR8** ppBuffer )
{
	VRNoteOldBlock( "end of the file", ppBuffer );
	const BOOLEAN fEnd = !gfBufferLoadFailed && ( *ppBuffer == gpLoadBufferStart + giLoadBufferSize );
	if ( !fEnd )
	{
		DebugMsg( TOPIC_JA2, DBG_LEVEL_3, String( "Old V:R save read to %d of %d bytes", (INT32)( *ppBuffer - gpLoadBufferStart ), giLoadBufferSize ) );
		gfVROldSaveUnreadable = TRUE;
		if ( !gfBufferLoadFailed )	// for the load-failure note (VRLoadNotes.h)
		{
			gszBufferLoadFailedAt = "the end of an old V:R save, which the last block should have reached";
			giBufferLoadFailedOffset = (INT32)( *ppBuffer - gpLoadBufferStart );
		}
	}
	return( fEnd );
}

BOOLEAN VROldSaveWasUnreadable( void )
{
	return( gfVROldSaveUnreadable );
}

void VRReportOldBlocks( VROldSaveReportLine Line )
{
	for ( UINT32 i = 0; i < guiVROldBlocks; ++i )
		Line( gszVROldBlock[ i ], giVROldBlockStart[ i ] );
}

void VRBeginOldSaveLoad( SAVED_GAME_HEADER* pHeader )
{
	guiVROldBlocks = 0;
	gfVROldSaveUnreadable = FALSE;
	gfVRLoadingOldSave = VRIsOldVRSaveHeader( pHeader );
	if ( !gfVRLoadingOldSave )
		return;

	// V:R's characters had 1.13 cast slots and 202 to 219 (VRProfiles.h)
	for ( UINT32 i = 0; i < 256; ++i )
		gusVROldProfileMap[ i ] = (ProfileID)i;
	for ( UINT32 p = 0; p < NUM_PROFILES; ++p )
	{
		// the six merged with 1.13's characters have 1.13's numbers, below the shift
		const ProfileID old = VROldSlot( (ProfileID)p );
		if ( ( VRIsVRProfile( (ProfileID)p ) || ( p < VR_PROFILE_SHIFT && old != p ) ) && old < 256 )
			gusVROldProfileMap[ old ] = (ProfileID)p;
	}

	// An old save opens on the strategic map; its sector is loaded from today's map when next entered.
	pHeader->fWorldLoaded = FALSE;
	// kept in the sector's own flags; the header's would go to whichever sector loads first
	pHeader->fAlternateSector = FALSE;
}

void VREndOldSaveLoad( void )
{
	gfVRLoadingOldSave = FALSE;
}

SoldierID VROldSoldierSlot( UINT32 uiOldSlot )
{
	if ( uiOldSlot >= VR_OLD_TOTAL_SOLDIERS )
		return( NOBODY );

	for ( UINT32 t = 0; t < VR_OLD_TEAMS - 1; ++t )		// no planning team today
	{
		if ( uiOldSlot >= guiVROldTeamFirst[ t ] && uiOldSlot <= guiVROldTeamLast[ t ] )
		{
			// The player's team keeps its slots (starts at 0 in both), vehicles in merc slots included.
			if ( t == OUR_TEAM )
				return( SoldierID( (UINT16)uiOldSlot ) );

			const UINT32 uiNew = bDefaultTeamRanges[ t ][ 0 ] + ( uiOldSlot - guiVROldTeamFirst[ t ] );
			return( uiNew <= bDefaultTeamRanges[ t ][ 1 ] ? SoldierID( (UINT16)uiNew ) : NOBODY );
		}
	}

	return( NOBODY );
}

ProfileID VROldProfileNumber( UINT32 uiOldProfile )
{
	return( uiOldProfile < 256 ? gusVROldProfileMap[ uiOldProfile ] : (ProfileID)uiOldProfile );
}

void VRSetOldProfileNumber( UINT32 uiOldProfile, ProfileID usNew )
{
	if ( uiOldProfile < 256 )
		gusVROldProfileMap[ uiOldProfile ] = usNew;
}


BOOLEAN VRLoadOldTacticalStatus( CHAR8** ppBuffer )
{
	VRNoteOldBlock( "Tactical status", ppBuffer );
	VROldTacticalStatusType old;
	if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( old ), "old TacticalStatus" ) )
		return( FALSE );

	// The old slots, for every soldier number read from here on; defaults stay if they make no sense.
	BOOLEAN fTeamsSane = TRUE;
	for ( UINT32 t = 0; t < VR_OLD_TEAMS; ++t )
	{
		if ( old.Team[ t ].bFirstID > old.Team[ t ].bLastID || old.Team[ t ].bLastID >= VR_OLD_TOTAL_SOLDIERS )
			fTeamsSane = FALSE;
	}
	if ( fTeamsSane )
	{
		for ( UINT32 t = 0; t < VR_OLD_TEAMS; ++t )
		{
			guiVROldTeamFirst[ t ] = old.Team[ t ].bFirstID;
			guiVROldTeamLast[ t ] = old.Team[ t ].bLastID;
		}
	}

	VRCopyOldTacticalStatusType( old, gTacticalStatus );

	const UINT32 uiTeamSize[ MAXTEAMS_SP ] = {
		(UINT32)gGameExternalOptions.ubGameMaximumNumberOfPlayerMercs + gGameExternalOptions.ubGameMaximumNumberOfPlayerVehicles,
		gGameExternalOptions.ubGameMaximumNumberOfEnemies, gGameExternalOptions.ubGameMaximumNumberOfCreatures,
		gGameExternalOptions.ubGameMaximumNumberOfRebels, gGameExternalOptions.ubGameMaximumNumberOfCivilians,
		(UINT32)( bDefaultTeamRanges[ MAXTEAMS_SP - 1 ][ 1 ] - bDefaultTeamRanges[ MAXTEAMS_SP - 1 ][ 0 ] + 1 ) };
	for ( UINT32 t = 0; t < MAXTEAMS; ++t )
	{
		TacticalTeamType& team = gTacticalStatus.Team[ t ];
		const VROldTacticalTeamType& oldTeam = old.Team[ t ];
		if ( t < MAXTEAMS_SP )
		{
			team.bFirstID = bDefaultTeamRanges[ t ][ 0 ];
			UINT32 uiLast = bDefaultTeamRanges[ t ][ 0 ] + uiTeamSize[ t ] - 1;
			if ( t == OUR_TEAM && uiLast < guiVROldTeamLast[ OUR_TEAM ] )
				uiLast = guiVROldTeamLast[ OUR_TEAM ];		// every old player slot stays one
			if ( uiLast > bDefaultTeamRanges[ t ][ 1 ] )
				uiLast = bDefaultTeamRanges[ t ][ 1 ];
			team.bLastID = (UINT16)uiLast;
		}
		team.RadarColor = oldTeam.RadarColor;
		team.bSide = oldTeam.bSide;
		// only the player's team is kept (VRLoadOldSoldiers)
		team.bMenInSector = ( t == OUR_TEAM ) ? oldTeam.bMenInSector : 0;
		team.ubLastMercToRadio = VROldSoldierSlot( oldTeam.ubLastMercToRadio );
		team.bTeamActive = ( t == OUR_TEAM ) ? oldTeam.bTeamActive : FALSE;
		team.bAwareOfOpposition = oldTeam.bAwareOfOpposition;
		team.bHuman = oldTeam.bHuman;
	}

	// V:R's own groups moved from 31-37 to 131-137
	for ( UINT32 g = VR_OLD_CIV_GROUP_FIRST; g <= VR_OLD_CIV_GROUP_LAST; ++g )
	{
		gTacticalStatus.fCivGroupHostile[ VROldCivGroup( (UINT8)g ) ] = gTacticalStatus.fCivGroupHostile[ g ];
		gTacticalStatus.fCivGroupHostile[ g ] = CIV_GROUP_NEUTRAL;
	}

	LoadDataFromBuffer( &gWorldSectorX, *ppBuffer, sizeof( gWorldSectorX ), "WorldSectorX" );
	LoadDataFromBuffer( &gWorldSectorY, *ppBuffer, sizeof( gWorldSectorY ), "WorldSectorY" );
	LoadDataFromBuffer( &gbWorldSectorZ, *ppBuffer, sizeof( gbWorldSectorZ ), "WorldSectorZ" );
	gsVROldWorldSectorX = gWorldSectorX;
	gsVROldWorldSectorY = gWorldSectorY;
	gbVROldWorldSectorZ = gbWorldSectorZ;
	gbWorldSectorZ = -1;	// no sector is loaded; the loader clears the other two

	return( !gfBufferLoadFailed );
}

UINT8 VROldCivGroup( UINT8 ubOldGroup )
{
	return( VRCivGroupFromOldMap( ubOldGroup, 7.0f ) );
}

// What could not be translated while reading. LoadSavedGame calls it just before the load is over.

// The two paratrooper events are gone, the helicopter's two moved down by two; numbers inside
// events are translated per kind.
static void VRResolveOldEvents( void )
{
	DeleteAllStrategicEventsOfType( 80 );	// old EVENT_PARATROOPERS_FLIGHT; before the ids move
	DeleteAllStrategicEventsOfType( 81 );	// old EVENT_PARATROOPERS_ATTACK

	UINT32 uiHankClosesAt = 0;	// seconds

	for ( STRATEGICEVENT* pEvent = gpEventList; pEvent; pEvent = pEvent->next )
	{
		if ( pEvent->ubCallbackID == 82 )
			pEvent->ubCallbackID = EVENT_HELICOPTER_HOVER_FOR_A_MINUTE;
		else if ( pEvent->ubCallbackID == 83 )
			pEvent->ubCallbackID = EVENT_HELICOPTER_REFUEL_FOR_A_MINUTE;

		switch ( pEvent->ubCallbackID )
		{
			case EVENT_DELAYED_HIRING_OF_MERC:
			case EVENT_MERC_CONTRACT_OVER:
			case EVENT_ADDSOLDIER_TO_UPDATE_BOX:
			case EVENT_RPC_WHINE_ABOUT_PAY:
				pEvent->uiParam = VROldSoldierSlot( pEvent->uiParam ).i;
				break;

			case EVENT_AIM_RESET_MERC_ANNOYANCE:
			case EVENT_MERC_COMPLAIN_EQUIPMENT:
			case EVENT_REMOVE_ASSASSIN:
			case EVENT_MERC_MERC_WENT_UP_LEVEL_EMAIL_DELAY:
				pEvent->uiParam = VROldProfileNumber( pEvent->uiParam );
				break;

			case EVENT_KEITH_GOING_OUT_OF_BUSINESS:
				// Hank sat in Keith's slot; today he counts mornings himself (VRRoles.cpp)
				uiHankClosesAt = pEvent->uiTimeStamp;
				break;

			case EVENT_SET_BY_NPC_SYSTEM:
				if ( pEvent->uiParam < NPC_SYSTEM_EVENT_ACTION_PARAM_BONUS )
					pEvent->uiParam = VROldFactNumber( (UINT16)pEvent->uiParam );
				else
					pEvent->uiParam = NPC_SYSTEM_EVENT_ACTION_PARAM_BONUS + VROldNPCAction( (UINT16)( pEvent->uiParam - NPC_SYSTEM_EVENT_ACTION_PARAM_BONUS ) );
				break;

			case EVENT_MAKE_CIV_GROUP_HOSTILE_ON_NEXT_SECTOR_ENTRANCE:
				if ( pEvent->uiParam < NUM_CIV_GROUPS )
					pEvent->uiParam = VROldCivGroup( (UINT8)pEvent->uiParam );
				break;
		}
	}

	if ( uiHankClosesAt )
	{
		DeleteAllStrategicEventsOfType( EVENT_KEITH_GOING_OUT_OF_BUSINESS );
		const UINT32 uiNow = GetWorldTotalSeconds();
		const UINT32 uiDay = 24 * 60 * 60;
		INT32 iMornings = ( uiHankClosesAt > uiNow ) ? (INT32)( ( uiHankClosesAt - uiNow + uiDay - 1 ) / uiDay ) : 1;
		gMercProfiles[ VR_HANK ].bNPCData = (INT8)( iMornings < 1 ? 1 : iMornings > 6 ? 6 : iMornings );
	}
}

// Mercs of the save's sector stand on their old tile when it is next entered.
static void VRResolveOldPositions( void )
{
	for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = MercPtrs[ id ];
		if ( !pSoldier || !pSoldier->bActive )
			continue;
		if ( pSoldier->sSectorX != gsVROldWorldSectorX || pSoldier->sSectorY != gsVROldWorldSectorY || pSoldier->bSectorZ != gbVROldWorldSectorZ || pSoldier->flags.fBetweenSectors )
			continue;
		pSoldier->bInSector = FALSE;
		pSoldier->aiData.ubPendingAction = NO_PENDING_ACTION;
		if ( pSoldier->sGridNo > 0 )
		{
			pSoldier->ubStrategicInsertionCode = INSERTION_CODE_GRIDNO;
			pSoldier->usStrategicInsertionData = pSoldier->sGridNo;
		}
		else
			pSoldier->ubStrategicInsertionCode = INSERTION_CODE_CENTER;
	}
}

static void VREndOldTacticalState( void )
{
	gTacticalStatus.uiFlags &= ~INCOMBAT;
	gTacticalStatus.fEnemyInSector = FALSE;
	gTacticalStatus.ubCurrentTeam = OUR_TEAM;
	gTacticalStatus.ubAttackBusyCount = 0;
}

// Rebel Command caps town loyalty from 50 to 80 up; the next gain would pull an old campaign's town
// down to the cap. So a cap starts no lower than the loyalty already won.
static void VRKeepWonLoyalty( void )
{
	for ( INT32 iTown = FIRST_TOWN; iTown < NUM_TOWNS; ++iTown )
	{
		if ( !gfTownUsesLoyalty[ iTown ] || !gTownLoyalty[ iTown ].fStarted )
			continue;
		RebelCommand::RegionSaveInfo& region = RebelCommand::rebelCommandSaveInfo.regions[ iTown ];
		if ( region.ubMaxLoyalty < gTownLoyalty[ iTown ].ubRating )
			region.ubMaxLoyalty = gTownLoyalty[ iTown ].ubRating;
	}
}

// Logs once which old campaign settings the settings file now decides differently.
static void VRTellAboutOldSettings( void )
{
	std::wstring list;
	for ( UINT32 i = 0; i < 6; ++i )
	{
		const VROldSetting& setting = gVROldSettings[ i ];
		if ( setting.fOld == setting.fNow )
			continue;
		if ( !list.empty() )
			list += L", ";
		list += VRText( setting.text );
		list += L" ";
		list += VRText( setting.fOld ? VR_TEXT_SETTING_ON : VR_TEXT_SETTING_OFF );
	}
	if ( list.empty() )
		return;

	CHAR16 text[ 512 ];
	_snwprintf( text, 511, VRText( VR_TEXT_OLD_SETTINGS_DIFFER ), list.c_str() );
	text[ 511 ] = 0;
	MapScreenMessage( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, L"%s", text );
}

void VRResolveOldSave( void )
{
	VREndOldTacticalState();
	VRMoveOldQuestsAndFacts();
	VRResolveOldEmails();
	VRResolveOldEvents();
	VRResolveOldSquads();
	VRResolveOldPositions();
	VRKeepWonLoyalty();
	VRTellAboutOldSettings();
	UpdateAirspaceControl();	// the old save kept only who controls the air
}


void VRFixOldLaptopInfo( void )
{
	// the second byte was padding then
	LaptopSaveInfo.ubLastMercAvailableId = (ProfileID)( LaptopSaveInfo.ubLastMercAvailableId & 0xFF );

	// old padding: starts empty
	LaptopSaveInfo.dMilitiaVolunteerPool = 0;
	LaptopSaveInfo.dMilitiaGunPool = 0;
	LaptopSaveInfo.dMilitiaArmourPool = 0;
	LaptopSaveInfo.dMilitiaMiscPool = 0;
	LaptopSaveInfo.dIntelPool = 0;
	LaptopSaveInfo.usMapIntelFlags = 0;
	memset( LaptopSaveInfo.sIntelInfoForThisHour, 0, sizeof( LaptopSaveInfo.sIntelInfoForThisHour ) );
	LaptopSaveInfo.sRaidBloodcats = 0;
	LaptopSaveInfo.sRaidZombies = 0;
	LaptopSaveInfo.sRaidBandits = 0;
	memset( LaptopSaveInfo.bPadding, 0, sizeof( LaptopSaveInfo.bPadding ) );

	// personnel lists hold profile numbers
	for ( UINT32 i = 0; i < 256; ++i )
	{
		if ( LaptopSaveInfo.ubDeadCharactersList[ i ] >= 0 )
			LaptopSaveInfo.ubDeadCharactersList[ i ] = (INT16)VROldProfileNumber( LaptopSaveInfo.ubDeadCharactersList[ i ] );
		if ( LaptopSaveInfo.ubLeftCharactersList[ i ] >= 0 )
			LaptopSaveInfo.ubLeftCharactersList[ i ] = (INT16)VROldProfileNumber( LaptopSaveInfo.ubLeftCharactersList[ i ] );
		if ( LaptopSaveInfo.ubOtherCharactersList[ i ] >= 0 )
			LaptopSaveInfo.ubOtherCharactersList[ i ] = (INT16)VROldProfileNumber( LaptopSaveInfo.ubOtherCharactersList[ i ] );
	}
	if ( LaptopSaveInfo.sLastHiredMerc.iIdOfMerc >= 0 )
		LaptopSaveInfo.sLastHiredMerc.iIdOfMerc = VROldProfileNumber( LaptopSaveInfo.sLastHiredMerc.iIdOfMerc );
}

BOOLEAN VRLoadOldLifeInsurancePayouts( CHAR8** ppBuffer, LIFE_INSURANCE_PAYOUT* pPayouts, UINT32 uiCount )
{
	struct VROldLifeInsurancePayout		// 8 bytes: one-byte soldier and profile numbers
	{
		BOOLEAN	fActive;
		UINT8	ubSoldierID;
		UINT8	ubMercID;
		INT32	iPayOutPrice;
	};
	static_assert( sizeof( VROldLifeInsurancePayout ) == 8, "old life insurance payout" );

	for ( UINT32 i = 0; i < uiCount; ++i )
	{
		VROldLifeInsurancePayout old;
		if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( old ), "old LifeInsurancePayout" ) )
			return( FALSE );
		pPayouts[ i ].fActive = old.fActive;
		pPayouts[ i ].ubSoldierID = VROldSoldierSlot( old.ubSoldierID );
		pPayouts[ i ].ubMercID = VROldProfileNumber( old.ubMercID );
		pPayouts[ i ].iPayOutPrice = old.iPayOutPrice;
	}
	return( TRUE );
}
