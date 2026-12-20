#include "VROldSaveTest.h"
#include "VROldSave.h"
#include "VRSaveGame.h"
#include "SaveLoadGame.h"
#include "FileMan.h"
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
	Log( "OLDSAVE: FAULT, not understood: %s", szLine ? szLine : "" );
}
