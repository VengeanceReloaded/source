#include "VROldSaveTest.h"
#include "VROldSave.h"
#include "VRLoadNotes.h"
#include "VRSaveGame.h"
#include "VRGameOptions.h"
#include "SaveLoadGame.h"
#include "FileMan.h"
#include "Overhead.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Game Clock.h"
#include "laptopsave.h"
#include "email.h"
#include "Quests.h"
#include "Squads.h"
#include "Campaign Types.h"
#include "strategicmap.h"
#include "strategic.h"
#include "Map Information.h"
#include "mapscreen.h"
#include "World Items.h"
#include "Keys.h"

extern DOOR_STATUS* gpDoorStatus;	// Tactical/Keys.cpp
extern UINT8 gubNumDoorStatus;
#include "Strategic Movement.h"
#include "Queen Command.h"
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

// A save slot of the test steps: slot N is SaveGame<N + 7>.sav, as "saveslot" numbers it
// (1.13 numbers the quick save, the timed and the end-of-turn saves first).
static UINT8 VROldSaveSlotNumber( int iSlot )
{
	return( (UINT8)( iSlot + SAVE__END_TURN_NUM_2 ) );
}

static const char* VRRefusalName( VRSaveRefusal eRefusal )
{
	switch ( eRefusal )
	{
		case VR_SAVE_LOADABLE:					return( "loadable" );
		case VR_SAVE_REFUSED_OLD_VR_NOT_YET:	return( "refused: old V:R, not loadable yet" );
		case VR_SAVE_REFUSED_PLAIN_113:			return( "refused: not a V:R save" );
		case VR_SAVE_REFUSED_PORT_VERSION:		return( "refused: an unreleased port version" );
		case VR_SAVE_REFUSED_NEWER:				return( "refused: a newer V:R" );
	}
	return( "?" );
}

static void VROldSaveCopy( const std::string& file, int iSlot, VROldSaveLog Log )
{
	const std::string source = "oldsaves\\" + file;
	FILE* pSource = fopen( source.c_str(), "rb" );
	if ( !pSource )
	{
		Log( "OLDSAVE copy: FAULT, no file %s", source.c_str() );
		return;
	}
	std::vector<char> data;
	char buffer[ 65536 ];
	size_t uiRead;
	while ( ( uiRead = fread( buffer, 1, sizeof( buffer ), pSource ) ) > 0 )
		data.insert( data.end(), buffer, buffer + uiRead );
	fclose( pSource );

	CHAR8 zName[ 512 ];
	CreateSavedGameFileNameFromNumber( VROldSaveSlotNumber( iSlot ), zName );
	// FileOpen does not shorten a file that is there, whatever its flags say: the end of a longer one
	// would stay behind the copy (SaveGame deletes first as well)
	if ( FileExists( zName ) )
		FileDelete( zName );
	HWFILE hFile = FileOpen( zName, FILE_ACCESS_WRITE | FILE_CREATE_ALWAYS, FALSE );
	if ( !hFile )
	{
		Log( "OLDSAVE copy: FAULT, cannot write %s", zName );
		return;
	}
	UINT32 uiWritten = 0;
	const BOOLEAN fWritten = FileWrite( hFile, data.empty() ? NULL : &data[0], (UINT32)data.size(), &uiWritten ) && uiWritten == data.size();
	FileClose( hFile );
	Log( "OLDSAVE copy %s to slot %d (%s): %s, %u bytes", file.c_str(), iSlot, zName, fWritten ? "copied" : "FAULT, not written", (UINT32)data.size() );
}

