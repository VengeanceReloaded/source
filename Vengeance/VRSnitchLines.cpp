#include "types.h"
#include "VRSnitchLines.h"
#include "soundman.h"
#include "FileMan.h"
#include "Encrypted File.h"
#include "Soldier Profile.h"
#include "Timer Control.h"
#include "random.h"
#include "GAP.H"
#include "Sound Control.h"
#include "Dialogue Control.h"
#include "Overhead.h"
#include "Soldier Control.h"
#include "GameSettings.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <string>

#define VR_SNITCH_NO_END	0xFFFFFFFF		// no time noted: the part's end is known only when it stops playing

static UINT32 guiSnitchPartEnd = VR_SNITCH_NO_END;
static VRSnitchLog gpSnitchLog = NULL;

// ---- file names

static void LineSoundBase( UINT32 usVoiceSet, UINT16 usQuoteNum, UINT8 ubVariant, CHAR8* zBase )
{
	if ( ubVariant == 0 )
		sprintf( zBase, "SPEECH\\SNITCH\\%03d_%03d", usVoiceSet, usQuoteNum );
	else
		sprintf( zBase, "SPEECH\\SNITCH\\%03d_%03d_%d", usVoiceSet, usQuoteNum, ubVariant + 1 );
}

// TRUE if the recording exists; zFile gets the name with the ending 1.13 finds (mp3, ogg or wav).
static BOOLEAN LineSoundExists( UINT32 usVoiceSet, UINT16 usQuoteNum, UINT8 ubVariant, CHAR8* zFile )
{
	CHAR8 zBase[ 164 ];
	LineSoundBase( usVoiceSet, usQuoteNum, ubVariant, zBase );
	return( SoundFileExists( zBase, zFile ) );
}

static void TextFileName( UINT32 usVoiceSet, CHAR8* zFile )
{
	sprintf( zFile, "MERCEDT\\SNITCH\\%03d.EDT", usVoiceSet );
}

// How many records of iDataSize bytes the file holds; 0 if it cannot be opened.
static UINT32 RecordsInFile( const CHAR8* zFile, UINT32 iDataSize )
{
	if ( iDataSize == 0 || !FileExists( (STR)zFile ) )
		return( 0 );

	HWFILE hFile = FileOpen( (STR)zFile, FILE_ACCESS_READ, FALSE );
	if ( !hFile )
		return( 0 );

	const UINT32 uiSize = FileGetSize( hFile );
	FileClose( hFile );
	return( uiSize / iDataSize );
}

// Reads one record. Only records inside the file are asked for: 1.13's file code throws on a
// seek past the end, where the old code's read simply failed.
static BOOLEAN ReadRecord( const CHAR8* zFile, UINT32 uiRecord, UINT32 uiRecords, UINT32 iDataSize, STR16 zText )
{
	if ( uiRecord >= uiRecords )
		return( FALSE );
	return( LoadEncryptedDataFromFile( (STR)zFile, zText, uiRecord * iDataSize, iDataSize ) );
}

// The variants of a line: from the first up to the first that has no text (the old count).
// pfPickable[i]: the variant can be picked, i.e. it has a recording or the line itself has none.
static UINT8 CountVariants( UINT32 usVoiceSet, UINT16 usQuoteNum, UINT32 iDataSize, BOOLEAN* pfHasText, BOOLEAN* pfHasSound, BOOLEAN* pfPickable )
{
	CHAR8 zTextFile[ 164 ];
	CHAR8 zSound[ 164 ];
	CHAR16 zText[ 512 ];	// a record is 480 bytes, 240 characters
	UINT8 ubVariants = 0;

	TextFileName( usVoiceSet, zTextFile );
	const UINT32 uiRecords = RecordsInFile( zTextFile, iDataSize );
	BOOLEAN fCounting = TRUE;

	for ( UINT8 i = 0; i < VR_SNITCH_LINE_VARIANTS; ++i )
	{
		zText[ 0 ] = 0;
		pfHasText[ i ] = ( iDataSize <= sizeof( zText ) ) &&
						 ReadRecord( zTextFile, usQuoteNum + i * VR_SNITCH_LINE_TYPES, uiRecords, iDataSize, zText ) && zText[ 0 ] != 0;
		pfHasSound[ i ] = LineSoundExists( usVoiceSet, usQuoteNum, i, zSound );

		if ( fCounting && pfHasText[ i ] )
			ubVariants = i + 1;
		else
			fCounting = FALSE;
	}

	for ( UINT8 i = 0; i < VR_SNITCH_LINE_VARIANTS; ++i )
		pfPickable[ i ] = ( i < ubVariants ) && ( i == 0 || pfHasSound[ i ] || !pfHasSound[ 0 ] );

	return( ubVariants );
}

