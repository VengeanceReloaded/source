#include "VRCivVoices.h"
#include "VRCivGroups.h"
#include "VRForemen.h"
#include "Civ Quotes.h"
#include "strategicmap.h"
#include "Soldier Control.h"
#include "Animation Data.h"
#include "Overhead.h"
#include "FileMan.h"
#include "random.h"
#include "GameSettings.h"
#include "opplist.h"
#include "message.h"
#include "Font Control.h"
#include "Text.h"
#include "INIReader.h"
#include "Sound Control.h"
#include "Timer Control.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <map>
#include <string>

// ---------------------------------------------------------------------------------------
// Battle sounds

// V:R's sets, by the number in the file names
enum
{
	SOUNDSET_CIA_OPERATIVES_A	= 101,
	SOUNDSET_COCKEYE_THUGS		= 102,
	SOUNDSET_HICKS_MEN			= 103,
	SOUNDSET_HICKS_WOMEN		= 104,
	SOUNDSET_KINGPIN			= 105,
	SOUNDSET_MILITIA_MEN		= 106,
	SOUNDSET_MILITIA_WOMEN		= 107,
	SOUNDSET_TRACONA_OPERATIVES	= 108,
	SOUNDSET_TRACONIAN_ARMY		= 109,
	SOUNDSET_WARDEN_MEN			= 110,
	SOUNDSET_WARDEN_WOMEN		= 111,
	SOUNDSET_CIA_OPERATIVES_B	= 112,

	SOUNDSET_NONE				= -1,	// V:R has no recording: 1.13's set stays
};

enum VoiceSex { VOICE_NONE, VOICE_MAN, VOICE_WOMAN };

// Whose voice a body has. The women are the bodies 1.13 gives its women's sets to.
// Children, animals, machines and vehicles have none of V:R's.
static VoiceSex VoiceOf( UINT8 ubBodyType )
{
	switch ( ubBodyType )
	{
		case REGMALE:
		case BIGMALE:
		case STOCKYMALE:
		case FATCIV:
		case MANCIV:
		case CRIPPLECIV:
			return( VOICE_MAN );

		case REGFEMALE:
		case MINICIV:
		case DRESSCIV:
			return( VOICE_WOMAN );
	}
	return( VOICE_NONE );
}

// The battle sounds of each personality and rank, so that a soldier who taunts in one of the new voices also grunts
// and dies in a voice like it (Andrzej, 6 Dec 2026, by ear on the page "Battle Sounds For The New Voices": "Can we
// first check if the battle sounds can be assigned to specific new voice sets"; every set he heard is one
// performer; then "The best would be for a single personality to always the same battle set", the Hotshots split by
// rank "because one is suppose to be foreign", bad1 and bad2 "fit for very malicious people, 2 is slightly higher
// pitched", bad106 "is moderate, fits any but brutes", and "maybe we could use bad2 for militia Confident"). One set
// per voice, the same for every soldier of that personality, rank and sex, whether his taunts use the new voice or
// V:R's recordings; no set is shared by the army's men and the militia's.
static const struct { const CHAR8* szVoice; UINT8 ubSet; } gVoiceBattleSounds[] =
{
	{ "Army\\Male\\Regular\\Professional",		101 },
	{ "Army\\Male\\Regular\\Smartmouth",		109 },
	{ "Army\\Male\\Regular\\Brute",				103 },
	{ "Army\\Male\\Regular\\Hotshot",			106 },
	{ "Army\\Male\\Elite\\Professional",		110 },
	{ "Army\\Male\\Elite\\Smartmouth",			109 },
	{ "Army\\Male\\Elite\\Brute",				103 },
	{ "Army\\Male\\Elite\\Hotshot",				112 },
	{ "Army\\Female\\Elite\\Professional",		7 },
	{ "Army\\Female\\Elite\\Smartmouth",		8 },
	{ "Army\\Female\\Elite\\Brute",				111 },
	{ "Army\\Female\\Elite\\Hotshot",			107 },
	{ "Militia\\Male\\Green\\OverTheirHead",	3 },
	{ "Militia\\Male\\Green\\Vengeful",			108 },
	{ "Militia\\Male\\Regular\\Confident",		2 },
	{ "Militia\\Male\\Regular\\Vengeful",		0 },
	{ "Militia\\Male\\Elite\\Confident",		2 },
	{ "Militia\\Male\\Elite\\Heroic",			105 },
	{ "Militia\\Male\\Elite\\Vengeful",			1 },
	{ "Militia\\Female\\Green\\OverTheirHead",	6 },
	{ "Militia\\Female\\Green\\Vengeful",		7 },
	{ "Militia\\Female\\Regular\\Confident",	8 },
	{ "Militia\\Female\\Regular\\Vengeful",		7 },
	{ "Militia\\Female\\Elite\\Confident",		111 },
	{ "Militia\\Female\\Elite\\Heroic",			111 },
	{ "Militia\\Female\\Elite\\Vengeful",		7 },
};

static BOOLEAN ArmyVoiceFolder( SOLDIERTYPE* pSoldier, CHAR8* szFolder );
static BOOLEAN MilitiaVoiceFolder( SOLDIERTYPE* pSoldier, CHAR8* szFolder );