// Rewrites the versions in the header of a slot's save, to see the refusals: 1.13's save version
// (bytes 0 to 3) and V:R's (byte 1321).
static void VROldSaveVersion( int iSlot, UINT32 ui113Version, UINT8 ubVRVersion, VROldSaveLog Log )
{
	CHAR8 zName[ 512 ];
	CreateSavedGameFileNameFromNumber( VROldSaveSlotNumber( iSlot ), zName );
	HWFILE hFile = FileOpen( zName, FILE_ACCESS_READ | FILE_OPEN_EXISTING, FALSE );
	if ( !hFile )
	{
		Log( "OLDSAVE version slot %d: FAULT, no save in %s", iSlot, zName );
		return;
	}
	std::vector<UINT8> data( FileGetSize( hFile ) );
	UINT32 uiRead = 0;
	const BOOLEAN fRead = data.size() > 1321 && FileRead( hFile, &data[0], (UINT32)data.size(), &uiRead ) && uiRead == data.size();
	FileClose( hFile );
	if ( !fRead )
	{
		Log( "OLDSAVE version slot %d: FAULT, cannot read it", iSlot );
		return;
	}
	memcpy( &data[0], &ui113Version, sizeof( ui113Version ) );
	data[ 1321 ] = ubVRVersion;
	hFile = FileOpen( zName, FILE_ACCESS_WRITE | FILE_CREATE_ALWAYS, FALSE );
	UINT32 uiWritten = 0;
	const BOOLEAN fWritten = hFile && FileWrite( hFile, &data[0], (UINT32)data.size(), &uiWritten ) && uiWritten == data.size();
	if ( hFile )
		FileClose( hFile );
	Log( "OLDSAVE version slot %d: 1.13 save version %u, V:R save version %u %s", iSlot, ui113Version, ubVRVersion, fWritten ? "written" : "FAULT, not written" );
}

static void VROldSaveHeader( int iSlot, VROldSaveLog Log )
{
	CHAR8 zName[ 512 ];
	CreateSavedGameFileNameFromNumber( VROldSaveSlotNumber( iSlot ), zName );
	HWFILE hFile = FileOpen( zName, FILE_ACCESS_READ | FILE_OPEN_EXISTING, FALSE );
	if ( !hFile )
	{
		Log( "OLDSAVE header slot %d: no save in %s", iSlot, zName );
		return;
	}
	SAVED_GAME_HEADER header;
	UINT32 uiRead = 0;
	const BOOLEAN fRead = FileRead( hFile, &header, sizeof( header ), &uiRead ) && uiRead == sizeof( header );
	FileClose( hFile );
	if ( !fRead )
	{
		Log( "OLDSAVE header slot %d: FAULT, the header cannot be read", iSlot );
		return;
	}

	const BOOLEAN fOld = VRIsOldVRSaveHeader( &header );
	VRReadOldSaveHeader( &header );	// as LoadSavedGameHeader and LoadSavedGame do

	char szDesc[ 129 ];
	for ( int i = 0; i < 128; ++i )
		szDesc[ i ] = ( header.sSavedGameDesc[ i ] < 128 ) ? (char)header.sSavedGameDesc[ i ] : '?';
	szDesc[ 128 ] = 0;

	Log( "OLDSAVE header slot %d: %s, 1.13 save version %u, V:R save version %u, \"%s\"", iSlot, fOld ? "old V:R" : "not old V:R",
		header.uiSavedGameVersion, header.ubVRSaveGameVersion, szDesc );
	Log( "  day %u %02u:%02u, sector x %d y %d z %d, %u mercs, balance %d, screen %u, sector loaded %d, load screen %u",
		header.uiDay, header.ubHour, header.ubMin, header.sSectorX, header.sSectorY, header.bSectorZ,
		header.ubNumOfMercsOnPlayersTeam, header.iCurrentBalance, header.uiCurrentScreen, header.fWorldLoaded, header.ubLoadScreenID );
	Log( "  options: difficulty %u, style %u, gun nut %d, iron man %d (level %u), Bobby Ray %u/%u, inventory %u, attachments %u, squad size %u, new traits %d",
		header.sInitialGameOptions.ubDifficultyLevel, header.sInitialGameOptions.ubGameStyle, header.sInitialGameOptions.fGunNut,
		header.sInitialGameOptions.fIronManMode, header.sInitialGameOptions.ubIronManMode, header.sInitialGameOptions.ubBobbyRayQuality,
		header.sInitialGameOptions.ubBobbyRayQuantity, header.sInitialGameOptions.ubInventorySystem, header.sInitialGameOptions.ubAttachmentSystem,
		header.sInitialGameOptions.ubSquadSize, header.sInitialGameOptions.fNewTraitSystem );
	Log( "  %s", VRRefusalName( VRWhyCannotLoad( header.uiSavedGameVersion, header.ubVRSaveGameVersion ) ) );
}