static UINT8 PickVariant( UINT32 usVoiceSet, UINT16 usQuoteNum, UINT32 iDataSize, UINT8* pubVariants )
{
	BOOLEAN afHasText[ VR_SNITCH_LINE_VARIANTS ], afHasSound[ VR_SNITCH_LINE_VARIANTS ], afPickable[ VR_SNITCH_LINE_VARIANTS ];
	UINT8 aubPickable[ VR_SNITCH_LINE_VARIANTS ];
	UINT8 ubPickable = 0;

	*pubVariants = CountVariants( usVoiceSet, usQuoteNum, iDataSize, afHasText, afHasSound, afPickable );

	for ( UINT8 i = 0; i < VR_SNITCH_LINE_VARIANTS; ++i )
		if ( afPickable[ i ] )
			aubPickable[ ubPickable++ ] = i;

	if ( ubPickable == 0 )
		return( 0 );
	return( aubPickable[ Random( ubPickable ) ] );
}

UINT8 VRSnitchLoadLine( UINT32 usVoiceSet, UINT16 usQuoteNum, UINT32 iDataSize, STR16 zDialogueText )
{
	CHAR8 zTextFile[ 164 ];
	UINT8 ubVariants = 0;
	const UINT8 ubVariant = PickVariant( usVoiceSet, usQuoteNum, iDataSize, &ubVariants );

	TextFileName( usVoiceSet, zTextFile );
	zDialogueText[ 0 ] = 0;
	LoadEncryptedDataFromFile( zTextFile, zDialogueText, ( usQuoteNum + ubVariant * VR_SNITCH_LINE_TYPES ) * iDataSize, iDataSize );

	if ( gpSnitchLog )
		gpSnitchLog( "SNITCH line: voice %03d line %d, variant %d picked of %d", usVoiceSet, (INT32)usQuoteNum, ubVariant + 1, ubVariants );

	return( ubVariant );
}

void VRSnitchLineSoundFile( UINT32 usVoiceSet, UINT16 usQuoteNum, UINT8 ubVariant, CHAR8* zFile )
{
	if ( ubVariant == 0 || !LineSoundExists( usVoiceSet, usQuoteNum, ubVariant, zFile ) )
		LineSoundExists( usVoiceSet, usQuoteNum, 0, zFile );

	if ( gpSnitchLog )
		gpSnitchLog( "SNITCH line recording: %s (%s)", zFile, FileExists( zFile ) ? "exists" : "missing" );
}

void VRSnitchSecondNameSoundFile( UINT32 usVoiceSet, UINT16 usTargetProfile, CHAR8* zFile )
{
	CHAR8 zBase[ 164 ];
	sprintf( zBase, "SPEECH\\SNITCH\\NAMES_ALT\\%03d_%03d", usVoiceSet, usTargetProfile );
	if ( !SoundFileExists( zBase, zFile ) )
	{
		sprintf( zBase, "SPEECH\\SNITCH\\NAMES\\%03d_%03d", usVoiceSet, usTargetProfile );
		SoundFileExists( zBase, zFile );
	}

	if ( gpSnitchLog )
		gpSnitchLog( "SNITCH second name: %s (%s)", zFile, FileExists( zFile ) ? "exists" : "missing" );
}

// ---- the parts of a report