// The set of the soldier's personality, rank and sex, or -1 if he has no personality or it has no set
static INT32 VoiceBattleSoundSet( SOLDIERTYPE* pSoldier )
{
	CHAR8 szFolder[ 200 ];
	if ( !ArmyVoiceFolder( pSoldier, szFolder ) && !MilitiaVoiceFolder( pSoldier, szFolder ) )
		return( -1 );
	for ( size_t i = 0; i < sizeof( gVoiceBattleSounds ) / sizeof( gVoiceBattleSounds[ 0 ] ); ++i )
	{
		CHAR8 szWanted[ 200 ];
		sprintf( szWanted, "Voice\\Written\\%s\\", gVoiceBattleSounds[ i ].szVoice );
		if ( _stricmp( szWanted, szFolder ) == 0 )
			return( gVoiceBattleSounds[ i ].ubSet );
	}
	return( -1 );
}

void VRChooseBattleSoundSet( SOLDIERTYPE* pSoldier )
{
	// a character with a profile has his own voice
	if ( pSoldier->ubProfile != NO_PROFILE )
		return;

	const VoiceSex sex = VoiceOf( pSoldier->ubBodyType );
	if ( sex == VOICE_NONE )
		return;

	// a soldier of the army or the militia grunts and dies in the voice of his personality
	const INT32 iVoiceSet = VoiceBattleSoundSet( pSoldier );
	if ( iVoiceSet >= 0 )
	{
		pSoldier->ubBattleSoundID = (UINT8)iVoiceSet;
		return;
	}

	INT32 iMen = SOUNDSET_NONE;
	INT32 iWomen = SOUNDSET_NONE;

	if ( pSoldier->bTeam == MILITIA_TEAM )
	{
		iMen = SOUNDSET_MILITIA_MEN;
		iWomen = SOUNDSET_MILITIA_WOMEN;
	}
	else
	{
		switch ( pSoldier->ubCivilianGroup )
		{
			case VR_CIA_OPERATIVES_GROUP:
				iMen = Random( 2 ) ? SOUNDSET_CIA_OPERATIVES_B : SOUNDSET_CIA_OPERATIVES_A;
				break;
			case VR_COCKEYE_THUGS_GROUP:
				iMen = SOUNDSET_COCKEYE_THUGS;
				break;
			case HICKS_CIV_GROUP:
				iMen = SOUNDSET_HICKS_MEN;
				iWomen = SOUNDSET_HICKS_WOMEN;
				break;
			case KINGPIN_CIV_GROUP:
			case VR_KINGPIN_FORT_GROUP:
				iMen = SOUNDSET_KINGPIN;
				break;
			case VR_TRACONA_OPERATIVES_GROUP:
				iMen = SOUNDSET_TRACONA_OPERATIVES;
				break;
			case VR_TRACONIAN_ARMY_GROUP:
				iMen = SOUNDSET_TRACONIAN_ARMY;
				break;
			case WARDEN_CIV_GROUP:
				iMen = SOUNDSET_WARDEN_MEN;
				iWomen = SOUNDSET_WARDEN_WOMEN;
				break;
		}

		// A group with men's recordings only: its women borrow those of the prison's
		// women guards (Andrzej, 5 Dec 2026). The old executable gave them the men's.
		if ( iMen != SOUNDSET_NONE && iWomen == SOUNDSET_NONE )
			iWomen = SOUNDSET_WARDEN_WOMEN;
	}

	const INT32 iSet = ( sex == VOICE_WOMAN ) ? iWomen : iMen;
	if ( iSet != SOUNDSET_NONE )
	{
		pSoldier->ubBattleSoundID = (UINT8)iSet;
		return;
	}

	// 1.13's own choice, among the sets that are recorded: it gives men bad0-bad5 and women bad6-bad11, but
	// bad9-bad11 do not exist (a woman of those was silent when hit or dying) and bad3-bad5 hold a few sounds
	// each. As the old executable did: men bad0-bad2, women bad6-bad8.
	if ( sex == VOICE_MAN && pSoldier->ubBattleSoundID > 2 && pSoldier->ubBattleSoundID < 6 )
		pSoldier->ubBattleSoundID = (UINT8)Random( 3 );
	else if ( sex == VOICE_WOMAN && pSoldier->ubBattleSoundID > 8 && pSoldier->ubBattleSoundID < 12 )
		pSoldier->ubBattleSoundID = (UINT8)( 6 + Random( 3 ) );
}

// ---------------------------------------------------------------------------------------
// Voice taunts

// Where a woman of a group with men's voices only takes her voice from: the prison's
// women guards (Andrzej, 5 Dec 2026). The old executable gave her a man's voice.
#define WOMEN_OF_MEN_ONLY_GROUPS	"Warden\\Female"

// The folder of a civilian group under Voice, and whether it is split into Male and
// Female below that. NULL for a group without a folder of its own.
static const CHAR8* GroupVoiceFolder( UINT8 ubCivilianGroup, BOOLEAN* pfBySex )
{
	*pfBySex = FALSE;

	switch ( ubCivilianGroup )
	{
		case WARDEN_CIV_GROUP:
			*pfBySex = TRUE;
			return( "Warden" );
		case KINGPIN_CIV_GROUP:
		case VR_KINGPIN_FORT_GROUP:			return( "Kingpin" );
		case HICKS_CIV_GROUP:				return( "Hale and Burton" );
		case VR_TRACONIAN_ARMY_GROUP:		return( "Traconian Army" );
		case VR_CIA_OPERATIVES_GROUP:		return( "CIA Operatives" );
		case VR_TRACONA_OPERATIVES_GROUP:	return( "Tracona Operatives" );
		case VR_COCKEYE_THUGS_GROUP:		return( "Cockeye Thugs" );
		case VR_CIA_STANLEY_GROUP:			return( "CIA Stanley" );
		case VR_TRACONA_DRAGON_GROUP:		return( "TracOps Dragon" );
	}
	return( NULL );
}