static VROldSaveLog gReportLog = NULL;
static void ReportBlock( const CHAR8* szBlock, INT32 iStart )
{
	gReportLog( "  %-24s %10d", szBlock, iStart );
}

extern BOOLEAN gfLoadPending;	// Strategic/mapscreen.cpp: 2 loads the selected sector at the next pass

static void VROldSaveEnter( INT16 sX, INT16 sY, INT8 bZ, VROldSaveLog Log )
{
	if ( guiCurrentScreen != MAP_SCREEN )
	{
		Log( "OLDSAVE enter: FAULT, not on the strategic map" );
		return;
	}
	ChangeSelectedMapSector( sX, sY, bZ );
	gfLoadPending = 2;
	Log( "OLDSAVE enter %d,%d,%d: the strategic map loads the sector", sX, sY, bZ );
}

static void VROldSaveReport( VROldSaveLog Log )
{
	Log( "OLDSAVE report: where the blocks of the last old save began (compare with tools/oldsave_reader.py; the" );
	Log( "  sector records follow the 13284 bytes of the strategic map, a vehicle its count and valid byte)" );
	gReportLog = Log;
	VRReportOldBlocks( ReportBlock );
	Log( "  the last load of any save: %s", VRDescribeLoad().c_str() );

	Log( "  day %u %02u:%02u, balance %d, screen %u, sector loaded %d,%d,%d (%s)", GetWorldDay(), GetWorldHour(), GetWorldMinutesInDay() % 60,
		LaptopSaveInfo.iCurrentBalance, guiCurrentScreen, gWorldSectorX, gWorldSectorY, gbWorldSectorZ, gfWorldLoaded ? "loaded" : "not loaded" );

	UINT32 uiMercs = 0;
	for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = MercPtrs[ id ];
		if ( !pSoldier || !pSoldier->bActive )
			continue;
		++uiMercs;
		UINT32 uiItems = 0;
		for ( unsigned int i = 0; i < pSoldier->inv.size(); ++i )
		{
			if ( pSoldier->inv[ i ].usItem )
				++uiItems;
		}
		char szNick[ 11 ];
		for ( int i = 0; i < 10; ++i )
			szNick[ i ] = ( pSoldier->name[ i ] < 128 ) ? (char)pSoldier->name[ i ] : '?';
		szNick[ 10 ] = 0;
		Log( "  slot %u: %s, profile %u, life %d/%d, assignment %d, sector %d,%d,%d%s, insertion %u to %d, squad %d, items %u, contract end %d, civ group %u",
			(UINT32)id.i, szNick, pSoldier->ubProfile, pSoldier->stats.bLife, pSoldier->stats.bLifeMax, pSoldier->bAssignment,
			pSoldier->sSectorX, pSoldier->sSectorY, pSoldier->bSectorZ, pSoldier->flags.fBetweenSectors ? " (travelling)" : "",
			pSoldier->ubStrategicInsertionCode, pSoldier->usStrategicInsertionData, SquadCharacterIsIn( pSoldier ), uiItems, pSoldier->iEndofContractTime, pSoldier->ubCivilianGroup );
		if ( pSoldier->ubProfile < NUM_PROFILES && pSoldier->ubProfile != NO_PROFILE )
		{
			const MERCPROFILESTRUCT& profile = gMercProfiles[ pSoldier->ubProfile ];
			char szName[ 31 ];
			for ( int i = 0; i < 30; ++i )
				szName[ i ] = ( profile.zName[ i ] < 128 ) ? (char)profile.zName[ i ] : '?';
			szName[ 30 ] = 0;
			// the soldier has the name of the old game, the profile that of today's number
			if ( wcsncmp( pSoldier->name, profile.zNickname, 10 ) )
			{
				char szProfileNick[ 11 ];
				for ( int i = 0; i < 10; ++i )
					szProfileNick[ i ] = ( profile.zNickname[ i ] < 128 ) ? (char)profile.zNickname[ i ] : '?';
				szProfileNick[ 10 ] = 0;
				Log( "    FAULT? the soldier %s has the profile of \"%s\"", szNick, szProfileNick );
			}
			Log( "    profile \"%s\", type %u, face %u, voice %u, background %u, pay %d a day %u a week, traits %u %u %u %u, animation %u",
				szName, profile.Type, profile.ubFaceIndex, profile.usVoiceIndex, profile.usBackground, profile.sSalary, profile.uiWeeklySalary,
				pSoldier->stats.ubSkillTraits[ 0 ], pSoldier->stats.ubSkillTraits[ 1 ], pSoldier->stats.ubSkillTraits[ 2 ], pSoldier->stats.ubSkillTraits[ 3 ],
				pSoldier->usAnimState );
		}
	}
	Log( "  %u of the player's team", uiMercs );
	if ( gfWorldLoaded )
	{
		for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++id )
		{
			SOLDIERTYPE* pSoldier = MercPtrs[ id ];
			if ( pSoldier && pSoldier->bActive && pSoldier->bInSector )
				Log( "  in the sector: slot %u profile %u stands on tile %d (it was to stand on %d), level %d", (UINT32)id.i, pSoldier->ubProfile,
					pSoldier->sGridNo, pSoldier->usStrategicInsertionData, pSoldier->pathing.bLevel );
		}
		UINT32 uiItems = 0;
		for ( UINT32 i = 0; i < guiNumWorldItems; ++i )
		{
			if ( gWorldItems[ i ].fExists )
				++uiItems;
		}
		UINT32 uiDoors = 0, uiOpen = 0;
		for ( UINT8 ub = 0; ub < gubNumDoorStatus; ++ub )
		{
			++uiDoors;
			if ( gpDoorStatus[ ub ].ubFlags & DOOR_OPEN )
				++uiOpen;
		}
		Log( "  the sector: %u items on the ground, %u doors with a state (%u open)", uiItems, uiDoors, uiOpen );
	}

	std::string quests, facts;
	char buf[ 32 ];
	for ( UINT32 q = 0; q < MAX_QUESTS; ++q )
	{
		if ( gubQuest[ q ] != QUESTNOTSTARTED )
		{
			sprintf( buf, " %u=%u", q, gubQuest[ q ] );
			quests += buf;
		}
	}
	UINT32 uiFacts = 0;
	for ( UINT32 f = 0; f < NUM_FACTS; ++f )
	{
		if ( gubFact[ f ] )
		{
			++uiFacts;
			sprintf( buf, " %u=%u", f, gubFact[ f ] );
			facts += buf;
		}
	}
	Log( "  quests:%s", quests.c_str() );
	Log( "  %u facts:%s", uiFacts, facts.c_str() );

	UINT32 uiEmails = 0;
	if ( pEmailList )
	{
		for ( EmailPtr pEmail = pEmailList->Next; pEmail; pEmail = pEmail->Next )
			++uiEmails;
	}
	Log( "  %u emails", uiEmails );

	UINT32 uiPlayer = 0, uiEnemy = 0, uiOther = 0, uiTroops = 0;
	for ( GROUP* pGroup = gpGroupList; pGroup; pGroup = pGroup->next )
	{
		if ( pGroup->usGroupTeam == OUR_TEAM )
			++uiPlayer;
		else if ( pGroup->usGroupTeam == ENEMY_TEAM )
		{
			++uiEnemy;
			if ( pGroup->pEnemyGroup )
				uiTroops += pGroup->pEnemyGroup->ubNumTroops + pGroup->pEnemyGroup->ubNumElites + pGroup->pEnemyGroup->ubNumAdmins;
		}
		else
			++uiOther;
	}
	Log( "  travel groups: %u of the player, %u of the enemy (%u men), %u others", uiPlayer, uiEnemy, uiTroops, uiOther );

	UINT32 uiGreen = 0, uiRegular = 0, uiElite = 0, uiEnemies = 0, uiPlayerSectors = 0;
	for ( UINT32 i = 0; i < 256; ++i )
	{
		const SECTORINFO& sector = SectorInfo[ i ];
		uiGreen += sector.ubNumberOfCivsAtLevel[ GREEN_MILITIA ];
		uiRegular += sector.ubNumberOfCivsAtLevel[ REGULAR_MILITIA ];
		uiElite += sector.ubNumberOfCivsAtLevel[ ELITE_MILITIA ];
		uiEnemies += sector.ubNumTroops + sector.ubNumElites + sector.ubNumAdmins;
	}
	for ( UINT32 i = 0; i < MAP_WORLD_X * MAP_WORLD_Y; ++i )
	{
		if ( !StrategicMap[ i ].fEnemyControlled )
			++uiPlayerSectors;
	}
	UINT32 uiUnderground = 0;
	for ( UNDERGROUND_SECTORINFO* pNode = gpUndergroundSectorInfoHead; pNode; pNode = pNode->next )
		++uiUnderground;
	Log( "  militia %u green, %u regular, %u elite; %u enemies stationed; %u map squares not the enemy's; %u underground sectors",
		uiGreen, uiRegular, uiElite, uiEnemies, uiPlayerSectors, uiUnderground );
	Log( "  options: Die Hard %d, I.M.P. limit %u, difficulty %u, inventory %u, attachments %u", gVRGameOptions.fDieHardMode, gVRGameOptions.ubMaxIMPCharacters,
		gGameOptions.ubDifficultyLevel, gGameOptions.ubInventorySystem, gGameOptions.ubAttachmentSystem );
}