UINT32 VRPlaySnitchPart( CHAR8* zSoundFile, SOUNDPARMS* pParms, UINT8 ubPart, UINT8 ubParts )
{
	// The old code played a part from the sound cache (SoundPlay), not as a stream from the
	// file as 1.13 does; a file the cache refuses is still played as a stream.
	UINT32 uiSoundID = SoundPlay( zSoundFile, pParms );
	if ( uiSoundID == SOUND_ERROR )
		uiSoundID = SoundPlayStreamedFile( zSoundFile, pParms );

	const UINT32 uiLength = ( uiSoundID != SOUND_ERROR ) ? SoundGetLengthMs( uiSoundID ) : 0;
	const BOOLEAN fLast = ( ubPart + 1 >= ubParts );
	const UINT32 uiOverlap = fLast ? 0 : VR_SNITCH_PARTS_OVERLAP_MS;

	// Without a length (none known, or shorter than the overlap) the part ends when it stops playing, as in 1.13.
	if ( uiLength > uiOverlap )
		guiSnitchPartEnd = GetJA2Clock() + uiLength - uiOverlap;
	else
		guiSnitchPartEnd = VR_SNITCH_NO_END;

	if ( gpSnitchLog )
		gpSnitchLog( "SNITCH part %d of %d: %s at %u ms, length %u ms, next due at %u ms%s",
					 ubPart + 1, ubParts, zSoundFile, GetJA2Clock(), uiLength,
					 ( guiSnitchPartEnd == VR_SNITCH_NO_END ) ? 0 : guiSnitchPartEnd,
					 ( uiSoundID == SOUND_ERROR ) ? " (not played)" : "" );

	return( uiSoundID );
}

// The old PlayJA2NextGapSample: 1.13's PlayJA2GapSample with the parameters HandleTalkingAutoFace gives it.
UINT32 VRPlaySnitchNextPart( CHAR8* zSoundFile, AudioGapList* pGapList )
{
	SOUNDPARMS spParms;
	memset( &spParms, 0xff, sizeof( SOUNDPARMS ) );
	spParms.uiSpeed = RATE_11025;
	spParms.uiVolume = (UINT32)( ( HIGHVOLUME / (FLOAT)HIGHVOLUME ) * GetSpeechVolume() );
	spParms.uiLoop = 1;
	spParms.uiPan = MIDDLEPAN;
	spParms.uiPriority = GROUP_PLAYER;

	if ( pGapList != NULL )
		AudioGapListInit( zSoundFile, pGapList );

	return( VRPlaySnitchPart( zSoundFile, &spParms, subsequentsounds.ubSndCounter, subsequentsounds.ubMaxSndCounter ) );
}

BOOLEAN VRSnitchPartTimeIsUp( void )
{
	return( guiSnitchPartEnd != VR_SNITCH_NO_END && GetJA2Clock() > guiSnitchPartEnd );
}

// ---- tests

void VRSnitchSetLog( VRSnitchLog Log )
{
	gpSnitchLog = Log;
}

#define VR_SNITCH_TEST_RECORD	480		// DIALOGUESIZE in Tactical/Dialogue Control.cpp