BOOLEAN VRVoiceTauntFolder( SOLDIERTYPE* pCiv, CHAR8* szFolder )
{
	CHAR8 szChosen[ 160 ];
	CHAR8 szFirstVoice[ 200 ];

	const BOOLEAN fWoman = ( pCiv->ubBodyType == REGFEMALE );
	const CHAR8* szSex = fWoman ? "Female" : "Male";

	if ( pCiv->bTeam == ENEMY_TEAM )
	{
		const CHAR8* szRank = "";
		switch ( pCiv->ubSoldierClass )
		{
			case SOLDIER_CLASS_ELITE:			szRank = "Elite\\";		break;
			case SOLDIER_CLASS_ARMY:			szRank = "Regular\\";	break;
			case SOLDIER_CLASS_ADMINISTRATOR:	szRank = "Admin\\";		break;
		}
		sprintf( szChosen, "Voice\\Army\\%s\\%s", szSex, szRank );
	}
	else if ( pCiv->bTeam == MILITIA_TEAM )
	{
		const CHAR8* szRank = "";
		switch ( pCiv->ubSoldierClass )
		{
			case SOLDIER_CLASS_ELITE_MILITIA:	szRank = "Elite\\";		break;
			case SOLDIER_CLASS_REG_MILITIA:		szRank = "Regular\\";	break;
			case SOLDIER_CLASS_GREEN_MILITIA:	szRank = "Green\\";		break;
		}
		sprintf( szChosen, "Voice\\Militia\\%s\\%s", szSex, szRank );
	}
	else if ( pCiv->bTeam == CIV_TEAM )
	{
		BOOLEAN fBySex = FALSE;
		const CHAR8* szGroup = GroupVoiceFolder( pCiv->ubCivilianGroup, &fBySex );

		if ( szGroup == NULL )
			sprintf( szChosen, "Voice\\Civilian\\%s\\", szSex );
		else if ( fBySex )
			sprintf( szChosen, "Voice\\%s\\%s\\", szGroup, szSex );
		else if ( fWoman )
			sprintf( szChosen, "Voice\\%s\\", WOMEN_OF_MEN_ONLY_GROUPS );	// the group has men's voices only
		else
			sprintf( szChosen, "Voice\\%s\\", szGroup );
	}
	else
	{
		return( FALSE );
	}

	// A voice is a numbered folder with at least the "alert" shout in it, which is how
	// 1.13 counts them. No first voice, no recordings.
	sprintf( szFirstVoice, "%s01\\alert.ogg", szChosen );
	if ( !FileExists( szFirstVoice ) )
		return( FALSE );

	strcpy( szFolder, szChosen );
	return( TRUE );
}

const CHAR8* VRVoiceTauntName( const CHAR8* szVoiceFolder, INT32 iTauntType, SOLDIERTYPE* pTarget, const CHAR8* szName )
{
	if ( pTarget == NULL || iTauntType < TAUNT_KILL || iTauntType > TAUNT_KILL_THROWING_KNIFE )
		return( szName );

	if ( pTarget->ubLastDamageReason != TAKE_DAMAGE_EXPLOSION && pTarget->ubLastDamageReason != TAKE_DAMAGE_STRUCTURE_EXPLOSION )
		return( szName );

	CHAR8 szFile[ 1100 ];
	sprintf( szFile, "%sKILL_EXPLOSION.ogg", szVoiceFolder );
	if ( FileExists( szFile ) )
		return( "KILL_EXPLOSION" );

	sprintf( szFile, "%sKILL.ogg", szVoiceFolder );
	return( FileExists( szFile ) ? "KILL" : szName );
}

static CHAR8 gszLastHeardTaunt[ 260 ] = "";
static INT32 giHeardTaunts = 0;

BOOLEAN VRHeardVoiceTaunt( const CHAR8* szName )
{
	const size_t len = strlen( szName );

	// 1.13's layout anywhere in the name, as 1.13 asks; V:R's at its start:
	// Voice\<folder>\...\<number>\<shout>.ogg
	const BOOLEAN fTaunt = ( strstr( szName, "VoiceTaunts\\" ) != NULL ) ||
		( _strnicmp( szName, "Voice\\", 6 ) == 0 && len > 4 && _stricmp( szName + len - 4, ".ogg" ) == 0 );

	if ( fTaunt )
	{
		strncpy( gszLastHeardTaunt, szName, sizeof( gszLastHeardTaunt ) - 1 );
		gszLastHeardTaunt[ sizeof( gszLastHeardTaunt ) - 1 ] = '\0';
		++giHeardTaunts;
	}
	return( fTaunt );
}

const CHAR8* VRLastHeardVoiceTaunt( INT32* piCount )
{
	*piCount = giHeardTaunts;
	return( gszLastHeardTaunt );
}

// ---------------------------------------------------------------------------------------
// The words of voice taunts

#define VOICE_TAUNT_WORDS_FILE	"Voice\\VoiceTauntWords.txt"

static std::map<std::string, std::wstring> gVoiceTauntWords;	// key: the file under Voice, lower case
static BOOLEAN gfVoiceTauntWordsRead = FALSE;
static BOOLEAN gfVoiceTauntSubtitles = TRUE;
static std::wstring gLastShownWords;
static INT32 giShownWords = 0;

static std::string WordsKey( const CHAR8* szFile )
{
	// "Voice\Army\Male\Elite\01\ALERT 0.ogg" -> "army\male\elite\01\alert 0.ogg"
	if ( _strnicmp( szFile, "Voice\\", 6 ) == 0 )
		szFile += 6;
	std::string key( szFile );
	for ( size_t i = 0; i < key.size(); ++i )
		key[i] = (char)tolower( (unsigned char)key[i] );
	return( key );
}