void VROldSaveTest( const char* szLine, VROldSaveLog Log )
{
	std::istringstream in( szLine ? szLine : "" );
	std::vector<std::string> words;
	std::string word;
	while ( in >> word )
		words.push_back( word );

	if ( words.size() == 3 && words[0] == "copy" )
	{
		const int iSlot = atoi( words[2].c_str() );
		if ( iSlot >= 1 && iSlot <= 18 )
		{
			VROldSaveCopy( words[1], iSlot, Log );
			return;
		}
	}
	else if ( words.size() == 2 && words[0] == "header" )
	{
		const int iSlot = atoi( words[1].c_str() );
		if ( iSlot >= 1 && iSlot <= 18 )
		{
			VROldSaveHeader( iSlot, Log );
			return;
		}
	}
	else if ( words.size() == 4 && words[0] == "version" )
	{
		const int iSlot = atoi( words[1].c_str() );
		if ( iSlot >= 1 && iSlot <= 18 )
		{
			VROldSaveVersion( iSlot, (UINT32)atoi( words[2].c_str() ), (UINT8)atoi( words[3].c_str() ), Log );
			return;
		}
	}
	else if ( words.size() == 4 && words[0] == "enter" )
	{
		VROldSaveEnter( (INT16)atoi( words[1].c_str() ), (INT16)atoi( words[2].c_str() ), (INT8)atoi( words[3].c_str() ), Log );
		return;
	}
	else if ( words.size() == 1 && words[0] == "report" )
	{
		VROldSaveReport( Log );
		return;
	}
	Log( "OLDSAVE: FAULT, not understood: %s", szLine ? szLine : "" );
}