static void WriteTable( VRSnitchLog Log )
{
	// every voice set a profile uses, once
	BOOLEAN afSeen[ 1000 ];
	memset( afSeen, 0, sizeof( afSeen ) );
	INT32 iVoices = 0, iFallbacks = 0, iUnused = 0;

	for ( UINT32 uiProfile = 0; uiProfile < NUM_PROFILES; ++uiProfile )
	{
		const UINT32 usVoiceSet = gMercProfiles[ uiProfile ].usVoiceIndex;
		if ( usVoiceSet >= 1000 || afSeen[ usVoiceSet ] )
			continue;
		afSeen[ usVoiceSet ] = TRUE;

		CHAR8 zTextFile[ 164 ];
		TextFileName( usVoiceSet, zTextFile );
		if ( !FileExists( zTextFile ) )
			continue;

		++iVoices;
		Log( "SNITCH voice %03d (profile %u %S): %s, %u records", usVoiceSet, uiProfile, gMercProfiles[ uiProfile ].zNickname,
			 zTextFile, RecordsInFile( zTextFile, VR_SNITCH_TEST_RECORD ) );

		for ( UINT16 usLine = 0; usLine < VR_SNITCH_LINE_TYPES; ++usLine )
		{
			BOOLEAN afHasText[ VR_SNITCH_LINE_VARIANTS ], afHasSound[ VR_SNITCH_LINE_VARIANTS ], afPickable[ VR_SNITCH_LINE_VARIANTS ];
			const UINT8 ubVariants = CountVariants( usVoiceSet, usLine, VR_SNITCH_TEST_RECORD, afHasText, afHasSound, afPickable );

			std::string row;
			BOOLEAN fAny = FALSE;
			for ( UINT8 i = 0; i < VR_SNITCH_LINE_VARIANTS; ++i )
			{
				if ( !afHasText[ i ] && !afHasSound[ i ] )
					continue;
				fAny = TRUE;
				char szCell[ 64 ];
				const char* pNote = "";
				if ( i < ubVariants && !afPickable[ i ] )
				{
					pNote = "(text without recording: not picked)";
					++iFallbacks;
				}
				else if ( i >= ubVariants && afHasText[ i ] )
				{
					pNote = "(text after a gap: never reached)";
					++iUnused;
				}
				else if ( !afHasText[ i ] && afHasSound[ i ] && i > 0 )
				{
					pNote = "(recording without text: unused)";
					++iUnused;
				}
				sprintf( szCell, " %d:%s%s%s", i + 1, afHasText[ i ] ? "T" : "-", afHasSound[ i ] ? "R" : "-", pNote );
				row += szCell;
			}
			if ( fAny )
				Log( "SNITCH   line %d: %d variant(s) counted, %d pickable |%s", (INT32)usLine, ubVariants,
					 (INT32)( afPickable[0] + afPickable[1] + afPickable[2] + afPickable[3] + afPickable[4] +
							  afPickable[5] + afPickable[6] + afPickable[7] + afPickable[8] + afPickable[9] ),
					 row.c_str() );
		}
	}
	Log( "SNITCH table: %d voice sets with a snitch text file, %d variants not picked for want of a recording, %d texts or recordings unused",
		 iVoices, iFallbacks, iUnused );
}

void VRSnitchTest( const char* szArgs, VRSnitchLog Log )
{
	VRSnitchSetLog( Log );

	char szWhat[ 32 ] = "";
	UINT32 a = 0, b = 0, c = 0, d = 0, e = NO_PROFILE;
	const int iRead = sscanf( szArgs ? szArgs : "", "%31s %u %u %u %u %u", szWhat, &a, &b, &c, &d, &e );

	if ( _stricmp( szWhat, "pick" ) == 0 && iRead >= 4 )
	{
		const UINT32 uiVoice = a, uiTimes = c;
		const UINT16 usLine = (UINT16)b;
		UINT32 auiCount[ VR_SNITCH_LINE_VARIANTS ];
		memset( auiCount, 0, sizeof( auiCount ) );
		UINT8 ubVariants = 0;
		for ( UINT32 i = 0; i < uiTimes; ++i )
			++auiCount[ PickVariant( uiVoice, usLine, VR_SNITCH_TEST_RECORD, &ubVariants ) ];

		std::string row;
		for ( UINT8 i = 0; i < VR_SNITCH_LINE_VARIANTS; ++i )
		{
			if ( auiCount[ i ] == 0 && i >= ubVariants )
				continue;
			char szCell[ 32 ];
			sprintf( szCell, " %d:%u", i + 1, auiCount[ i ] );
			row += szCell;
		}
		Log( "SNITCH pick: voice %03u line %d, %u times, %d variant(s) counted; picked |%s", uiVoice, (INT32)usLine, uiTimes, ubVariants, row.c_str() );
		return;
	}

	if ( _stricmp( szWhat, "say" ) == 0 && iRead >= 5 )
	{
		SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)a, FALSE );
		if ( !pSoldier || a >= NUM_PROFILES )
		{
			Log( "SNITCH say: profile %u is not on the team", a );
			return;
		}
		gMercProfiles[ a ].usVoiceIndex = b;
		const BOOLEAN fQueued = SnitchTacticalCharacterDialogue( pSoldier, (UINT16)c, (UINT8)c, (ProfileID)d, (ProfileID)e );
		Log( "SNITCH say: %S speaks with voice %03u line %u about %u and %u at %u ms: %s (speech option %d, subtitles %d)",
			 gMercProfiles[ a ].zNickname, b, c, d, e, GetJA2Clock(), fQueued ? "queued" : "refused",
			 (INT32)gGameSettings.fOptions[ TOPTION_SPEECH ], (INT32)gGameSettings.fOptions[ TOPTION_SUBTITLES ] );
		return;
	}

	WriteTable( Log );
}