// Reads the table once: a line is "<file under Voice><TAB><words>"; '#' starts a comment
// line; a file without a line, or with no words after the tab, shows nothing.
static void ReadVoiceTauntWords()
{
	if ( gfVoiceTauntWordsRead )
		return;
	gfVoiceTauntWordsRead = TRUE;

	CIniReader iniReader( "Taunts_Settings.ini" );
	gfVoiceTauntSubtitles = iniReader.ReadBoolean( "Taunts Settings", "TAUNT_VOICE_SUBTITLES", TRUE, false );

	CHAR8 szWordsFile[] = VOICE_TAUNT_WORDS_FILE;
	if ( !FileExists( szWordsFile ) )
		return;
	HWFILE hFile = FileOpen( szWordsFile, FILE_ACCESS_READ, FALSE );
	if ( !hFile )
		return;
	const UINT32 uiSize = FileGetSize( hFile );
	std::string text( uiSize, '\0' );
	UINT32 uiRead = 0;
	if ( uiSize > 0 )
		FileRead( hFile, &text[0], uiSize, &uiRead );
	FileClose( hFile );
	text.resize( uiRead );

	size_t pos = 0;
	while ( pos < text.size() )
	{
		size_t end = text.find( '\n', pos );
		if ( end == std::string::npos )
			end = text.size();
		std::string line = text.substr( pos, end - pos );
		pos = end + 1;
		if ( !line.empty() && line[ line.size() - 1 ] == '\r' )
			line.resize( line.size() - 1 );
		if ( line.empty() || line[0] == '#' )
			continue;
		const size_t tab = line.find( '\t' );
		if ( tab == std::string::npos || tab + 1 >= line.size() )
			continue;
		const std::string words = line.substr( tab + 1 );
		gVoiceTauntWords[ WordsKey( line.substr( 0, tab ).c_str() ) ] = std::wstring( words.begin(), words.end() );	// the file is plain ASCII
	}
}

void VRShowVoiceTauntWords( SOLDIERTYPE* pListener, SOLDIERTYPE* pSpeaker, const CHAR8* szFile )
{
	ReadVoiceTauntWords();
	if ( !gfVoiceTauntSubtitles || pSpeaker == NULL )
		return;

	std::map<std::string, std::wstring>::const_iterator it = gVoiceTauntWords.find( WordsKey( szFile ) );
	if ( it == gVoiceTauntWords.end() || it->second.empty() )
		return;	// no words: a groan, a cry, a cough, or not written down

	CHAR16 zWords[ 320 ];
	wcsncpy( zWords, it->second.c_str(), 319 );
	zWords[ 319 ] = L'\0';
	gLastShownWords = zWords;
	++giShownWords;

	// as 1.13 shows a written taunt (TellPlayerAboutNoise): who said it if he is seen, "unknown voice" if only heard
	const BOOLEAN fSeen = ( gbPublicOpplist[ gbPlayerNum ][ pSpeaker->ubID ] == SEEN_CURRENTLY ) ||
		( pListener != NULL && pListener->aiData.bOppList[ pSpeaker->ubID ] == SEEN_CURRENTLY ) ||
		( pListener == NULL && pSpeaker->bVisible != -1 );
	if ( fSeen )
	{
		if ( gTauntsSettings.fTauntShowPopupBox )
			ShowTauntPopupBox( pSpeaker, zWords );
		if ( gTauntsSettings.fTauntShowInLog )
			ScreenMsg( FONT_GRAY2, MSG_INTERFACE, L"%s: %s", pSpeaker->GetName(), zWords );
	}
	else
	{
		if ( gTauntsSettings.fTauntShowPopupBox && gTauntsSettings.fTauntShowPopupBoxIfHeard )
			ShowTauntPopupBox( pSpeaker, zWords );
		if ( gTauntsSettings.fTauntShowInLog && gTauntsSettings.fTauntShowInLogIfHeard )
			ScreenMsg( FONT_GRAY2, MSG_INTERFACE, L"%s: %s", pTauntUnknownVoice[0], zWords );
	}
}

const CHAR16* VRLastShownVoiceTauntWords( INT32* piCount )
{
	*piCount = giShownWords;
	return( gLastShownWords.c_str() );
}

// ---------------------------------------------------------------------------------------
// Written taunts spoken in new voices

// The personalities (Andrzej, 5 Dec 2026), as the names of their voices' folders
static const CHAR8* gszPersonality[ VR_NUM_PERSONALITIES ] = { "Professional", "Smartmouth", "Brute", "Hotshot" };

const CHAR8* VRPersonalityName( INT8 bPersonality )
{
	return( ( bPersonality >= 0 && bPersonality < VR_NUM_PERSONALITIES ) ? gszPersonality[ bPersonality ] : "none" );
}

// The army's written lines and voices go by personality, and three civilian groups borrow them: the Traconian
// army and Cockeye's thugs the regular soldiers', Hale and Burton the elites' (Andrzej, 5 Dec 2026). Their women
// keep the recordings they have (Voice\Warden\Female), so only the men of the groups.
static BOOLEAN SpeaksAsArmy( SOLDIERTYPE* pSoldier, BOOLEAN* pfElite )
{
	if ( pSoldier == NULL || pSoldier->ubProfile != NO_PROFILE || !IS_MERC_BODY_TYPE( pSoldier ) )
		return( FALSE );
	if ( pSoldier->bTeam == ENEMY_TEAM )
	{
		*pfElite = ( pSoldier->ubSoldierClass == SOLDIER_CLASS_ELITE );
		return( TRUE );
	}
	if ( pSoldier->bTeam == CIV_TEAM && pSoldier->ubBodyType != REGFEMALE )
	{
		switch ( pSoldier->ubCivilianGroup )
		{
			case VR_TRACONIAN_ARMY_GROUP:
			case VR_COCKEYE_THUGS_GROUP:	*pfElite = FALSE;	return( TRUE );
			case HICKS_CIV_GROUP:			*pfElite = TRUE;	return( TRUE );
		}
	}
	return( FALSE );
}

// A number that follows from the soldier's slot but looks random, for choices that must stay the same while he lives
static UINT32 SoldierDice( SOLDIERTYPE* pSoldier, UINT32 uiSalt )
{
	UINT32 x = (UINT32)pSoldier->ubID * 2654435761u + uiSalt;
	x ^= x >> 16;	x *= 0x7feb352du;
	x ^= x >> 15;	x *= 0x846ca68bu;
	x ^= x >> 16;
	return( x );
}

INT8 VRTauntPersonality( SOLDIERTYPE* pSoldier )
{
	BOOLEAN fElite;
	if ( !SpeaksAsArmy( pSoldier, &fElite ) )
		return( -1 );
	// From the attitude the map or the game gave him, which also decides how he fights (Andrzej, 5 Dec 2026:
	// "random personality connected to their attitude"; the Cunning ones split by Solo and Aid).
	switch ( pSoldier->aiData.bAttitude )
	{
		case DEFENSIVE:
		case CUNNINGAID:	return( VR_PROFESSIONAL );
		case CUNNINGSOLO:	return( ( SoldierDice( pSoldier, 1 ) % 10 < 7 ) ? VR_SMARTMOUTH : VR_BRUTE );
		case BRAVESOLO:
		case BRAVEAID:		return( VR_HOTSHOT );
		case AGGRESSIVE:
		default:			return( VR_BRUTE );	// ATTACKSLAYONLY, Carmen's, is hyperaggressive
	}
}

// The militia's personalities (Andrzej, 6 Dec 2026), as the names of their voices' folders
static const CHAR8* gszMilitiaPersonality[ VR_NUM_MILITIA_PERSONALITIES ] = { "OverTheirHead", "Confident", "Heroic", "Vengeful" };

const CHAR8* VRMilitiaPersonalityName( INT8 bPersonality )
{
	return( ( bPersonality >= 0 && bPersonality < VR_NUM_MILITIA_PERSONALITIES ) ? gszMilitiaPersonality[ bPersonality ] : "none" );
}

// A generated militiaman of a known rank: 0 green, 1 regular, 2 elite (veteran); -1 for anyone else.
static INT8 MilitiaRank( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier == NULL || pSoldier->bTeam != MILITIA_TEAM || pSoldier->ubProfile != NO_PROFILE || !IS_MERC_BODY_TYPE( pSoldier ) )
		return( -1 );
	switch ( pSoldier->ubSoldierClass )
	{
		case SOLDIER_CLASS_GREEN_MILITIA:	return( 0 );
		case SOLDIER_CLASS_REG_MILITIA:		return( 1 );
		case SOLDIER_CLASS_ELITE_MILITIA:	return( 2 );
	}
	return( -1 );
}

static const CHAR8* gszMilitiaRank[ 3 ] = { "Green", "Regular", "Elite" };

INT8 VRMilitiaPersonality( SOLDIERTYPE* pSoldier )
{
	const INT8 bRank = MilitiaRank( pSoldier );
	if ( bRank < 0 )
		return( -1 );
	// The shares by rank (Andrzej, 6 Dec 2026; for the blue: "invert proportions"), from his slot: the militia
	// orders switch his attitude, so it cannot tell. A promotion gives him his new rank's personality.
	const UINT32 uiDice = SoldierDice( pSoldier, 3 ) % 100;
	switch ( bRank )
	{
		case 0:		return( ( uiDice < 60 ) ? VR_OVER_THEIR_HEAD : VR_VENGEFUL );
		case 1:		return( ( uiDice < 40 ) ? VR_CONFIDENT : VR_VENGEFUL );
		default:	return( ( uiDice < 35 ) ? VR_CONFIDENT : ( ( uiDice < 70 ) ? VR_HEROIC : VR_VENGEFUL ) );
	}
}

// Which lines each personality says, and in which voice: TableData\EnemyTaunts\VR_TauntPersonalities.txt, a
// line per written taunt, "<key><TAB><P, S, B, H, or A for all><TAB><R regular, E elite, B both>", the key being
// VRWrittenTauntKey of the text as 8 hex digits; '#' starts a comment line. A taunt not in it is chosen as 1.13
// does, by attitude: the zombies' lines, for instance.
#define TAUNT_PERSONALITIES_FILE	"TableData\\EnemyTaunts\\VR_TauntPersonalities.txt"
// The militia's lines: TableData\EnemyTaunts\VR_MilitiaTaunts.txt, "<key><TAB><G green, R regular, E elite>
// <TAB><O Over their head, C Confident, H Heroic, V Vengeful><TAB><M man, F woman>", each line written for one
// rank, personality and sex (Andrzej, 6 Dec 2026: "Can we write separate sets for women after all?").
#define TAUNT_MILITIA_FILE			"TableData\\EnemyTaunts\\VR_MilitiaTaunts.txt"

struct TauntCast { UINT8 ubWho; UINT8 ubVoice; };	// bits: one per personality; 1 regular, 2 elite
static std::map<UINT32, TauntCast> gTauntCast;
struct MilitiaCast { INT8 bRank; INT8 bPersonality; BOOLEAN fWoman; };
static std::map<UINT32, MilitiaCast> gMilitiaCast;
static BOOLEAN gfTauntCastRead = FALSE;
static INT32 giWrittenVoiceShare = 50;

// A table file's text, empty if it is not there
static std::string ReadTableText( const CHAR8* szName )
{
	CHAR8 szFile[ 260 ];
	strcpy( szFile, szName );
	if ( !FileExists( szFile ) )
		return( "" );
	HWFILE hFile = FileOpen( szFile, FILE_ACCESS_READ, FALSE );
	if ( !hFile )
		return( "" );
	const UINT32 uiSize = FileGetSize( hFile );
	std::string text( uiSize, '\0' );
	UINT32 uiRead = 0;
	if ( uiSize > 0 )
		FileRead( hFile, &text[0], uiSize, &uiRead );
	FileClose( hFile );
	text.resize( uiRead );
	return( text );
}

static void ReadMilitiaCast()
{
	const std::string text = ReadTableText( TAUNT_MILITIA_FILE );
	size_t pos = 0;
	while ( pos < text.size() )
	{
		size_t end = text.find( '\n', pos );
		if ( end == std::string::npos )
			end = text.size();
		const std::string line = text.substr( pos, end - pos );
		pos = end + 1;
		if ( line.empty() || line[0] == '#' )
			continue;
		unsigned int uiKey = 0;
		char cRank = 0, cWho = 0, cSex = 0;
		if ( sscanf( line.c_str(), "%x %c %c %c", &uiKey, &cRank, &cWho, &cSex ) != 4 )
			continue;
		MilitiaCast cast = { -1, -1, FALSE };
		switch ( toupper( (unsigned char)cRank ) )
		{
			case 'G':	cast.bRank = 0;	break;
			case 'R':	cast.bRank = 1;	break;
			case 'E':	cast.bRank = 2;	break;
			default:	continue;
		}
		switch ( toupper( (unsigned char)cWho ) )
		{
			case 'O':	cast.bPersonality = VR_OVER_THEIR_HEAD;	break;
			case 'C':	cast.bPersonality = VR_CONFIDENT;		break;
			case 'H':	cast.bPersonality = VR_HEROIC;			break;
			case 'V':	cast.bPersonality = VR_VENGEFUL;		break;
			default:	continue;
		}
		switch ( toupper( (unsigned char)cSex ) )
		{
			case 'M':	cast.fWoman = FALSE;	break;
			case 'F':	cast.fWoman = TRUE;		break;
			default:	continue;
		}
		gMilitiaCast[ (UINT32)uiKey ] = cast;
	}
}

static void ReadTauntCast()
{
	if ( gfTauntCastRead )
		return;
	gfTauntCastRead = TRUE;

	CIniReader iniReader( "Taunts_Settings.ini" );
	giWrittenVoiceShare = iniReader.ReadInteger( "Taunts Settings", "TAUNT_WRITTEN_VOICE_SHARE", 50, 0, 100 );

	ReadMilitiaCast();

	const std::string text = ReadTableText( TAUNT_PERSONALITIES_FILE );
	size_t pos = 0;
	while ( pos < text.size() )
	{
		size_t end = text.find( '\n', pos );
		if ( end == std::string::npos )
			end = text.size();
		const std::string line = text.substr( pos, end - pos );
		pos = end + 1;
		if ( line.empty() || line[0] == '#' )
			continue;
		unsigned int uiKey = 0;
		char cWho = 0, cVoice = 0;
		if ( sscanf( line.c_str(), "%x %c %c", &uiKey, &cWho, &cVoice ) != 3 )
			continue;
		TauntCast cast = { 0, 0 };
		switch ( toupper( (unsigned char)cWho ) )
		{
			case 'P':	cast.ubWho = 1 << VR_PROFESSIONAL;	break;
			case 'S':	cast.ubWho = 1 << VR_SMARTMOUTH;	break;
			case 'B':	cast.ubWho = 1 << VR_BRUTE;			break;
			case 'H':	cast.ubWho = 1 << VR_HOTSHOT;		break;
			case 'A':	cast.ubWho = ( 1 << VR_NUM_PERSONALITIES ) - 1;	break;
			default:	continue;
		}
		switch ( toupper( (unsigned char)cVoice ) )
		{
			case 'R':	cast.ubVoice = 1;	break;
			case 'E':	cast.ubVoice = 2;	break;
			case 'B':	cast.ubVoice = 3;	break;
			default:	continue;
		}
		gTauntCast[ (UINT32)uiKey ] = cast;
	}
}

INT32 VRTauntPersonalityLines()
{
	ReadTauntCast();
	return( (INT32)gTauntCast.size() );
}

INT32 VRMilitiaTauntLines()
{
	ReadTauntCast();
	return( (INT32)gMilitiaCast.size() );
}

// The folder of the army voice of his personality and rank, whether it exists or not.
static BOOLEAN ArmyVoiceFolder( SOLDIERTYPE* pSoldier, CHAR8* szFolder )
{
	BOOLEAN fElite;
	if ( !SpeaksAsArmy( pSoldier, &fElite ) )
		return( FALSE );
	sprintf( szFolder, "Voice\\Written\\Army\\%s\\%s\\%s\\", ( pSoldier->ubBodyType == REGFEMALE ) ? "Female" : "Male",
		fElite ? "Elite" : "Regular", VRPersonalityName( VRTauntPersonality( pSoldier ) ) );
	return( TRUE );
}

// The folder of the militia voice of his rank, personality and sex, whether it exists or not.
static BOOLEAN MilitiaVoiceFolder( SOLDIERTYPE* pSoldier, CHAR8* szFolder )
{
	const INT8 bRank = MilitiaRank( pSoldier );
	if ( bRank < 0 )
		return( FALSE );
	sprintf( szFolder, "Voice\\Written\\Militia\\%s\\%s\\%s\\", ( pSoldier->ubBodyType == REGFEMALE ) ? "Female" : "Male",
		gszMilitiaRank[ bRank ], VRMilitiaPersonalityName( VRMilitiaPersonality( pSoldier ) ) );
	return( TRUE );
}

// How many numbered voices a folder holds: 01, 02, ... as long as each has the marker file.
static INT32 CountVoices( const CHAR8* szFolder, const CHAR8* szMarker )
{
	CHAR8 szFile[ 260 ];
	INT32 iCount = 0;
	for ( ; iCount < 99; ++iCount )
	{
		sprintf( szFile, "%s%02d\\%s", szFolder, iCount + 1, szMarker );
		if ( !FileExists( szFile ) )
			break;
	}
	return( iCount );
}

BOOLEAN VRWrittenTauntVoice( SOLDIERTYPE* pSoldier, CHAR8* szFolder )
{
	if ( pSoldier == NULL || pSoldier->ubProfile != NO_PROFILE )
		return( FALSE );
	ReadTauntCast();

	// the recorded voices he could have otherwise
	CHAR8 szRecorded[ 200 ];
	const INT32 iRecorded = VRVoiceTauntFolder( pSoldier, szRecorded ) ? CountVoices( szRecorded, "alert.ogg" ) : 0;

	// The army, and the groups that borrow its voices, and the militia: the voice of his personality and rank, if
	// it is recorded (a voice.txt in its folder). TAUNT_WRITTEN_VOICE_SHARE of those who also have recorded voices
	// speak in it.
	CHAR8 szNew[ 200 ];
	if ( !ArmyVoiceFolder( pSoldier, szNew ) && !MilitiaVoiceFolder( pSoldier, szNew ) )
		return( FALSE );
	CHAR8 szMarker[ 260 ];
	sprintf( szMarker, "%svoice.txt", szNew );
	if ( !FileExists( szMarker ) )
		return( FALSE );
	if ( iRecorded > 0 && (INT32)( SoldierDice( pSoldier, 2 ) % 100 ) >= giWrittenVoiceShare )
		return( FALSE );
	strcpy( szFolder, szNew );
	return( TRUE );
}

BOOLEAN VRSpeaksWrittenTaunts( SOLDIERTYPE* pSoldier )
{
	CHAR8 szFolder[ 200 ];
	return( gTauntsSettings.fTauntVoice && VRWrittenTauntVoice( pSoldier, szFolder ) );
}

INT8 VRTauntFitsSpeaker( SOLDIERTYPE* pCiv, const CHAR16* szText )
{
	ReadTauntCast();
	const UINT32 uiKey = VRWrittenTauntKey( szText );

	// The militia say their own lines only, each of his rank, personality and sex, and nobody else says them.
	// Without the militia's table they choose as 1.13 does.
	std::map<UINT32, MilitiaCast>::const_iterator mit = gMilitiaCast.find( uiKey );
	const INT8 bMilitia = VRMilitiaPersonality( pCiv );
	if ( bMilitia >= 0 && !gMilitiaCast.empty() )
	{
		if ( mit == gMilitiaCast.end() )
			return( 0 );
		return( ( mit->second.bRank == MilitiaRank( pCiv ) && mit->second.bPersonality == bMilitia &&
			mit->second.fWoman == ( pCiv->ubBodyType == REGFEMALE ) ) ? 1 : 0 );
	}
	if ( mit != gMilitiaCast.end() )
		return( 0 );

	const INT8 bPersonality = VRTauntPersonality( pCiv );
	if ( bPersonality < 0 )
		return( -1 );
	std::map<UINT32, TauntCast>::const_iterator it = gTauntCast.find( uiKey );
	if ( it == gTauntCast.end() )
		return( -1 );	// not a line of the personalities: 1.13's choice by attitude
	if ( !( it->second.ubWho & ( 1 << bPersonality ) ) )
		return( 0 );
	// Speaking in his voice, he says only the lines recorded in it: each personality's lines are split between
	// its regular and its elite voice (Andrzej, 5 Dec 2026: "Let's split elites for now."). Shown as words alone
	// he may say all of his personality's.
	// whether he speaks in his voice, worked out once for all the lines of one choice
	static SOLDIERTYPE* pLastSpeaker = NULL;
	static UINT32 uiLastClock = 0;
	static BOOLEAN fLastSpeaks = FALSE;
	if ( pCiv != pLastSpeaker || GetJA2Clock() != uiLastClock )
	{
		pLastSpeaker = pCiv;
		uiLastClock = GetJA2Clock();
		fLastSpeaks = VRSpeaksWrittenTaunts( pCiv );
	}
	if ( fLastSpeaks )
	{
		BOOLEAN fElite = FALSE;
		SpeaksAsArmy( pCiv, &fElite );
		if ( !( it->second.ubVoice & ( fElite ? 2 : 1 ) ) )
			return( 0 );
	}
	return( 1 );
}

UINT32 VRWrittenTauntKey( const CHAR16* szText )
{
	// FNV-1a over the letters and digits, in lower case: spacing, punctuation and case
	// may change without losing the recording
	UINT32 uiHash = 2166136261u;
	for ( const CHAR16* p = szText; *p; ++p )
	{
		CHAR16 c = *p;
		if ( c >= L'A' && c <= L'Z' )
			c = c - L'A' + L'a';
		if ( !( ( c >= L'a' && c <= L'z' ) || ( c >= L'0' && c <= L'9' ) ) )
			continue;
		uiHash ^= (UINT32)c;
		uiHash *= 16777619u;
	}
	return( uiHash );
}

BOOLEAN VRSayWrittenTaunt( SOLDIERTYPE* pCiv, const CHAR16* szText )
{
	CHAR8 szFolder[ 200 ];
	if ( !gTauntsSettings.fTauntVoice || !VRWrittenTauntVoice( pCiv, szFolder ) )
		return( FALSE );

	CHAR8 szFile[ 260 ];
	sprintf( szFile, "%s%08x.ogg", szFolder, VRWrittenTauntKey( szText ) );
	if ( !FileExists( szFile ) )
		return( FALSE );	// not recorded: 1.13 shows the words alone

	if ( gTauntsSettings.fTauntMakeNoise )
	{
		// as PlayVoiceTaunt: the noise carries the file's name, the merc who hears it plays it
		CHAR16 zNoise[ 260 ];
		mbstowcs( zNoise, szFile, strlen( szFile ) + 1 );
		MakeNoise( pCiv->ubID, pCiv->sGridNo, pCiv->pathing.bLevel, pCiv->bOverTerrainType, (UINT8)gTauntsSettings.sVolume, NOISE_VOICE, zNoise );
	}
	else
	{
		PlayJA2SampleFromFile( szFile, RATE_11025, SoundVolume( HIGHVOLUME, pCiv->sGridNo ), 1, SoundDir( pCiv->sGridNo ) );
		VRShowVoiceTauntWords( NULL, pCiv, szFile );
	}
	return( TRUE );
}

// The groups whose members shout while still friendly: the old executable's list.
static BOOLEAN ShoutsWhileFriendly( UINT8 ubCivilianGroup )
{
	switch ( ubCivilianGroup )
	{
		case KINGPIN_CIV_GROUP:
		case VR_KINGPIN_FORT_GROUP:
		case HICKS_CIV_GROUP:
		case WARDEN_CIV_GROUP:
		case VR_TRACONIAN_ARMY_GROUP:
		case VR_CIA_OPERATIVES_GROUP:
		case VR_CIA_STANLEY_GROUP:
		case VR_TRACONA_OPERATIVES_GROUP:
		case VR_TRACONA_DRAGON_GROUP:
		case VR_COCKEYE_THUGS_GROUP:
			return( TRUE );
	}
	return( FALSE );
}

BOOLEAN VRFriendlyMemberTaunts( SOLDIERTYPE* pCiv, INT32 iTauntType, SOLDIERTYPE* pTarget )
{
	// as in 1.13, civilians shout only where taunts are spoken
	if ( !gTauntsSettings.fTauntVoice )
		return( FALSE );
	// a hostile member: 1.13's rule lets him shout already
	if ( pCiv->bTeam != CIV_TEAM || !pCiv->aiData.bNeutral || !ShoutsWhileFriendly( pCiv->ubCivilianGroup ) )
		return( FALSE );

	if ( pTarget != NULL )
	{
		// never at the player's mercs or militia, nor at a bystander: only at his own enemies
		if ( pTarget->bTeam == OUR_TEAM || pTarget->bTeam == MILITIA_TEAM || pTarget->bSide == gbPlayerNum )
			return( FALSE );
		if ( pTarget->bTeam == CIV_TEAM && pTarget->aiData.bNeutral )
			return( FALSE );
		return( TRUE );
	}

	// Nobody aimed at: only what happens to himself. A shout of alarm, a charge or a
	// retreat without a target would be about the player's mercs as often as not.
	switch ( iTauntType )
	{
		case TAUNT_GOT_HIT:
		case TAUNT_GOT_HIT_BLOODLOSS:
		case TAUNT_GOT_HIT_FALLROOF:
		case TAUNT_GOT_HIT_GAS:
		case TAUNT_GOT_HIT_EXPLOSION:
		case TAUNT_GOT_HIT_STRUCTURE_EXPLOSION:
		case TAUNT_GOT_BLINDED:
		case TAUNT_GOT_DEAFENED:
		case TAUNT_RELOAD:
		case TAUNT_OUT_OF_AMMO:
			return( TRUE );
	}
	return( FALSE );
}

// ---------------------------------------------------------------------------------------
// Civilian quotes

#define QUOTE_FILE_WARDEN_FRIENDLY	88
#define QUOTE_FILE_WARDEN_ENEMIES	89
#define QUOTE_FILE_RIG_WORKERS_NOT_FOR_PLAYER	86
#define QUOTE_FILE_RIG_WORKERS_FOR_PLAYER		87

BOOLEAN VRCivQuoteFile( SOLDIERTYPE* pCiv, UINT16* pusQuoteFile )
{
	// the guards of the prison
	if ( pCiv->ubCivilianGroup == WARDEN_CIV_GROUP )
	{
		*pusQuoteFile = pCiv->aiData.bNeutral ? QUOTE_FILE_WARDEN_FRIENDLY : QUOTE_FILE_WARDEN_ENEMIES;
		return( TRUE );
	}

	return( FALSE );
}

UINT16 VRMinersQuoteFile( UINT16 usQuoteFile )
{
	if ( !VRSectorHasOilRig( (UINT8)SECTOR( gWorldSectorX, gWorldSectorY ) ) )
		return( usQuoteFile );

	if ( usQuoteFile == CIV_QUOTE_MINERS_FOR_PLAYER )
		return( QUOTE_FILE_RIG_WORKERS_FOR_PLAYER );
	if ( usQuoteFile == CIV_QUOTE_MINERS_NOT_FOR_PLAYER )
		return( QUOTE_FILE_RIG_WORKERS_NOT_FOR_PLAYER );

	return( usQuoteFile );
}
