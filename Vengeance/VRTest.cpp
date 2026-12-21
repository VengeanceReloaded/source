#include "VRTest.h"
#include "VRGameOptions.h"
#include "VRCivSides.h"
#include "VRSightingLists.h"
#include "VRSpecialEnemies.h"
#include "Campaign.h"
#include "Strategic Event Handler.h"
#include "VRRoles.h"
#include "VRFacts.h"
#include "VRArtillery.h"
#include "VRExec.h"
#include "VRCivVoices.h"
#include "VRForemen.h"
#include "VRDriving.h"
#include "VRGrowth.h"
#include "VRPilot.h"
#include "Dialogue Control.h"
#include "PATHAI.H"
#include "Keys.h"
#include "Structure Wrap.h"
#include "Isometric Utils.h"
#include "VRFiles.h"
#include "VRItems.h"
#include "VRDrugs.h"
#include "Drugs And Alcohol.h"
#include "Lua Interpreter.h"
#include "lua_state.h"
#include "ASD.h"
#include "Handle Items.h"
#include "DynamicDialogue.h"
#include "VRIntel.h"
#include "VRArrival.h"
#include "VRSandbags.h"
#include "VRTilePool.h"
#include "VRSamTerminal.h"
#include "VRSnitchLines.h"
#include "VRMilitiaCommand.h"
#include "VRVehicleList.h"
#include "VRMissing.h"
#include "VRBubba.h"
#include "VRViewDrag.h"
#include "VRZoom.h"
#include "VRPortedTest.h"
#include "VRSweepTest.h"
#include "VREnemyHeliTest.h"
#include "VRCommandOfficeTest.h"
#include "VRSectorTest.h"
#include "VRComputerTest.h"
#include "VRMiniEventTest.h"
#include "VRUnseenTest.h"
#include "VRGunPictures.h"
#include "VROldSave.h"
#include "VROldSaveTest.h"
#include "VRLoadNotes.h"
#include "overhead map.h"
#include "IMP MainPage.h"
#include "IMP Confirm.h"

// two of the flags of an enemy helicopter, which Strategic/ASD.cpp keeps to itself (copied from there)
#define VR_TEST_ENEMYHELI_DESTROYED		0x00000001
#define VR_TEST_ENEMYHELI_KNOWNTOPLAYER	0x00000008
#include "VRExtendedPanels.h"
#include "files.h"
#include "Encrypted File.h"
#include "VRTraits.h"
#include "Strategic Movement.h"
#include "Strategic AI.h"
#include "Soldier macros.h"
#include "VRVehicleArrival.h"
#include "VRTankPlaces.h"
#include "VRConvoys.h"
#include "Strategic Transport Groups.h"
#include "Game Event Hook.h"
#include "AIInternals.h"
#include "PreBattle Interface.h"
#include "Auto Resolve.h"
#include "Map Screen Helicopter.h"
#include "Interface.h"
#include "Strategic Mines.h"
#include "Facilities.h"
#include "Assignments.h"
#include "Squads.h"
#include "Player Command.h"
#include "Queen Command.h"
#include "Campaign Types.h"
#include "Map Screen Interface Map.h"
#include "Town Militia.h"
#include "Militia Control.h"
#include "VRCivGroups.h"
#include "Civ Quotes.h"
#include "Render Fun.h"
#include "structure.h"
#include "Explosion Control.h"
#include "LOS.h"
#include "FileMan.h"
#include "Animation Data.h"
#include "worlddef.h"
#include "Map Edgepoints.h"
#include "Map Information.h"
#include "VRStoryNumbers.h"
#include "history.h"
#include "Vehicles.h"
#include "opplist.h"
#include "Button System.h"
#include "SaveLoadScreen.h"
#include "SaveLoadGame.h"
#include "Options Screen.h"
#include "strategicmap.h"
#include "Soldier Profile.h"
#include "Soldier Add.h"
#include "VRQuests.h"
#include "VRStory.h"
#include "VRMorris.h"
#include "worldman.h"
#include "Animation Control.h"
#include "interface Dialogue.h"
#include "Text.h"
#include "NPC.h"
#include "Quests.h"
#include "Arms Dealer Init.h"
#include "soldier tile.h"
#include "Isometric Utils.h"
#include "Overhead.h"
#include "Soldier Control.h"
#include "sgp.h"
#include "input.h"
#include "jascreens.h"
#include "gameloop.h"
#include "english.h"
#include "ScreenIds.h"
#include "Game Clock.h"
#include "LaptopSave.h"
#include "laptop.h"
#include "email.h"
#include "Merc Hiring.h"
#include "GameSettings.h"
#include "Strategic Town Loyalty.h"
#include "Game Events.h"
#include "strategic.h"
#include "Items.h"
#include "World Items.h"
#include "Soldier Create.h"
#include "Soldier Init List.h"
#include "Scheduling.h"
#include "Strategic Status.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <string>
#include <sstream>
#include <vector>
#include <algorithm>
#include <map>
#include <set>

extern NPCQuoteInfo* gpNPCQuoteInfoArray[NUM_PROFILES];				// TacticalAI/NPC.cpp
BOOLEAN EnsureQuoteFileLoaded( ProfileID ubNPC );					// TacticalAI/NPC.cpp
void HandleStuffForNPCEscorted( ProfileID ubNPC );					// Tactical/Interface Dialogue.cpp
void GetQuestStartedString( ProfileID ubQuestValue, STR16 sQuestString );	// Laptop/history.cpp
void GetQuestEndedString( ProfileID ubQuestValue, STR16 sQuestString );
extern BOOLEAN gfInMsgBox;	// Ja2/MessageBoxScreen.cpp
void ProcessHistoryTransactionString( STR16 pString, HistoryUnitPtr pHistory );	// Laptop/history.cpp
void HourlyLarryUpdate();	// Strategic/Hourly Update.cpp
extern SOLDIERTYPE* gpSrcSoldier;	// Tactical/Interface Dialogue.cpp: who is talking to whom
extern SOLDIERTYPE* gpDestSoldier;
UINT16 DetermineCivQuoteEntry( SOLDIERTYPE *pCiv, UINT16 *pubCivHintToUse, BOOLEAN fCanUseHints );	// Tactical/Civ Quotes.cpp
void ProcessImplicationsOfPCMessingWithDoor( SOLDIERTYPE * pSoldier );	// Tactical/Handle Doors.cpp
void PaySkyriderBill( void );	// Strategic/Map Screen Helicopter.cpp
extern BOOLEAN gfHandleHeli;	// Tactical/Merc Entering.cpp: the helicopter that brings the squad is on screen
extern INT32 gASDResource[ ASD_RESOURCE_MAX ];			// Strategic/ASD.cpp: what the enemy's deployment has
extern INT32 gASDResource_Ordered[ ASD_RESOURCE_MAX ];	// and what it has ordered
extern UINT32 gASD_Flags;
void DoneButtonCallback( GUI_BUTTON* btn, INT32 reason );	// Strategic/Auto Resolve.cpp: its Done button
static UINT8 gubVRTestASDGroup = 0;	// the group the last "asdgroup" step made
extern BOOLEAN gfQueenAIAwake;	// Strategic/Strategic AI.cpp: the strategic AI makes decisions

#define VR_TEST_ARGUMENT			"-VRTEST:"
#define VR_TEST_STABLE_FRAMES		5		// a state must hold this many frames in a row to count
#define VR_TEST_DEFAULT_TIMEOUT_MS	60000
#define VR_TEST_DEFAULT_EVERY_MS	500
#define VR_TEST_FAIL_HOLD_MS		4000	// how long the game stays open after a failed step
#define VR_TEST_SHOT_HOLD_MS		1500	// how long a shot step waits for the outside script to take the picture
#define VR_TEST_NO_VALUE			0xFFFF	// a step's optional number was left out
#define VR_TEST_NO_RECORD			255		// givemoney: the game named no record

enum VRTestStepKind { VRSTEP_WAIT, VRSTEP_TRY, VRSTEP_UNTIL, VRSTEP_IF, VRSTEP_KEY, VRSTEP_SLEEP, VRSTEP_REPORT, VRSTEP_SHOT, VRSTEP_CIVS, VRSTEP_PROFILES, VRSTEP_CIVHOSTILE, VRSTEP_CIVFRIENDLY, VRSTEP_CIVMOVE, VRSTEP_NPCQUESTS, VRSTEP_QUEST, VRSTEP_QUESTTEXT, VRSTEP_QUESTMAP, VRSTEP_DEALERS, VRSTEP_NPCRECORD, VRSTEP_NPCACTION, VRSTEP_ESCORT, VRSTEP_FACT, VRSTEP_MOVE, VRSTEP_CHECKHOUR, VRSTEP_HOURLY, VRSTEP_EMAILS, VRSTEP_NPCSAID, VRSTEP_KILL, VRSTEP_SIGHTINGS, VRSTEP_STARTBUTTON, VRSTEP_QUICKSAVE, VRSTEP_SAVESLOT, VRSTEP_SPECIAL, VRSTEP_ATTACK, VRSTEP_LEAKS, VRSTEP_CIVLIST, VRSTEP_MORNING, VRSTEP_WHEREIS, VRSTEP_VICTORY, VRSTEP_DEALERVALUE, VRSTEP_SHOP, VRSTEP_PROFILEDEAD, VRSTEP_SETFACT, VRSTEP_MAYUSE, VRSTEP_WARP, VRSTEP_GIVEMONEY, VRSTEP_CONVERSE, VRSTEP_TOWNLOYALTY, VRSTEP_PLACE, VRSTEP_NPCEVENTS, VRSTEP_NPCEVENT, VRSTEP_PATIENT, VRSTEP_HANDOVER, VRSTEP_OWNERS, VRSTEP_ARMYELITE, VRSTEP_TALKFACTS, VRSTEP_BUDDY, VRSTEP_TALKNEAR, VRSTEP_PLACEMENTS, VRSTEP_HISTORYTEXT, VRSTEP_MERGE, VRSTEP_TEAMTURN, VRSTEP_DRINK, VRSTEP_DRINKHOURS, VRSTEP_SWAPSTATE, VRSTEP_CONSUME, VRSTEP_VOICES, VRSTEP_TAUNT, VRSTEP_INTOROOM, VRSTEP_COVERT, VRSTEP_DOORMESS, VRSTEP_BLOWWALL, VRSTEP_MINES, VRSTEP_BACKGROUND, VRSTEP_BACKGROUNDUSE, VRSTEP_STAFF, VRSTEP_TAKEMINE, VRSTEP_VEHICLES, VRSTEP_BOARD, VRSTEP_UNBOARD, VRSTEP_TRAIT, VRSTEP_ASLEEP, VRSTEP_HELI, VRSTEP_HELISETUP, VRSTEP_HELIAIR, VRSTEP_HELIENTER, VRSTEP_HELIBILL, VRSTEP_PILOTLINE, VRSTEP_PILOTRULES, VRSTEP_HELIHOME, VRSTEP_SECTOROWNER, VRSTEP_FILES, VRSTEP_CLEARENEMIES, VRSTEP_PHOSPHORUS, VRSTEP_BLASTAT, VRSTEP_PANELS, VRSTEP_BOSSLISTS, VRSTEP_BOSSDIED, VRSTEP_WALK, VRSTEP_TEAMLINES, VRSTEP_TEAMTALK, VRSTEP_SPOKEN, VRSTEP_DOOR, VRSTEP_PATH, VRSTEP_DRUGSTATE, VRSTEP_DRUGTURNS, VRSTEP_DRUGLATER, VRSTEP_DRUGDATA, VRSTEP_DRUGSENSES, VRSTEP_LUA, VRSTEP_HAND, VRSTEP_PHOTO, VRSTEP_ENEMYHELI, VRSTEP_ENEMYHELIS, VRSTEP_MANPADS, VRSTEP_ITEMFEATURES, VRSTEP_MOVESEE, VRSTEP_RECRUIT, VRSTEP_ADDRESS, VRSTEP_MORRIS, VRSTEP_HITAT, VRSTEP_INTEL, VRSTEP_UPLOAD, VRSTEP_BUYINTEL, VRSTEP_RIS, VRSTEP_ARRIVAL, VRSTEP_SANDBAG, VRSTEP_SANDBAGS, VRSTEP_MILITIA, VRSTEP_OVERVIEW, VRSTEP_GROWTH, VRSTEP_TRAITVALUES, VRSTEP_ASD, VRSTEP_ASDGROUP, VRSTEP_ASDARRIVE, VRSTEP_ENEMYUNITS, VRSTEP_AUTORESOLVEDONE, VRSTEP_GARRISON, VRSTEP_COMMONTILES, VRSTEP_SAMTERMINAL, VRSTEP_SNITCH, VRSTEP_MISSING, VRSTEP_BUBBA, VRSTEP_PORTED, VRSTEP_SWEEP, VRSTEP_CONVOY, VRSTEP_VEHICLELIST, VRSTEP_VIEWDRAG, VRSTEP_VIEWZOOM, VRSTEP_ARMYHELIS, VRSTEP_SECTORVAL, VRSTEP_OFFICE, VRSTEP_MINIEVENT, VRSTEP_COMPUTER, VRSTEP_UNSEEN, VRSTEP_GUNPICTURE, VRSTEP_OLDSAVE, VRSTEP_QUIT };
enum VRTestStateKind { VRSTATE_SCREEN, VRSTATE_MSGBOX, VRSTATE_NOMSGBOX, VRSTATE_FLYING, VRSTATE_LANDED, VRSTATE_SAVEABLE, VRSTATE_COMPRESSING, VRSTATE_COMBAT, VRSTATE_OURTURN, VRSTATE_THEIRTURN, VRSTATE_NOTALK, VRSTATE_NOSPEECH };
enum VRTestMode { VRMODE_UNCHECKED, VRMODE_OFF, VRMODE_RUNNING, VRMODE_FAILED, VRMODE_DONE };

struct VRTestStep
{
	VRTestStepKind			kind;
	VRTestStateKind			state;
	std::vector<UINT32>		screens;		// for VRSTATE_SCREEN
	UINT32					uiKey;			// Windows virtual key code
	UINT32					uiModifier;		// 0, SHIFT, CTRL or ALT
	UINT32					uiMilliseconds;	// sleep: how long; until: time between key presses
	UINT32					uiTimeoutMs;
	std::string				text;			// the script line; for report: the label
	INT32					iLine;
};

struct VRTestDriver
{
	VRTestMode				mode;
	std::vector<VRTestStep>	steps;
	UINT32					uiCurrent;
	BOOLEAN					fStepStarted;
	UINT32					uiStepStart;
	UINT32					uiStableFrames;
	UINT32					uiLastKeyPress;
	UINT32					uiFailTime;
	FILE*					pLog;

	// key press in progress: 0 none, 1 modifier down, 2 key down, 3 hold, 4 key up, 5 modifier up
	INT32					iKeyPhase;
	UINT32					uiKey;
	UINT32					uiModifier;

	// what the driver saw last frame, to log every change
	UINT32					uiSeenScreen;
	BOOLEAN					fSeenMsgBox;
	BOOLEAN					fSeenHeli;
	INT32					iSeenTimeCompress;
	UINT32	uiSeenLoads;				// loads finished so far (VRLoadNotes.h)
	BOOLEAN					fHeliHappened;
};

static VRTestDriver gVRTest = { VRMODE_UNCHECKED };

struct VRTestScreenName { const char* name; UINT32 id; };
static const VRTestScreenName gVRTestScreens[] =
{
	{ "EDIT", EDIT_SCREEN }, { "SAVING", SAVING_SCREEN }, { "LOADING", LOADING_SCREEN }, { "ERROR", ERROR_SCREEN },
	{ "INIT", INIT_SCREEN }, { "GAME", GAME_SCREEN }, { "MAP", MAP_SCREEN }, { "LAPTOP", LAPTOP_SCREEN },
	{ "LOADSAVE", LOADSAVE_SCREEN }, { "FADE", FADE_SCREEN }, { "MSG_BOX", MSG_BOX_SCREEN }, { "MAINMENU", MAINMENU_SCREEN },
	{ "AUTORESOLVE", AUTORESOLVE_SCREEN }, { "SAVE_LOAD", SAVE_LOAD_SCREEN }, { "OPTIONS", OPTIONS_SCREEN },
	{ "SHOPKEEPER", SHOPKEEPER_SCREEN }, { "INIT_OPTIONS", GAME_INIT_OPTIONS_SCREEN }, { "INTRO", INTRO_SCREEN },
	{ "CREDIT", CREDIT_SCREEN }, { "FEATURES", FEATURES_SCREEN }, { "QUEST_DEBUG", QUEST_DEBUG_SCREEN },
};
#define VR_TEST_NUM_SCREENS	( sizeof( gVRTestScreens ) / sizeof( gVRTestScreens[0] ) )

static UINT32 Now( void )
{
	return( (UINT32)( (double)clock() * 1000.0 / CLOCKS_PER_SEC ) );
}

static void Log( const char* format, ... )
{
	if ( !gVRTest.pLog )
		return;

	va_list args;
	va_start( args, format );
	fprintf( gVRTest.pLog, "[%7u ms] ", Now() );
	vfprintf( gVRTest.pLog, format, args );
	fprintf( gVRTest.pLog, "\n" );
	va_end( args );
	fflush( gVRTest.pLog );
}

static std::string ScreenName( UINT32 uiScreen )
{
	for ( UINT32 i = 0; i < VR_TEST_NUM_SCREENS; ++i )
	{
		if ( gVRTestScreens[i].id == uiScreen )
			return( gVRTestScreens[i].name );
	}

	char number[16];
	sprintf( number, "%u", uiScreen );
	return( number );
}

static BOOLEAN ScreenFromName( const std::string& name, UINT32* puiScreen )
{
	for ( UINT32 i = 0; i < VR_TEST_NUM_SCREENS; ++i )
	{
		if ( _stricmp( gVRTestScreens[i].name, name.c_str() ) == 0 )
		{
			*puiScreen = gVRTestScreens[i].id;
			return( TRUE );
		}
	}
	return( FALSE );
}

// ---------------------------------------------------------------------------------------
// reading the script

static std::vector<std::string> SplitWords( const std::string& line, const char* separators )
{
	std::vector<std::string> words;
	size_t pos = 0;

	while ( pos < line.size() )
	{
		size_t start = line.find_first_not_of( separators, pos );
		if ( start == std::string::npos )
			break;
		size_t end = line.find_first_of( separators, start );
		if ( end == std::string::npos )
			end = line.size();
		words.push_back( line.substr( start, end - start ) );
		pos = end;
	}
	return( words );
}

static BOOLEAN Same( const std::string& word, const char* keyword )
{
	return( _stricmp( word.c_str(), keyword ) == 0 );
}

static BOOLEAN ParseKey( const std::string& word, VRTestStep* pStep )
{
	std::vector<std::string> parts = SplitWords( word, "+" );
	if ( parts.empty() || parts.size() > 2 )
		return( FALSE );

	pStep->uiModifier = 0;
	if ( parts.size() == 2 )
	{
		if ( Same( parts[0], "alt" ) )			pStep->uiModifier = ALT;
		else if ( Same( parts[0], "ctrl" ) )	pStep->uiModifier = CTRL;
		else if ( Same( parts[0], "shift" ) )	pStep->uiModifier = SHIFT;
		else return( FALSE );
	}

	const std::string& key = parts.back();
	static const struct { const char* name; UINT32 code; } named[] =
	{
		{ "ENTER", 0x0D }, { "ESC", 0x1B }, { "SPACE", 0x20 }, { "TAB", 0x09 },
		{ "LEFT", 0x25 }, { "UP", 0x26 }, { "RIGHT", 0x27 }, { "DOWN", 0x28 },
		{ "PLUS", 0xBB }, { "MINUS", 0xBD }, { "INSERT", 0x2D },
	};

	for ( UINT32 i = 0; i < sizeof( named ) / sizeof( named[0] ); ++i )
	{
		if ( Same( key, named[i].name ) )
		{
			pStep->uiKey = named[i].code;
			return( TRUE );
		}
	}

	if ( key.size() >= 2 && ( key[0] == 'F' || key[0] == 'f' ) )
	{
		INT32 number = atoi( key.c_str() + 1 );
		if ( number < 1 || number > 12 )
			return( FALSE );
		pStep->uiKey = (UINT32)( 0x6F + number );
		return( TRUE );
	}

	if ( key.size() == 1 && ( ( key[0] >= '0' && key[0] <= '9' ) || ( key[0] >= 'A' && key[0] <= 'Z' ) || ( key[0] >= 'a' && key[0] <= 'z' ) ) )
	{
		pStep->uiKey = (UINT32)toupper( key[0] );
		return( TRUE );
	}

	return( FALSE );
}

// Reads the state that starts at words[*pIndex] and moves *pIndex past it.
static BOOLEAN ParseState( const std::vector<std::string>& words, size_t* pIndex, VRTestStep* pStep )
{
	if ( *pIndex >= words.size() )
		return( FALSE );

	const std::string& word = words[ (*pIndex)++ ];

	if ( Same( word, "msgbox" ) )		{ pStep->state = VRSTATE_MSGBOX;	return( TRUE ); }
	if ( Same( word, "nomsgbox" ) )		{ pStep->state = VRSTATE_NOMSGBOX;	return( TRUE ); }
	if ( Same( word, "flying" ) )		{ pStep->state = VRSTATE_FLYING;	return( TRUE ); }
	if ( Same( word, "landed" ) )		{ pStep->state = VRSTATE_LANDED;	return( TRUE ); }
	if ( Same( word, "saveable" ) )		{ pStep->state = VRSTATE_SAVEABLE;	return( TRUE ); }
	if ( Same( word, "compressing" ) )	{ pStep->state = VRSTATE_COMPRESSING;	return( TRUE ); }
	if ( Same( word, "combat" ) )		{ pStep->state = VRSTATE_COMBAT;	return( TRUE ); }
	if ( Same( word, "ourturn" ) )		{ pStep->state = VRSTATE_OURTURN;	return( TRUE ); }
	if ( Same( word, "theirturn" ) )	{ pStep->state = VRSTATE_THEIRTURN;	return( TRUE ); }
	if ( Same( word, "notalk" ) )		{ pStep->state = VRSTATE_NOTALK;	return( TRUE ); }
	if ( Same( word, "nospeech" ) )		{ pStep->state = VRSTATE_NOSPEECH;	return( TRUE ); }

	if ( Same( word, "screen" ) && *pIndex < words.size() )
	{
		std::vector<std::string> names = SplitWords( words[ (*pIndex)++ ], "|" );
		pStep->state = VRSTATE_SCREEN;
		for ( size_t i = 0; i < names.size(); ++i )
		{
			UINT32 uiScreen = 0;
			if ( !ScreenFromName( names[i], &uiScreen ) )
				return( FALSE );
			pStep->screens.push_back( uiScreen );
		}
		return( !pStep->screens.empty() );
	}

	return( FALSE );
}

// Reads the optional "key <key>", "every <ms>" and "timeout <seconds>" parts at the end of a line.
static BOOLEAN ParseOptions( const std::vector<std::string>& words, size_t index, VRTestStep* pStep, BOOLEAN* pfHasKey )
{
	*pfHasKey = FALSE;

	while ( index < words.size() )
	{
		if ( index + 1 >= words.size() )
			return( FALSE );

		const std::string& name = words[index];
		const std::string& value = words[index + 1];

		if ( Same( name, "key" ) )
		{
			if ( !ParseKey( value, pStep ) )
				return( FALSE );
			*pfHasKey = TRUE;
		}
		else if ( Same( name, "every" ) )
			pStep->uiMilliseconds = (UINT32)atoi( value.c_str() );
		else if ( Same( name, "timeout" ) )
			pStep->uiTimeoutMs = (UINT32)atoi( value.c_str() ) * 1000;
		else
			return( FALSE );

		index += 2;
	}
	return( TRUE );
}

static BOOLEAN ParseLine( const std::string& line, INT32 iLine, VRTestStep* pStep )
{
	std::vector<std::string> words = SplitWords( line, " \t\r\n" );
	size_t index = 1;
	BOOLEAN fHasKey = FALSE;

	pStep->state = VRSTATE_SCREEN;
	pStep->uiKey = 0;
	pStep->uiModifier = 0;
	pStep->uiMilliseconds = VR_TEST_DEFAULT_EVERY_MS;
	pStep->uiTimeoutMs = VR_TEST_DEFAULT_TIMEOUT_MS;
	pStep->text = line;
	pStep->iLine = iLine;

	if ( Same( words[0], "wait" ) || Same( words[0], "try" ) )
	{
		pStep->kind = Same( words[0], "wait" ) ? VRSTEP_WAIT : VRSTEP_TRY;
		return( ParseState( words, &index, pStep ) && ParseOptions( words, index, pStep, &fHasKey ) && !fHasKey );
	}
	if ( Same( words[0], "until" ) )
	{
		pStep->kind = VRSTEP_UNTIL;
		return( ParseState( words, &index, pStep ) && ParseOptions( words, index, pStep, &fHasKey ) && fHasKey );
	}
	if ( Same( words[0], "if" ) )
	{
		pStep->kind = VRSTEP_IF;
		return( ParseState( words, &index, pStep ) && ParseOptions( words, index, pStep, &fHasKey ) && fHasKey );
	}
	if ( Same( words[0], "key" ) )
	{
		pStep->kind = VRSTEP_KEY;
		return( words.size() == 2 && ParseKey( words[1], pStep ) );
	}
	if ( Same( words[0], "warp" ) )
	{
		// one number, in uiMilliseconds: game minutes
		pStep->kind = VRSTEP_WARP;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds >= 1 && pStep->uiMilliseconds <= 7 * 24 * 60 );
	}
	if ( Same( words[0], "sleep" ) )
	{
		pStep->kind = VRSTEP_SLEEP;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( TRUE );
	}
	if ( Same( words[0], "report" ) )
	{
		pStep->kind = VRSTEP_REPORT;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "shot" ) )
	{
		pStep->kind = VRSTEP_SHOT;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		pStep->uiMilliseconds = VR_TEST_SHOT_HOLD_MS;
		return( words.size() == 2 );
	}
	if ( Same( words[0], "profiles" ) )
	{
		pStep->kind = VRSTEP_PROFILES;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "civs" ) )
	{
		pStep->kind = VRSTEP_CIVS;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "civhostile" ) || Same( words[0], "civfriendly" ) )
	{
		pStep->kind = Same( words[0], "civhostile" ) ? VRSTEP_CIVHOSTILE : VRSTEP_CIVFRIENDLY;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );	// the group number
		return( pStep->uiMilliseconds > 0 && pStep->uiMilliseconds < NUM_CIV_GROUPS );
	}
	if ( Same( words[0], "civmove" ) )
	{
		// civmove <group> <tile>: the group number goes into uiMilliseconds, the tile into uiKey
		pStep->kind = VRSTEP_CIVMOVE;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds < NUM_CIV_GROUPS && pStep->uiKey > 0 );
	}
	if ( Same( words[0], "vehicles" ) )
	{
		pStep->kind = VRSTEP_VEHICLES;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "board" ) || Same( words[0], "asleep" ) )
	{
		// board <profile> <vehicle> / asleep <profile> <0|1>: the profile goes into uiMilliseconds, the second number into uiKey
		pStep->kind = Same( words[0], "board" ) ? VRSTEP_BOARD : VRSTEP_ASLEEP;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = Same( words[2], "heli" ) ? VR_TEST_NO_VALUE : (UINT32)atoi( words[2].c_str() );	// "board <profile> heli": the helicopter
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "heli" ) )
	{
		pStep->kind = VRSTEP_HELI;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "helisetup" ) )
	{
		pStep->kind = VRSTEP_HELISETUP;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "files" ) )
	{
		pStep->kind = VRSTEP_FILES;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "helihome" ) )
	{
		pStep->kind = VRSTEP_HELIHOME;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "sectorowner" ) )
	{
		// sectorowner <column> <row> <how> / sectorowner helihome <how>: column and row go into the two low bytes
		// of uiModifier (0 for the helicopter's first sector), how into uiKey: 0 player, 1 enemy, 2 flag
		pStep->kind = VRSTEP_SECTOROWNER;
		const BOOLEAN fHome = ( words.size() == 3 && Same( words[1], "helihome" ) );
		if ( !fHome && words.size() != 4 )
			return( FALSE );
		const std::string& how = words[ fHome ? 2 : 3 ];
		if ( Same( how, "player" ) )
			pStep->uiKey = 0;
		else if ( Same( how, "enemy" ) )
			pStep->uiKey = 1;
		else if ( Same( how, "flag" ) )
			pStep->uiKey = 2;
		else
			return( FALSE );
		if ( fHome )
		{
			pStep->uiModifier = 0;
			return( TRUE );
		}
		UINT32 uiColumn = (UINT32)atoi( words[1].c_str() );
		UINT32 uiRow = (UINT32)atoi( words[2].c_str() );
		pStep->uiModifier = uiColumn | ( uiRow << 8 );
		return( uiColumn >= 1 && uiColumn <= 16 && uiRow >= 1 && uiRow <= 16 );
	}
	if ( Same( words[0], "heliair" ) || Same( words[0], "helibill" ) || Same( words[0], "pilotline" ) || Same( words[0], "pilotrules" ) )
	{
		// one number, in uiMilliseconds
		pStep->kind = Same( words[0], "heliair" ) ? VRSTEP_HELIAIR : ( Same( words[0], "helibill" ) ? VRSTEP_HELIBILL :
					  ( Same( words[0], "pilotline" ) ? VRSTEP_PILOTLINE : VRSTEP_PILOTRULES ) );
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( TRUE );
	}
	if ( Same( words[0], "helienter" ) )
	{
		// helienter <column> <row> <times>: column and row go into the two low bytes of uiModifier, the count into uiKey
		pStep->kind = VRSTEP_HELIENTER;
		if ( words.size() != 4 )
			return( FALSE );
		UINT32 uiColumn = (UINT32)atoi( words[1].c_str() );
		UINT32 uiRow = (UINT32)atoi( words[2].c_str() );
		pStep->uiModifier = uiColumn | ( uiRow << 8 );
		pStep->uiKey = (UINT32)atoi( words[3].c_str() );
		return( uiColumn >= 1 && uiColumn <= 16 && uiRow >= 1 && uiRow <= 16 && pStep->uiKey >= 1 && pStep->uiKey <= 200 );
	}
	if ( Same( words[0], "unboard" ) )
	{
		pStep->kind = VRSTEP_UNBOARD;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "trait" ) )
	{
		// trait <profile> <trait> <level>: the profile goes into uiMilliseconds, the trait into uiKey, the level into uiModifier
		pStep->kind = VRSTEP_TRAIT;
		if ( words.size() != 4 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		pStep->uiModifier = (UINT32)atoi( words[3].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES && pStep->uiKey > 0 && pStep->uiKey < 64 && pStep->uiModifier <= 2 );
	}
	if ( Same( words[0], "mines" ) )
	{
		pStep->kind = VRSTEP_MINES;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "door" ) )
	{
		// door <tile>: the tile goes into uiKey
		pStep->kind = VRSTEP_DOOR;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiKey = (UINT32)atoi( words[1].c_str() );
		return( TRUE );
	}
	if ( Same( words[0], "walk" ) || Same( words[0], "path" ) )
	{
		// walk <profile> <tile>, path <profile> <tile>: the profile goes into uiMilliseconds, the tile into uiKey
		pStep->kind = Same( words[0], "walk" ) ? VRSTEP_WALK : VRSTEP_PATH;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "bosslists" ) )
	{
		pStep->kind = VRSTEP_BOSSLISTS;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "bossdied" ) )
	{
		// bossdied <profile>: the profile goes into uiMilliseconds
		pStep->kind = VRSTEP_BOSSDIED;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "panels" ) )
	{
		// panels <profile>: the profile goes into uiMilliseconds
		pStep->kind = VRSTEP_PANELS;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "phosphorus" ) )
	{
		// phosphorus <item> [mark|unmark]: the item goes into uiMilliseconds; uiKey 1 to mark, 2 to unmark
		pStep->kind = VRSTEP_PHOSPHORUS;
		if ( words.size() != 2 && words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = 0;
		if ( words.size() == 3 )
		{
			if ( Same( words[2], "mark" ) )
				pStep->uiKey = 1;
			else if ( Same( words[2], "unmark" ) )
				pStep->uiKey = 2;
			else
				return( FALSE );
		}
		return( pStep->uiMilliseconds > 0 && pStep->uiMilliseconds < MAXITEMS );
	}
	if ( Same( words[0], "blastat" ) )
	{
		// blastat <profile> <item>: the profile goes into uiMilliseconds, the item into uiKey
		pStep->kind = VRSTEP_BLASTAT;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES && pStep->uiKey > 0 && pStep->uiKey < MAXITEMS );
	}
	if ( Same( words[0], "clearenemies" ) )
	{
		pStep->kind = VRSTEP_CLEARENEMIES;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "teamlines" ) )
	{
		pStep->kind = VRSTEP_TEAMLINES;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "spoken" ) )
	{
		pStep->kind = VRSTEP_SPOKEN;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "teamtalk" ) )
	{
		pStep->kind = VRSTEP_TEAMTALK;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "takemine" ) )
	{
		pStep->kind = VRSTEP_TAKEMINE;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "background" ) )
	{
		// background <profile> [<background>]: the profile goes into uiMilliseconds, the background into uiKey
		pStep->kind = VRSTEP_BACKGROUND;
		if ( words.size() != 2 && words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = ( words.size() == 3 ) ? (UINT32)atoi( words[2].c_str() ) : VR_TEST_NO_VALUE;
		return( pStep->uiMilliseconds < NUM_PROFILES && ( pStep->uiKey < NUM_BACKGROUND || pStep->uiKey == VR_TEST_NO_VALUE ) );
	}
	if ( Same( words[0], "backgrounduse" ) )
	{
		// backgrounduse <profile> [<other profile>]: the profiles go into uiMilliseconds and uiKey
		pStep->kind = VRSTEP_BACKGROUNDUSE;
		if ( words.size() != 2 && words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = ( words.size() == 3 ) ? (UINT32)atoi( words[2].c_str() ) : VR_TEST_NO_VALUE;
		return( pStep->uiMilliseconds < NUM_PROFILES && ( pStep->uiKey < NUM_PROFILES || pStep->uiKey == VR_TEST_NO_VALUE ) );
	}
	if ( Same( words[0], "staff" ) )
	{
		// staff <profile> <facility type>: the profile goes into uiMilliseconds, the facility type into uiKey
		pStep->kind = VRSTEP_STAFF;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES && pStep->uiKey > 0 && pStep->uiKey < MAX_NUM_FACILITY_TYPES );
	}
	if ( Same( words[0], "voices" ) )
	{
		pStep->kind = VRSTEP_VOICES;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "taunt" ) )
	{
		// taunt army | militia | <group>: 1000, 1001 or the group number goes into uiMilliseconds
		pStep->kind = VRSTEP_TAUNT;
		if ( words.size() != 2 && words.size() != 3 )
			return( FALSE );
		pStep->text = ( words.size() == 3 ) ? words[2] : "";	// "woman", "friendly", "personalities", "written", "killexplosion" or "place"
		if ( pStep->text != "" && !Same( pStep->text, "woman" ) && !Same( pStep->text, "friendly" ) && !Same( pStep->text, "personalities" ) &&
			!Same( pStep->text, "killexplosion" ) &&
			!Same( pStep->text, "written" ) && !( Same( pStep->text, "place" ) && Same( words[1], "militia" ) ) )
			return( FALSE );
		if ( Same( words[1], "army" ) )
			pStep->uiMilliseconds = 1000;
		else if ( Same( words[1], "militia" ) )
			pStep->uiMilliseconds = 1001;
		else
			pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds >= 1000 || ( pStep->uiMilliseconds > 0 && pStep->uiMilliseconds < NUM_CIV_GROUPS ) );
	}
	if ( Same( words[0], "intoroom" ) )
	{
		// intoroom <profile> <group>: the profile goes into uiMilliseconds, the group into uiKey
		pStep->kind = VRSTEP_INTOROOM;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES && pStep->uiKey > 0 && pStep->uiKey < NUM_CIV_GROUPS );
	}
	if ( Same( words[0], "covert" ) || Same( words[0], "doormess" ) )
	{
		pStep->kind = Same( words[0], "covert" ) ? VRSTEP_COVERT : VRSTEP_DOORMESS;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "blowwall" ) )
	{
		pStep->kind = VRSTEP_BLOWWALL;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds > 0 && pStep->uiMilliseconds < MAXITEMS );
	}
	if ( Same( words[0], "questmap" ) )
	{
		pStep->kind = VRSTEP_QUESTMAP;
		pStep->text = ( words.size() == 2 ) ? words[1] : "";
		return( words.size() == 2 );
	}
	if ( Same( words[0], "npcquests" ) || Same( words[0], "questtext" ) )
	{
		// the profile or quest number goes into uiMilliseconds
		pStep->kind = Same( words[0], "npcquests" ) ? VRSTEP_NPCQUESTS : VRSTEP_QUESTTEXT;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < ( pStep->kind == VRSTEP_NPCQUESTS ? (UINT32)NUM_PROFILES : (UINT32)MAX_QUESTS ) );
	}
	if ( Same( words[0], "quest" ) )
	{
		// quest <number> start|end: the number goes into uiMilliseconds, 1 for start or 0 for end into uiKey
		pStep->kind = VRSTEP_QUEST;
		if ( words.size() != 3 || ( !Same( words[2], "start" ) && !Same( words[2], "end" ) ) )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = Same( words[2], "start" ) ? 1 : 0;
		return( pStep->uiMilliseconds < MAX_QUESTS );
	}
	if ( Same( words[0], "npcrecord" ) || Same( words[0], "npcaction" ) || Same( words[0], "move" ) )
	{
		// two numbers: the profile goes into uiMilliseconds; the record, action code or tile into uiKey
		pStep->kind = Same( words[0], "npcrecord" ) ? VRSTEP_NPCRECORD : ( Same( words[0], "npcaction" ) ? VRSTEP_NPCACTION : VRSTEP_MOVE );
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "address" ) )
	{
		// two profiles: the character goes into uiMilliseconds, the merc into uiKey
		pStep->kind = VRSTEP_ADDRESS;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES && pStep->uiKey < NUM_PROFILES );
	}
	if ( Same( words[0], "recruit" ) )
	{
		// one number, in uiMilliseconds: the profile
		pStep->kind = VRSTEP_RECRUIT;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "escort" ) || Same( words[0], "fact" ) || Same( words[0], "npcsaid" ) || Same( words[0], "kill" ) )
	{
		// one number, in uiMilliseconds: the profile, or the fact
		pStep->kind = Same( words[0], "escort" ) ? VRSTEP_ESCORT : ( Same( words[0], "fact" ) ? VRSTEP_FACT : ( Same( words[0], "npcsaid" ) ? VRSTEP_NPCSAID : VRSTEP_KILL ) );
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < ( pStep->kind == VRSTEP_FACT ? (UINT32)NUM_FACTS : (UINT32)NUM_PROFILES ) );
	}
	if ( Same( words[0], "checkhour" ) || Same( words[0], "hourly" ) || Same( words[0], "emails" ) )
	{
		pStep->kind = Same( words[0], "checkhour" ) ? VRSTEP_CHECKHOUR : ( Same( words[0], "hourly" ) ? VRSTEP_HOURLY : VRSTEP_EMAILS );
		return( words.size() == 1 );
	}
	if ( Same( words[0], "civlist" ) || Same( words[0], "morning" ) )
	{
		pStep->kind = Same( words[0], "civlist" ) ? VRSTEP_CIVLIST : VRSTEP_MORNING;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "givemoney" ) || Same( words[0], "converse" ) )
	{
		// two numbers: the profile goes into uiMilliseconds; the sum or the approach into uiKey
		pStep->kind = Same( words[0], "givemoney" ) ? VRSTEP_GIVEMONEY : VRSTEP_CONVERSE;
		// converse may name the merc who talks as a third number, which goes into uiModifier
		const BOOLEAN fNamesTalker = ( pStep->kind == VRSTEP_CONVERSE && words.size() == 4 );
		if ( words.size() != 3 && !fNamesTalker )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		pStep->uiModifier = fNamesTalker ? (UINT32)atoi( words[3].c_str() ) : VR_TEST_NO_VALUE;
		return( pStep->uiMilliseconds < NUM_PROFILES && ( !fNamesTalker || pStep->uiModifier < NUM_PROFILES ) );
	}
	if ( Same( words[0], "victory" ) || Same( words[0], "dealervalue" ) || Same( words[0], "setfact" ) )
	{
		// two numbers: sector column and row / dealer and item / fact and value
		pStep->kind = Same( words[0], "victory" ) ? VRSTEP_VICTORY : ( Same( words[0], "dealervalue" ) ? VRSTEP_DEALERVALUE : VRSTEP_SETFACT );
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		if ( pStep->kind == VRSTEP_VICTORY )
			return( pStep->uiMilliseconds >= 1 && pStep->uiMilliseconds <= 16 && pStep->uiKey >= 1 && pStep->uiKey <= 16 );
		if ( pStep->kind == VRSTEP_DEALERVALUE )
			return( pStep->uiMilliseconds < NUM_ARMS_DEALERS && pStep->uiKey < MAXITEMS );
		return( pStep->uiMilliseconds < NUM_FACTS && pStep->uiKey <= 1 );
	}
	if ( Same( words[0], "shop" ) || Same( words[0], "profiledead" ) || Same( words[0], "mayuse" ) )
	{
		// one number, in uiMilliseconds: the profile
		pStep->kind = Same( words[0], "shop" ) ? VRSTEP_SHOP : ( Same( words[0], "profiledead" ) ? VRSTEP_PROFILEDEAD : VRSTEP_MAYUSE );
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "morris" ) )
	{
		pStep->kind = VRSTEP_MORRIS;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "hitat" ) )
	{
		// the tile in uiMilliseconds, the life the wound takes in uiKey
		pStep->kind = VRSTEP_HITAT;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiKey > 0 && pStep->uiKey <= 500 );
	}
	if ( Same( words[0], "whereis" ) )
	{
		// one number, in uiMilliseconds: the profile
		pStep->kind = VRSTEP_WHEREIS;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "leaks" ) )
	{
		// two numbers: the frequency goes into uiMilliseconds, the maximum progress into uiKey
		pStep->kind = VRSTEP_LEAKS;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds <= 100 && pStep->uiKey <= 100 );
	}
	if ( Same( words[0], "special" ) || Same( words[0], "attack" ) )
	{
		// one number, in uiMilliseconds: the profile
		pStep->kind = Same( words[0], "special" ) ? VRSTEP_SPECIAL : VRSTEP_ATTACK;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "saveslot" ) )
	{
		// saveslot <slot> <description...>: the slot number (SaveGame<slot>.sav), then the words shown on the load screen
		pStep->kind = VRSTEP_SAVESLOT;
		pStep->uiMilliseconds = ( words.size() >= 2 ) ? (UINT32)atoi( words[1].c_str() ) : 0;
		pStep->text.clear();
		for ( size_t uiWord = 2; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 2 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 3 && pStep->uiMilliseconds >= 1 && pStep->uiMilliseconds <= 18 );
	}
	if ( Same( words[0], "quicksave" ) )
	{
		pStep->kind = VRSTEP_QUICKSAVE;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "startbutton" ) )
	{
		pStep->kind = VRSTEP_STARTBUTTON;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "sightings" ) )
	{
		pStep->kind = VRSTEP_SIGHTINGS;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "dealers" ) )
	{
		pStep->kind = VRSTEP_DEALERS;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "townloyalty" ) )
	{
		// townloyalty <profile> [<percent>]: the profile goes into uiMilliseconds, the rating into uiKey
		pStep->kind = VRSTEP_TOWNLOYALTY;
		if ( words.size() != 2 && words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = ( words.size() == 3 ) ? (UINT32)atoi( words[2].c_str() ) : VR_TEST_NO_VALUE;
		return( pStep->uiMilliseconds < NUM_PROFILES && ( pStep->uiKey <= 100 || pStep->uiKey == VR_TEST_NO_VALUE ) );
	}
	if ( Same( words[0], "place" ) )
	{
		// place <profile> <column> <row> <tile>: the profile goes into uiMilliseconds, the tile into uiKey,
		// column and row into the two low bytes of uiModifier
		pStep->kind = VRSTEP_PLACE;
		if ( words.size() != 5 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		UINT32 uiColumn = (UINT32)atoi( words[2].c_str() );
		UINT32 uiRow = (UINT32)atoi( words[3].c_str() );
		pStep->uiKey = (UINT32)atoi( words[4].c_str() );
		pStep->uiModifier = uiColumn | ( uiRow << 8 );
		return( pStep->uiMilliseconds < NUM_PROFILES && uiColumn >= 1 && uiColumn <= 16 && uiRow >= 1 && uiRow <= 16 && pStep->uiKey > 0 );
	}
	if ( Same( words[0], "npcevents" ) )
	{
		pStep->kind = VRSTEP_NPCEVENTS;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "owners" ) || Same( words[0], "armyelite" ) )
	{
		pStep->kind = Same( words[0], "owners" ) ? VRSTEP_OWNERS : VRSTEP_ARMYELITE;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "placements" ) )
	{
		pStep->kind = VRSTEP_PLACEMENTS;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "talkfacts" ) || Same( words[0], "talknear" ) )
	{
		// talkfacts <character> <talker> / talknear <who> <talker>: the first goes into uiMilliseconds, the one talking into uiKey
		pStep->kind = Same( words[0], "talkfacts" ) ? VRSTEP_TALKFACTS : VRSTEP_TALKNEAR;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES && pStep->uiKey < NUM_PROFILES );
	}
	if ( Same( words[0], "buddy" ) )
	{
		// buddy <profile> <place> <buddy>: the profile goes into uiMilliseconds, the place into uiModifier, the buddy into uiKey
		pStep->kind = VRSTEP_BUDDY;
		if ( words.size() != 4 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiModifier = (UINT32)atoi( words[2].c_str() );
		pStep->uiKey = (UINT32)atoi( words[3].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES && pStep->uiModifier < 5 && pStep->uiKey < NUM_PROFILES );
	}
	if ( Same( words[0], "historytext" ) || Same( words[0], "teamturn" ) )
	{
		// one number, in uiMilliseconds: the history code, or the team
		pStep->kind = Same( words[0], "historytext" ) ? VRSTEP_HISTORYTEXT : VRSTEP_TEAMTURN;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds <= 255 );
	}
	if ( Same( words[0], "hand" ) )
	{
		// the profile goes into uiMilliseconds, the item into uiKey, the number of attached items into uiModifier and
		// the attached items themselves, in their order, into text
		pStep->kind = VRSTEP_HAND;
		if ( words.size() < 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		pStep->uiModifier = (UINT32)( words.size() - 3 );
		pStep->text.clear();
		for ( size_t uiWord = 3; uiWord < words.size(); ++uiWord )
		{
			const INT32 iAttached = atoi( words[ uiWord ].c_str() );
			if ( iAttached <= 0 || iAttached >= MAXITEMS )
				return( FALSE );
			pStep->text += ( uiWord > 3 ? " " : "" ) + words[ uiWord ];
		}
		return( pStep->uiMilliseconds < NUM_PROFILES && pStep->uiKey > 0 && pStep->uiKey < MAXITEMS );
	}
	if ( Same( words[0], "photo" ) )
	{
		// the profile goes into uiMilliseconds, the tile into uiKey
		pStep->kind = VRSTEP_PHOTO;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "sandbag" ) )
	{
		// the profile goes into uiMilliseconds, shovel or not into uiKey, the pile into uiModifier
		pStep->kind = VRSTEP_SANDBAG;
		if ( words.size() != 4 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		pStep->uiModifier = (UINT32)atoi( words[3].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "sweep" ) )
	{
		// what follows the word is read when the step runs (VRSweepTest)
		pStep->kind = VRSTEP_SWEEP;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "armyhelis" ) )
	{
		// what follows the word is read when the step runs (VREnemyHeliTest)
		pStep->kind = VRSTEP_ARMYHELIS;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "office" ) )
	{
		// what follows the word is read when the step runs (VRCommandOfficeTest)
		pStep->kind = VRSTEP_OFFICE;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "computer" ) )
	{
		// what follows the word is read when the step runs (VRComputerTest)
		pStep->kind = VRSTEP_COMPUTER;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "sectorval" ) )
	{
		// what follows the word is read when the step runs (VRSectorTest)
		pStep->kind = VRSTEP_SECTORVAL;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "minievent" ) )
	{
		// what follows the word is read when the step runs (VRMiniEventTest)
		pStep->kind = VRSTEP_MINIEVENT;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "oldsave" ) )
	{
		// what follows the word is read when the step runs (VROldSaveTest.h)
		pStep->kind = VRSTEP_OLDSAVE;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "gunpicture" ) )
	{
		// what follows the word is read when the step runs (VRGunPictures)
		pStep->kind = VRSTEP_GUNPICTURE;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "unseen" ) )
	{
		// what follows the word is read when the step runs (VRUnseenTest)
		pStep->kind = VRSTEP_UNSEEN;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "ported" ) )
	{
		// what follows the word is read when the step runs (VRPortedTest)
		pStep->kind = VRSTEP_PORTED;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "bubba" ) )
	{
		// what follows the word is read when the step runs (VRBubbaTest)
		pStep->kind = VRSTEP_BUBBA;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "missing" ) )
	{
		// what follows the word is read when the step runs (VRMissingTest)
		pStep->kind = VRSTEP_MISSING;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "vehiclelist" ) )
	{
		// what follows the word is read when the step runs (VRVehicleListTest)
		pStep->kind = VRSTEP_VEHICLELIST;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "militia" ) )
	{
		// what follows the word is read when the step runs (VRMilitiaTest)
		pStep->kind = VRSTEP_MILITIA;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "commontiles" ) )
	{
		// the profile goes into uiMilliseconds, "keep" into uiKey
		pStep->kind = VRSTEP_COMMONTILES;
		if ( words.size() != 2 && !( words.size() == 3 && Same( words[2], "keep" ) ) )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = ( words.size() == 3 );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "samterminal" ) )
	{
		// samterminal | samterminal look | samterminal repair | samterminal blast <item> | samterminal hack <skill>:
		// the word goes into text, the item or the skill into uiKey
		pStep->kind = VRSTEP_SAMTERMINAL;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		pStep->uiKey = ( words.size() > 2 ) ? (UINT32)atoi( words[2].c_str() ) : 0;
		if ( words.size() == 1 || ( words.size() == 2 && ( Same( words[1], "look" ) || Same( words[1], "repair" ) ) ) )
			return( TRUE );
		if ( words.size() == 3 && Same( words[1], "hack" ) )
			return( pStep->uiKey <= 200 );
		return( words.size() == 3 && Same( words[1], "blast" ) && pStep->uiKey > 0 && pStep->uiKey < MAXITEMS );
	}
	if ( Same( words[0], "snitch" ) )
	{
		// snitch table | snitch pick <voice> <line> <times> | snitch say <merc> <voice> <line> <target> [<target2>]:
		// the words after "snitch" go into text, VRSnitchTest reads them
		pStep->kind = VRSTEP_SNITCH;
		pStep->text.clear();
		for ( size_t i = 1; i < words.size(); ++i )
			pStep->text += ( i > 1 ? " " : "" ) + words[i];
		if ( words.size() == 2 && Same( words[1], "table" ) )
			return( TRUE );
		if ( words.size() == 5 && Same( words[1], "pick" ) )
			return( TRUE );
		return( ( words.size() == 6 || words.size() == 7 ) && Same( words[1], "say" ) );
	}
	if ( Same( words[0], "sandbags" ) )
	{
		pStep->kind = VRSTEP_SANDBAGS;
		if ( words.size() != 2 && words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->text = ( words.size() > 2 ) ? words[2] : "";
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "overview" ) )
	{
		// on or off, in uiKey
		pStep->kind = VRSTEP_OVERVIEW;
		if ( words.size() != 2 || ( !Same( words[1], "on" ) && !Same( words[1], "off" ) ) )
			return( FALSE );
		pStep->uiKey = Same( words[1], "on" ) ? 1 : 0;
		return( TRUE );
	}
	if ( Same( words[0], "arrival" ) )
	{
		pStep->kind = VRSTEP_ARRIVAL;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "intel" ) )
	{
		pStep->kind = VRSTEP_INTEL;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() <= 2 );
	}
	if ( Same( words[0], "upload" ) || Same( words[0], "buyintel" ) )
	{
		// the photo fact or the offer goes into uiMilliseconds
		pStep->kind = Same( words[0], "upload" ) ? VRSTEP_UPLOAD : VRSTEP_BUYINTEL;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = Same( words[1], "all" ) ? (UINT32)-1 : (UINT32)atoi( words[1].c_str() );
		return( TRUE );
	}
	if ( Same( words[0], "ris" ) )
	{
		// what follows the word is read when the step runs (VRIntel)
		pStep->kind = VRSTEP_RIS;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() == 2 || words.size() == 3 );
	}
	if ( Same( words[0], "enemyheli" ) )
	{
		// the column goes into uiMilliseconds, the row into uiKey
		pStep->kind = VRSTEP_ENEMYHELI;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds >= 1 && pStep->uiMilliseconds <= 16 && pStep->uiKey >= 1 && pStep->uiKey <= 16 );
	}
	if ( Same( words[0], "movesee" ) )
	{
		// two profiles: who is moved goes into uiMilliseconds, whom he is to see into uiKey; the nearest and farthest
		// distance (2 and 5 unless given) into uiModifier as nearest * 100 + farthest
		pStep->kind = VRSTEP_MOVESEE;
		if ( words.size() != 3 && words.size() != 5 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		INT32 iNearest = 2, iFarthest = 5;
		if ( words.size() == 5 )
		{
			iNearest = atoi( words[3].c_str() );
			iFarthest = atoi( words[4].c_str() );
		}
		if ( iNearest < 1 || iFarthest < iNearest || iFarthest > 30 )
			return( FALSE );
		pStep->uiModifier = (UINT32)( iNearest * 100 + iFarthest );
		return( pStep->uiMilliseconds < NUM_PROFILES && pStep->uiKey < NUM_PROFILES );
	}
	if ( Same( words[0], "growth" ) )
	{
		// growth <profile> [<rolls>]: the profile goes into uiMilliseconds, the rolls into uiKey
		pStep->kind = VRSTEP_GROWTH;
		if ( words.size() != 2 && words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = ( words.size() == 3 ) ? (UINT32)atoi( words[2].c_str() ) : 20000;
		return( pStep->uiMilliseconds < NUM_PROFILES && pStep->uiKey > 0 && pStep->uiKey <= 1000000 );
	}
	if ( Same( words[0], "traitvalues" ) )
	{
		pStep->kind = VRSTEP_TRAITVALUES;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "itemfeatures" ) )
	{
		pStep->kind = VRSTEP_ITEMFEATURES;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiKey = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiKey < MAXITEMS );
	}
	if ( Same( words[0], "enemyhelis" ) )
	{
		pStep->kind = VRSTEP_ENEMYHELIS;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "manpads" ) )
	{
		pStep->kind = VRSTEP_MANPADS;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( TRUE );
	}
	if ( Same( words[0], "lua" ) )
	{
		// the chunk is the rest of the line, read from the text when the step runs
		pStep->kind = VRSTEP_LUA;
		return( words.size() >= 2 );
	}
	if ( Same( words[0], "drugsenses" ) )
	{
		pStep->kind = VRSTEP_DRUGSENSES;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "drugstate" ) )
	{
		pStep->kind = VRSTEP_DRUGSTATE;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "druglater" ) )
	{
		// the profile goes into uiMilliseconds; the rest is read again from the text when the step runs
		pStep->kind = VRSTEP_DRUGLATER;
		if ( words.size() != 7 || ( !Same( words[2], "effect" ) && !Same( words[2], "disability" ) ) )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "drugdata" ) )
	{
		pStep->kind = VRSTEP_DRUGDATA;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds < NEW_DRUGS_MAX );
	}
	if ( Same( words[0], "drugturns" ) )
	{
		// two numbers: the profile goes into uiMilliseconds, the turns into uiKey
		pStep->kind = VRSTEP_DRUGTURNS;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES && pStep->uiKey <= 1000 );
	}
	if ( Same( words[0], "consume" ) )
	{
		// two numbers: the profile goes into uiMilliseconds, the item into uiKey; "asks" (kept in text): he may refuse
		pStep->kind = VRSTEP_CONSUME;
		if ( words.size() != 3 && !( words.size() == 4 && Same( words[3], "asks" ) ) )
			return( FALSE );
		pStep->text = ( words.size() == 4 ) ? "asks" : "";
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds < NUM_PROFILES && pStep->uiKey > 0 && pStep->uiKey < MAXITEMS );
	}
	if ( Same( words[0], "merge" ) )
	{
		// two numbers: the first item goes into uiMilliseconds, the second into uiKey
		pStep->kind = VRSTEP_MERGE;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		return( pStep->uiMilliseconds > 0 && pStep->uiMilliseconds < MAXITEMS && pStep->uiKey > 0 && pStep->uiKey < MAXITEMS );
	}
	if ( Same( words[0], "drink" ) || Same( words[0], "drinkhours" ) || Same( words[0], "swapstate" ) )
	{
		// one number, in uiMilliseconds: the profile, or how many hours
		pStep->kind = Same( words[0], "drink" ) ? VRSTEP_DRINK : ( Same( words[0], "drinkhours" ) ? VRSTEP_DRINKHOURS : VRSTEP_SWAPSTATE );
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->kind == VRSTEP_DRINKHOURS ? ( pStep->uiMilliseconds >= 1 && pStep->uiMilliseconds <= 200 ) : ( pStep->uiMilliseconds < NUM_PROFILES ) );
	}
	if ( Same( words[0], "npcevent" ) )
	{
		// one number, in uiMilliseconds: the event
		pStep->kind = VRSTEP_NPCEVENT;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( TRUE );
	}
	if ( Same( words[0], "patient" ) || Same( words[0], "handover" ) )
	{
		// two numbers: the profile goes into uiMilliseconds; the merc's life or the sum into uiKey
		pStep->kind = Same( words[0], "patient" ) ? VRSTEP_PATIENT : VRSTEP_HANDOVER;
		if ( words.size() != 3 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		pStep->uiKey = (UINT32)atoi( words[2].c_str() );
		if ( pStep->kind == VRSTEP_PATIENT && ( pStep->uiKey < OKLIFE || pStep->uiKey > 100 ) )
			return( FALSE );
		return( pStep->uiMilliseconds < NUM_PROFILES );
	}
	if ( Same( words[0], "asd" ) )
	{
		// the enemy's strategic deployment (Strategic/ASD.cpp): in uiKey what to do (0 report, 1 unlock, 2 stock,
		// 3 buy, 4 drive); for "stock" the jeeps, tanks and robots go into uiMilliseconds as jeeps * 10000 +
		// tanks * 100 + robots, for "drive" on or off as 1 or 0
		pStep->kind = VRSTEP_ASD;
		if ( words.size() == 1 || ( words.size() == 2 && Same( words[1], "report" ) ) )
			pStep->uiKey = 0;
		else if ( words.size() == 2 && Same( words[1], "unlock" ) )
			pStep->uiKey = 1;
		else if ( words.size() == 5 && Same( words[1], "stock" ) )
		{
			const INT32 iJeeps = atoi( words[2].c_str() ), iTanks = atoi( words[3].c_str() ), iRobots = atoi( words[4].c_str() );
			if ( iJeeps < 0 || iJeeps > 99 || iTanks < 0 || iTanks > 99 || iRobots < 0 || iRobots > 99 )
				return( FALSE );
			pStep->uiKey = 2;
			pStep->uiMilliseconds = (UINT32)( iJeeps * 10000 + iTanks * 100 + iRobots );
		}
		else if ( words.size() == 2 && Same( words[1], "buy" ) )
			pStep->uiKey = 3;
		else if ( words.size() == 3 && Same( words[1], "drive" ) && ( Same( words[2], "on" ) || Same( words[2], "off" ) ) )
		{
			pStep->uiKey = 4;
			pStep->uiMilliseconds = Same( words[2], "on" ) ? 1 : 0;
		}
		else
			return( FALSE );
		return( TRUE );
	}
	if ( Same( words[0], "asdgroup" ) )
	{
		// the sector the group leaves from: column in uiMilliseconds; its row * 100 + the group's size in uiKey
		pStep->kind = VRSTEP_ASDGROUP;
		if ( words.size() != 4 )
			return( FALSE );
		const INT32 iColumn = atoi( words[1].c_str() ), iRow = atoi( words[2].c_str() ), iSize = atoi( words[3].c_str() );
		if ( iColumn < 1 || iColumn > 16 || iRow < 1 || iRow > 16 || iSize < 1 || iSize > 32 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)iColumn;
		pStep->uiKey = (UINT32)( iRow * 100 + iSize );
		return( TRUE );
	}
	if ( Same( words[0], "asdarrive" ) )
	{
		// one number, in uiMilliseconds: the most game minutes to wait
		pStep->kind = VRSTEP_ASDARRIVE;
		if ( words.size() != 2 )
			return( FALSE );
		pStep->uiMilliseconds = (UINT32)atoi( words[1].c_str() );
		return( pStep->uiMilliseconds >= 5 && pStep->uiMilliseconds <= 24 * 60 );
	}
	if ( Same( words[0], "autoresolvedone" ) )
	{
		pStep->kind = VRSTEP_AUTORESOLVEDONE;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "enemyunits" ) )
	{
		pStep->kind = VRSTEP_ENEMYUNITS;
		return( words.size() == 1 );
	}
	if ( Same( words[0], "garrison" ) )
	{
		// troops in uiKey, tanks * 100 + jeeps in uiMilliseconds
		pStep->kind = VRSTEP_GARRISON;
		if ( words.size() != 4 )
			return( FALSE );
		const INT32 iTroops = atoi( words[1].c_str() ), iTanks = atoi( words[2].c_str() ), iJeeps = atoi( words[3].c_str() );
		if ( iTroops < 0 || iTroops > 64 || iTanks < 0 || iTanks > 9 || iJeeps < 0 || iJeeps > 9 || iTroops + iTanks + iJeeps == 0 )
			return( FALSE );
		pStep->uiKey = (UINT32)iTroops;
		pStep->uiMilliseconds = (UINT32)( iTanks * 100 + iJeeps );
		return( TRUE );
	}
	if ( Same( words[0], "convoy" ) )
	{
		// what to do in uiKey (0 report, 1 send, 2 watch, 3 loot, 4 kill, 5 floor, 6 progress); its number in uiMilliseconds
		pStep->kind = VRSTEP_CONVOY;
		pStep->uiMilliseconds = VR_TEST_NO_VALUE;
		if ( words.size() == 1 || ( words.size() == 2 && Same( words[1], "report" ) ) )
			pStep->uiKey = 0;
		else if ( Same( words[1], "send" ) && ( words.size() == 2 || words.size() == 4 ) )
		{
			pStep->uiKey = 1;
			if ( words.size() == 4 )
			{
				const INT32 iColumn = atoi( words[2].c_str() ), iRow = atoi( words[3].c_str() );
				if ( iColumn < 1 || iColumn > 16 || iRow < 1 || iRow > 16 )
					return( FALSE );
				pStep->uiMilliseconds = (UINT32)SECTOR( iColumn, iRow );
			}
		}
		else if ( Same( words[1], "watch" ) && words.size() == 3 )
		{
			pStep->uiKey = 2;
			pStep->uiMilliseconds = (UINT32)atoi( words[2].c_str() );
			return( pStep->uiMilliseconds >= 5 && pStep->uiMilliseconds <= 14 * 24 * 60 );
		}
		else if ( Same( words[1], "loot" ) && words.size() == 2 )
			pStep->uiKey = 3;
		else if ( Same( words[1], "kill" ) && words.size() == 2 )
			pStep->uiKey = 4;
		else if ( Same( words[1], "floor" ) && words.size() == 2 )
			pStep->uiKey = 5;
		else if ( Same( words[1], "progress" ) && words.size() == 3 )
		{
			pStep->uiKey = 6;
			pStep->uiMilliseconds = (UINT32)atoi( words[2].c_str() );
			return( pStep->uiMilliseconds <= 100 );
		}
		else if ( Same( words[1], "lootprogress" ) && words.size() == 3 )
		{
			pStep->uiKey = 7;
			pStep->uiMilliseconds = (UINT32)atoi( words[2].c_str() );
			return( pStep->uiMilliseconds <= 100 );
		}
		else
			return( FALSE );
		return( TRUE );
	}
	if ( Same( words[0], "viewzoom" ) )
	{
		// what follows the word is read when the step runs (VRZoomTest)
		pStep->kind = VRSTEP_VIEWZOOM;
		pStep->text = ( words.size() > 1 ) ? words[1] : "";
		return( words.size() == 2 );
	}
	if ( Same( words[0], "viewdrag" ) )
	{
		// the numbers are read when the step runs (VRViewDragTest)
		pStep->kind = VRSTEP_VIEWDRAG;
		pStep->text.clear();
		for ( size_t uiWord = 1; uiWord < words.size(); ++uiWord )
			pStep->text += ( uiWord > 1 ? " " : "" ) + words[ uiWord ];
		return( words.size() == 3 || words.size() == 5 );
	}
	if ( Same( words[0], "quit" ) )
	{
		pStep->kind = VRSTEP_QUIT;
		return( words.size() == 1 );
	}

	return( FALSE );
}

// Returns FALSE if the script cannot be read or holds a line the driver does not understand.
static BOOLEAN LoadScript( const char* pFileName )
{
	FILE* pFile = fopen( pFileName, "r" );
	if ( !pFile )
	{
		Log( "FAIL cannot open the script %s", pFileName );
		return( FALSE );
	}

	char buffer[512];
	INT32 iLine = 0;
	BOOLEAN fOk = TRUE;

	while ( fgets( buffer, sizeof( buffer ), pFile ) )
	{
		++iLine;
		std::string line( buffer );
		size_t start = line.find_first_not_of( " \t\r\n" );
		if ( start == std::string::npos || line[start] == '#' )
			continue;
		size_t end = line.find_last_not_of( " \t\r\n" );
		line = line.substr( start, end - start + 1 );

		VRTestStep step;
		if ( !ParseLine( line, iLine, &step ) )
		{
			Log( "FAIL script line %d not understood: %s", iLine, line.c_str() );
			fOk = FALSE;
			continue;
		}
		gVRTest.steps.push_back( step );
	}

	fclose( pFile );
	return( fOk );
}

// ---------------------------------------------------------------------------------------
// looking at the game

static BOOLEAN StateHolds( const VRTestStep& step )
{
	switch ( step.state )
	{
		case VRSTATE_SCREEN:
			if ( guiPendingScreen != NO_PENDING_SCREEN )
				return( FALSE );
			for ( size_t i = 0; i < step.screens.size(); ++i )
			{
				if ( step.screens[i] == guiCurrentScreen )
					return( TRUE );
			}
			return( FALSE );

		case VRSTATE_MSGBOX:
			return( gfInMsgBox );

		case VRSTATE_NOMSGBOX:
			return( !gfInMsgBox );

		case VRSTATE_FLYING:
			return( gfHandleHeli );

		case VRSTATE_LANDED:
			return( guiCurrentScreen == GAME_SCREEN && gVRTest.fHeliHappened && !gfHandleHeli );

		case VRSTATE_SAVEABLE:
			return( ( guiCurrentScreen == GAME_SCREEN || guiCurrentScreen == MAP_SCREEN ) && CanGameBeSaved() );

		case VRSTATE_COMPRESSING:
			return( IsTimeCompressionOn() );

		case VRSTATE_COMBAT:
			return( guiCurrentScreen == GAME_SCREEN && ( gTacticalStatus.uiFlags & INCOMBAT ) != 0 );

		case VRSTATE_OURTURN:
			return( guiCurrentScreen == GAME_SCREEN && ( gTacticalStatus.uiFlags & INCOMBAT ) != 0 &&
					( gTacticalStatus.uiFlags & TURNBASED ) != 0 && gTacticalStatus.ubCurrentTeam == gbPlayerNum );

		case VRSTATE_THEIRTURN:
			return( guiCurrentScreen == GAME_SCREEN && ( gTacticalStatus.uiFlags & INCOMBAT ) != 0 &&
					( gTacticalStatus.uiFlags & TURNBASED ) != 0 && gTacticalStatus.ubCurrentTeam != gbPlayerNum );

		case VRSTATE_NOTALK:
			return( !gfInTalkPanel && !gfInMsgBox );
		case VRSTATE_NOSPEECH:
			return( !DialogueActive() && DialogueQueueIsEmpty() );
	}
	return( FALSE );
}

static void WriteReport( const char* pLabel )
{
	INT32 iEmails = 0;
	BOOLEAN fMercIntro = FALSE;
	for ( EmailPtr pEmail = pEmailList; pEmail; pEmail = pEmail->Next )
	{
		++iEmails;
		if ( pEmail->usOffset == MERC_INTRO )
			fMercIntro = TRUE;
	}

	BOOLEAN fAimBookmark = FALSE;
	for ( INT32 i = 0; i < MAX_BOOKMARKS && LaptopSaveInfo.iBookMarkList[i] != -1; ++i )
	{
		if ( LaptopSaveInfo.iBookMarkList[i] == AIM_BOOKMARK )
			fAimBookmark = TRUE;
	}

	UINT32 uiMinutes = GetWorldMinutesInDay();

	Log( "REPORT %s: screen=%s day=%u time=%02u:%02u balance=%d mercs=%u diehard=%d aim_bookmark=%d merc_intro_email=%d emails=%d can_save=%d time_compress=%d msgbox=%d saw_boy=%d hospital_held=%d hospital_refund=%d",
		pLabel, ScreenName( guiCurrentScreen ).c_str(), GetWorldDay(), uiMinutes / 60, uiMinutes % 60,
		LaptopSaveInfo.iCurrentBalance, (UINT32)NumberOfMercsOnPlayerTeam(), (INT32)gVRGameOptions.fDieHardMode,
		(INT32)fAimBookmark, (INT32)fMercIntro, iEmails, (INT32)CanGameBeSaved(), giTimeCompressMode, (INT32)gfInMsgBox,
		(INT32)gfPlayerTeamSawJoey, giHospitalTempBalance, giHospitalRefund );

	// The game's cap on I.M.P. characters (VRGameOptions.h): the free slots as the I.M.P. site counts them, now and
	// with one more character, who is given a name for the count only.
	{
		const INT32 iFilled = CountFilledIMPSlots();
		const INT32 iFree = CountEmptyIMPSlots();
		const INT32 iSlot = GetFreeIMPSlot( -1 );
		INT32 iFreeWithOneMore = -1;
		const INT32 iPrice = GetProfileCost( FALSE, FALSE );
		INT32 iPriceWithOneMore = -1;
		if ( iSlot != -1 && gMercProfiles[ iSlot ].zName[ 0 ] == 0 )
		{
			gMercProfiles[ iSlot ].zName[ 0 ] = L'T';
			gMercProfiles[ iSlot ].zName[ 1 ] = 0;
			iFreeWithOneMore = CountEmptyIMPSlots();
			iPriceWithOneMore = GetProfileCost( FALSE, FALSE );
			gMercProfiles[ iSlot ].zName[ 0 ] = 0;
		}
		Log( "  I.M.P. characters: cap=%d (0: none) slots_in_data=%d filled=%d free=%d free_with_one_more=%d (-1: no slot to try); "
			"price incremental=%d, of the next character=%d, with one more=%d",
			(INT32)gVRGameOptions.ubMaxIMPCharacters, VRCountIMPSlots(), iFilled, iFree, iFreeWithOneMore,
			(INT32)gVRGameOptions.fIncrementalIMPPrice, iPrice, iPriceWithOneMore );
	}

	UINT32 uiStrikes = 0, uiShells = 0;
	VRArtilleryCounts( &uiStrikes, &uiShells );
	Log( "  allied artillery: %u strikes ordered, %u shells fired; combat=%d turn_based=%d team_on_turn=%d", uiStrikes, uiShells,
		(INT32)( ( gTacticalStatus.uiFlags & INCOMBAT ) != 0 ), (INT32)( ( gTacticalStatus.uiFlags & TURNBASED ) != 0 ), (INT32)gTacticalStatus.ubCurrentTeam );
}

static std::string Describe( const SOLDIERTYPE* pSoldier );
static const char* TeamName( INT8 bTeam );

// Puts every member of a civilian group on a free tile near the given one. For tests that need two
// groups within sight of each other; the game itself never does this.
static void MoveCivGroup( UINT8 ubCivilianGroup, INT32 sGridNo )
{
	INT32 iMoved = 0;

	for ( SoldierID id = gTacticalStatus.Team[ CIV_TEAM ].bFirstID; id <= gTacticalStatus.Team[ CIV_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( !pSoldier->bActive || !pSoldier->bInSector || pSoldier->stats.bLife <= 0 || pSoldier->ubCivilianGroup != ubCivilianGroup )
			continue;

		UINT8 ubDirection = 0;
		INT32 sSpot = FindGridNoFromSweetSpot( pSoldier, sGridNo, 6, &ubDirection );
		if ( sSpot != NOWHERE && TeleportSoldier( pSoldier, sSpot, TRUE ) )
		{
			Log( "  moved %s from tile %d to %d", Describe( pSoldier ).c_str(), (INT32)pSoldier->sOldGridNo, sSpot );
			++iMoved;
		}
		else
			Log( "  could not move %s near tile %d", Describe( pSoldier ).c_str(), sGridNo );
	}
	Log( "  %d of group %d moved", iMoved, (INT32)ubCivilianGroup );
}

// Every record of a profile's NPC script that names a quest: the quest condition as the game reads it
// (1.13's packed byte, or V:R's plain number with a state), whether it holds now, and the quests the
// record starts and ends.
static void WriteNPCQuestReport( ProfileID profile )
{
	static const char* states[] = { "?", "in progress", "not started", "done" };
	INT32 iCount = 0;

	if ( !EnsureQuoteFileLoaded( profile ) || gpNPCQuoteInfoArray[ profile ] == NULL )
	{
		Log( "NPCQUESTS %d: no script", (INT32)profile );
		return;
	}

	Log( "NPCQUESTS %d \"%ls\":", (INT32)profile, gMercProfiles[ profile ].zNickname );
	for ( INT32 i = 0; i < NUM_NPC_QUOTE_RECORDS; ++i )
	{
		const NPCQuoteInfo& record = gpNPCQuoteInfoArray[ profile ][ i ];
		BOOLEAN fMet = TRUE;
		BOOLEAN fMarked = VRQuestCondition( record.usUnused, record.ubQuest, &fMet );

		if ( !fMarked && record.ubQuest == 255 && record.ubStartQuest == 255 && record.ubEndQuest == 255 )
			continue;

		// an unused record of a V:R script is all zeros, which would read as "quest 0"
		if ( !fMarked && record.ubQuest == 0 && record.ubStartQuest == 0 && record.ubEndQuest == 0 && record.ubQuoteNum == 0 && record.ubNumQuotes == 0 )
			continue;

		char condition[96];
		if ( fMarked && record.ubQuest != 255 )
			sprintf( condition, "needs quest %d %s (marked) -> %s", (INT32)record.ubQuest, states[ record.usUnused & 0xFF ], fMet ? "holds" : "does not hold" );
		else if ( record.ubQuest != 255 )
			sprintf( condition, "needs 1.13 quest byte %d", (INT32)record.ubQuest );
		else
			sprintf( condition, "no quest condition" );

		Log( "  record %02d: %s; starts %d, ends %d; triggers profile %d record %d", i, condition,
			(INT32)record.ubStartQuest, (INT32)record.ubEndQuest, (INT32)record.TriggerNPC(), (INT32)record.ubTriggerNPCRec );
		++iCount;
	}
	Log( "NPCQUESTS %d: %d records name a quest", (INT32)profile, iCount );
}

static void WriteQuestText( UINT8 ubQuest )
{
	CHAR16 zStarted[ 320 ] = L"", zEnded[ 320 ] = L"";

	GetQuestStartedString( ubQuest, zStarted );
	GetQuestEndedString( ubQuest, zEnded );
	Log( "QUESTTEXT %d \"%ls\" state=%d", (INT32)ubQuest, VRQuestName( ubQuest ), (INT32)gubQuest[ ubQuest ] );
	Log( "  started: %ls", zStarted );
	Log( "  ended:   %ls", zEnded );
}

// Which records of a character's NPC script have been played so far.
static void WriteSaidRecords( ProfileID profile )
{
	std::string line;
	char part[16];

	if ( !EnsureQuoteFileLoaded( profile ) || gpNPCQuoteInfoArray[ profile ] == NULL )
	{
		Log( "NPCSAID %d: no script", (INT32)profile );
		return;
	}
	for ( INT32 i = 0; i < NUM_NPC_QUOTE_RECORDS; ++i )
	{
		if ( gpNPCQuoteInfoArray[ profile ][ i ].fFlags & QUOTE_FLAG_SAID )
		{
			sprintf( part, " %d", i );
			line += part;
		}
	}
	Log( "NPCSAID %d \"%ls\": records played:%s", (INT32)profile, gMercProfiles[ profile ].zNickname, line.empty() ? " none" : line.c_str() );
}

// Every email in the inbox: where its text is, who it is from, its subject.
// What the special-enemy list says about a profile, and what it comes to for the soldier in the sector.
static void WriteSpecialEnemy( ProfileID profile )
{
	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( profile, FALSE );

	Log( "SPECIAL %d: listed=%d hostile_from_start=%d counts_as_profile=%d head_item=%d option=%d", (INT32)profile, (INT32)VRIsSpecialEnemy( profile ),
		(INT32)VRIsHostileFromStart( profile ), (INT32)VRCombatRulesProfile( profile ), (INT32)VRHeadItemOf( profile ),
		(INT32)gGameExternalOptions.usSpecialNPCStronger );

	if ( !pSoldier )
	{
		Log( "  not in the sector" );
		return;
	}

	Log( "  in the sector: %s neutral=%d hunts=%d orders=%d alert=%d life=%d action_points=%d damage_resistance=%d tile=%d",
		Describe( pSoldier ).c_str(), (INT32)pSoldier->aiData.bNeutral, (INT32)VRHuntsThePlayer( pSoldier ), (INT32)pSoldier->aiData.bOrders,
		(INT32)pSoldier->aiData.bAlertStatus, (INT32)pSoldier->stats.bLife, (INT32)pSoldier->CalcActionPoints(),
		(INT32)pSoldier->GetDamageResistance( FALSE, FALSE ), (INT32)pSoldier->sGridNo );
}

// The sighting lists the civilians use: the team's own list and one per side of its own.
static void WriteSightings( const std::string& label )
{
	Log( "SIGHTINGS %s:", label.c_str() );

	for ( UINT32 uiList = 0; uiList < VR_SIGHTING_LISTS; ++uiList )
	{
		if ( uiList < MAXTEAMS && uiList != CIV_TEAM )
			continue;

		// who uses the list
		INT32 iMembers = 0;
		SOLDIERTYPE* pAnyMember = NULL;
		for ( SoldierID id = gTacticalStatus.Team[ CIV_TEAM ].bFirstID; id <= gTacticalStatus.Team[ CIV_TEAM ].bLastID; ++id )
		{
			SOLDIERTYPE* pSoldier = id;
			if ( pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife && VRUsesSightingList( pSoldier, (UINT8)uiList ) )
			{
				++iMembers;
				pAnyMember = pSoldier;
			}
		}

		// whom the list knows
		std::string known;
		INT32 iKnown = 0;
		for ( UINT32 uiSlot = 0; uiSlot < guiNumMercSlots; ++uiSlot )
		{
			SOLDIERTYPE* pSoldier = MercSlots[ uiSlot ];
			if ( !pSoldier || gbPublicOpplist[ uiList ][ pSoldier->ubID ] == NOT_HEARD_OR_SEEN )
				continue;

			char entry[ 64 ];
			sprintf( entry, " #%d(team %d side %d)=%d", (INT32)(UINT16)pSoldier->ubID, (INT32)pSoldier->bTeam, (INT32)pSoldier->bSide,
				(INT32)gbPublicOpplist[ uiList ][ pSoldier->ubID ] );
			known += entry;
			++iKnown;
		}

		if ( uiList >= MAXTEAMS && iMembers == 0 && iKnown == 0 )
			continue;

		SoldierID lastToRadio = pAnyMember ? VRLastMercToRadio( pAnyMember ) : NOBODY;
		Log( "  list %u (%s): members %d, knows %d, noise %d, last to radio %d:%s", uiList,
			( uiList < MAXTEAMS ) ? "civilian team" : "side of its own", iMembers, iKnown, (INT32)gubPublicNoiseVolume[ uiList ],
			( lastToRadio == NOBODY ) ? -1 : (INT32)(UINT16)lastToRadio, known.c_str() );
		if ( uiList >= MAXTEAMS && pAnyMember )
			Log( "    side %d", (INT32)pAnyMember->bSide );
	}
}

// from Ja2/GameInitOptionsScreen.cpp
extern UINT32	guiGIODoneButton;
extern void		BtnGIODoneCallback( GUI_BUTTON *btn, INT32 reason );

static void WriteEmails( void )
{
	INT32 iCount = 0;

	for ( EmailPtr pEmail = pEmailList; pEmail; pEmail = pEmail->Next )
	{
		Log( "  EMAIL records %d+%d from %d \"%ls\": %ls", (INT32)pEmail->usOffset, (INT32)pEmail->usLength, (INT32)pEmail->ubSender,
			( pEmail->ubSender < 500 ) ? pSenderNameList[ pEmail->ubSender ] : L"?", pEmail->pSubject ? pEmail->pSubject : L"" );
		++iCount;
	}
	Log( "EMAILS %d in the inbox", iCount );
}

// What the game does when the player answers "yes" to escorting a character.
static void StartEscort( ProfileID profile )
{
	VRBeforeEscortStarts( profile );
	if ( !RecruitEPC( profile ) )
	{
		Log( "  could not take profile %d along", (INT32)profile );
		return;
	}
	HandleStuffForNPCEscorted( profile );
	Log( "  profile %d is now escorted", (INT32)profile );
}

// Puts a character on a free tile near the given one.
static void MoveProfile( ProfileID profile, INT32 sGridNo )
{
	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( profile, FALSE );
	UINT8 ubDirection = 0;

	if ( !pSoldier )
	{
		Log( "  profile %d is not in the sector", (INT32)profile );
		return;
	}

	INT32 sSpot = FindGridNoFromSweetSpot( pSoldier, sGridNo, 6, &ubDirection );
	if ( sSpot != NOWHERE && TeleportSoldier( pSoldier, sSpot, TRUE ) )
		Log( "  moved %s to tile %d", Describe( pSoldier ).c_str(), sSpot );
	else
		Log( "  could not move profile %d near tile %d", (INT32)profile, sGridNo );
}

// Puts one character where he and another can see each other: `move` only looks for a free tile near a tile,
// and a wall between the two went unnoticed (the photo of Iggy and the hitmen's rule, 28 November).
static void MoveProfileInSightOf( ProfileID profile, ProfileID other, INT16 sNearest, INT16 sFarthest )
{
	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( profile, FALSE );
	SOLDIERTYPE* pOther = FindSoldierByProfileID( other, FALSE );

	if ( !pSoldier || !pOther )
	{
		Log( "MOVESEE profile %d or profile %d is not in the sector", (INT32)profile, (INT32)other );
		return;
	}

	INT16 sX = 0, sY = 0;
	ConvertGridNoToXY( pOther->sGridNo, &sX, &sY );

	INT32 sBest = NOWHERE;
	INT32 iBestDistance = 1000;
	for ( INT16 dy = -sFarthest; dy <= sFarthest; ++dy )
	{
		for ( INT16 dx = -sFarthest; dx <= sFarthest; ++dx )
		{
			if ( sX + dx < 0 || sY + dy < 0 || sX + dx >= WORLD_COLS || sY + dy >= WORLD_ROWS )
				continue;
			const INT32 sSpot = MAPROWCOLTOPOS( ( sY + dy ), ( sX + dx ) );
			const INT32 iDistance = PythSpacesAway( sSpot, pOther->sGridNo );
			if ( iDistance < sNearest || iDistance > sFarthest || iDistance >= iBestDistance )
				continue;
			if ( TileIsOutOfBounds( sSpot ) || !NewOKDestination( pSoldier, sSpot, TRUE, 0 ) )
				continue;
			if ( !LocationToLocationLineOfSightTest( sSpot, 0, pOther->sGridNo, 0, TRUE, CALC_FROM_ALL_DIRS ) ||
				 !LocationToLocationLineOfSightTest( pOther->sGridNo, 0, sSpot, 0, TRUE, CALC_FROM_ALL_DIRS ) )
				continue;
			sBest = sSpot;
			iBestDistance = iDistance;
		}
	}

	if ( sBest == NOWHERE || !TeleportSoldier( pSoldier, sBest, TRUE ) )
	{
		Log( "MOVESEE no free tile %d to %d tiles from profile %d (tile %d) sees him", (INT32)sNearest, (INT32)sFarthest, (INT32)other, pOther->sGridNo );
		return;
	}

	const UINT8 ubToOther = GetDirectionFromGridNo( pOther->sGridNo, pSoldier );
	pSoldier->EVENT_SetSoldierDesiredDirection( ubToOther );
	pSoldier->EVENT_SetSoldierDirection( ubToOther );
	const UINT8 ubToSoldier = GetDirectionFromGridNo( pSoldier->sGridNo, pOther );
	pOther->EVENT_SetSoldierDesiredDirection( ubToSoldier );
	pOther->EVENT_SetSoldierDirection( ubToSoldier );
	HandleSight( pSoldier, SIGHT_LOOK | SIGHT_RADIO );
	HandleSight( pOther, SIGHT_LOOK | SIGHT_RADIO );

	Log( "MOVESEE profile %d is on tile %d, %d tiles from profile %d on tile %d; what each knows of the other (1 = sees him now): %d and %d",
		(INT32)profile, sBest, iBestDistance, (INT32)other, pOther->sGridNo,
		(INT32)pSoldier->aiData.bOppList[ pOther->ubID ], (INT32)pOther->aiData.bOppList[ pSoldier->ubID ] );
}

// The first merc in the sector who is on his feet.
static SOLDIERTYPE* FirstMerc( void )
{
	for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pCandidate = id;
		if ( pCandidate->bActive && pCandidate->bInSector && pCandidate->stats.bLife >= OKLIFE )
			return( pCandidate );
	}

	return( NULL );
}

// the money of a handover step: the game keeps the pointer while the character answers
static OBJECTTYPE gVRTestMoney;

// The profile of every arms dealer's shopkeeper, as the merchant table gave it.
static void WriteDealers( void )
{
	std::string line;
	char part[64];

	for ( size_t i = 0; i < armsDealerInfo.size(); ++i )
	{
		ProfileID keeper = armsDealerInfo[ i ].ubShopKeeperID;
		if ( keeper == NO_PROFILE || keeper >= NUM_PROFILES || keeper == 0 || keeper == 255 )	// unused dealer entries
			continue;
		sprintf( part, " %d:%d(%ls)", (INT32)i, (INT32)keeper, gMercProfiles[ keeper ].zNickname );
		line += part;
	}
	Log( "DEALERS dealer:shopkeeper%s", line.c_str() );
}

// Laptop/files.cpp
extern BOOLEAN fInFilesMode;
extern UINT16 usProfileIdsForTerroristFiles[];
void OpenAndReadFilesFile( void );
void ClearFilesList( void );

// A game text as plain letters for the log: its layout marks and anything else outside ASCII become spaces.
static std::string PlainText( const CHAR16* pText, size_t uiMax )
{
	std::string plain;
	for ( size_t i = 0; pText[ i ] != 0 && i < uiMax; ++i )
		plain += ( pText[ i ] >= 32 && pText[ i ] < 127 ) ? (char)pText[ i ] : ' ';
	return( plain );
}

// The laptop's files: which are in the list; then, for every file with a picture (the six about wanted men
// and V:R's seven MIA files, in the laptop or not), what the list calls it, where its text starts and what
// its name line says, whose picture it shows and whether that picture is there.
static void WriteFiles( const char* pLabel )
{
	const BOOLEAN fLoadedHere = !fInFilesMode;
	if ( fLoadedHere )
		OpenAndReadFilesFile();

	std::string list;
	char part[ 80 ];
	INT32 iCount = 0;
	for ( FilesUnitPtr pFile = pFilesListHead; pFile; pFile = pFile->Next )
	{
		sprintf( part, " %d(format %d, read %d)", (INT32)pFile->ubCode, (INT32)pFile->ubFormat, (INT32)pFile->fRead );
		list += part;
		++iCount;
	}
	if ( fLoadedHere )
		ClearFilesList();

	Log( "FILES %s: %d in the laptop:%s; food route quest is %d", pLabel, iCount, list.empty() ? " none" : list.c_str(), (INT32)gubQuest[ QUEST_FOOD_ROUTE ] );

	for ( INT32 iCode = 1; iCode < VR_FILE_MIA_FIRST + VR_FILE_MIA_COUNT; ++iCode )
	{
		const UINT32 uiFirst = VRFileFirstRecord( iCode );
		const UINT16 usProfile = VRFilePictureProfile( iCode, usProfileIdsForTerroristFiles );
		CHAR16 sLine[ 400 + 1 ];
		char szSti[ 64 ], szPacked[ 64 ];

		memset( sLine, 0, sizeof( sLine ) );
		LoadEncryptedDataFromFile( "BINARYDATA\\files.EDT", sLine, 400 * 2 * ( uiFirst + 4 ), 400 * 2 );

		const INT32 iFace = ( usProfile < NUM_PROFILES ) ? (INT32)gMercProfiles[ usProfile ].ubFaceIndex : -1;
		sprintf( szSti, "FACES\\BIGFACES\\%02d.sti", iFace );
		sprintf( szPacked, "FACES\\BIGFACES\\%02d.jpc.7z", iFace );

		Log( "  file %d \"%s\": text from record %d, name line \"%s\"; picture of profile %d \"%ls\", face %d, .sti there %d, packed picture there %d",
			iCode, PlainText( VRIsOwnFile( iCode ) ? VRFileSender( iCode ) : pFilesSenderList[ iCode ], 40 ).c_str(), (INT32)uiFirst,
			PlainText( sLine, 60 ).c_str(), (INT32)usProfile, ( usProfile < NUM_PROFILES ) ? gMercProfiles[ usProfile ].zNickname : L"?", iFace,
			(INT32)FileExists( szSti ), (INT32)FileExists( szPacked ) );
	}
}

// V:R's two lists of bosses and their slot-mates: who is on them, alive or dead, where, whether he counts as a
// hitman and is disguised (if he is in the sector), and how many of the four things the survivors are given
// each has in his profile.
static void WriteBossLists( const char* pLabel )
{
	static const UINT16 gear[ 4 ] = { MINI_GRENADE, HAND_GRENADE, MUSTARD_GRENADE, ROCKET_LAUNCHER };

	Log( "BOSSLISTS %s: %d wanted men were chosen at the start; difficulty level %d; hitmen come disguised %d, new traits %d", pLabel, (INT32)gubNumTerrorists,
		(INT32)gGameOptions.ubDifficultyLevel, (INT32)gGameExternalOptions.fAssassinsAreDisguised, (INT32)gGameOptions.fNewTraitSystem );

	for ( INT32 iList = 0; iList < 2; ++iList )
	{
		ProfileID profile = NO_PROFILE;
		for ( INT32 iPlace = 0; VRBossListEntry( iList, iPlace, &profile ); ++iPlace )
		{
			const MERCPROFILESTRUCT& character = gMercProfiles[ profile ];
			INT32 iGear[ 4 ] = { 0, 0, 0, 0 };

			for ( size_t uiSlot = 0; uiSlot < character.inv.size(); ++uiSlot )
			{
				for ( INT32 i = 0; i < 4; ++i )
				{
					if ( character.inv[ uiSlot ] == gear[ i ] )
						iGear[ i ] += ( uiSlot < character.bInvNumber.size() ) ? character.bInvNumber[ uiSlot ] : 1;
				}
			}

			SOLDIERTYPE* pThere = FindSoldierByProfileID( profile, FALSE );
			char szThere[ 160 ] = "not in the sector";
			if ( pThere )
				sprintf( szThere, "here: team %d, neutral %d, counts as a hitman %d, disguised as a soldier %d, new vest %d", (INT32)pThere->bTeam,
					(INT32)pThere->aiData.bNeutral, (INT32)pThere->IsAssassin(), (INT32)( ( pThere->usSoldierFlagMask & SOLDIER_COVERT_SOLDIER ) != 0 ),
					(INT32)( ( pThere->usSoldierFlagMask & SOLDIER_NEW_VEST ) != 0 ) );

			Log( "  %s %d: profile %d \"%ls\", %s, home %c%d, V:R's boss %d; mini grenades %d, hand grenades %d, mustard gas %d, rocket launchers %d; %s",
				iList == 0 ? "wanted man" : "hitman", iPlace, (INT32)profile, character.zNickname, character.bMercStatus == MERC_IS_DEAD ? "dead" : "alive",
				( character.sSectorY >= 1 && character.sSectorY <= 16 ) ? (char)( 'A' + character.sSectorY - 1 ) : '-', (INT32)character.sSectorX,
				(INT32)VRIsSpecialEnemy( profile ), iGear[ 0 ], iGear[ 1 ], iGear[ 2 ], iGear[ 3 ], szThere );
		}
	}
}

// The helicopter: whether it exists and may fly, where it is, how damaged, who is aboard and who of them
// flies it, what its pilot is owed and what the flight has cost so far.
static void WriteHelicopter( const char* pLabel )
{
	if ( iHelicopterVehicleId < 0 || iHelicopterVehicleId >= ubNumberOfVehicles || !pVehicleList[ iHelicopterVehicleId ].fValid )
	{
		Log( "HELI %s: no helicopter (number %d); available %d, service set up %d", pLabel, iHelicopterVehicleId, (INT32)fHelicopterAvailable, (INT32)fSkyRiderAvailable );
		return;
	}

	VEHICLETYPE& heli = pVehicleList[ iHelicopterVehicleId ];
	const INT32 iSeats = gNewVehicle[ heli.ubVehicleType ].iNewSeatingCapacities;
	SOLDIERTYPE* pPilot = VRHelicopterPilot();
	std::string aboard;
	char part[ 120 ];

	for ( INT32 iSeat = 0; iSeat < iSeats; ++iSeat )
	{
		SOLDIERTYPE* pPassenger = heli.pPassengers[ iSeat ];
		if ( !pPassenger )
			continue;
		sprintf( part, " %d(flies %d, asleep %d, driver flag %d, may fly now %d)", (INT32)pPassenger->ubProfile, (INT32)VRPilotLevel( pPassenger ),
			(INT32)pPassenger->flags.fMercAsleep, (INT32)( ( pPassenger->flags.uiStatusFlags & SOLDIER_DRIVER ) != 0 ),
			(INT32)CanSoldierDriveVehicle( pPassenger, iHelicopterVehicleId, FALSE ) );
		aboard += part;
	}

	const ProfileID usPaid = VRPilotProfile();
	Log( "HELI %s: number %d in %c%d, %d places, available %d, service set up %d, in the air %d, hovering %d, straight to base %d, hits %d, may fly %d; aboard:%s; pilot %d; "
		 "the flight is paid to %d, who is owed %d; cost so far %d; notices 5 enemies with %d in 100; Skyrider can talk %d; player's money %d",
		pLabel, iHelicopterVehicleId, (char)( 'A' + heli.sSectorY - 1 ), (INT32)heli.sSectorX, iSeats, (INT32)fHelicopterAvailable, (INT32)fSkyRiderAvailable,
		(INT32)fHelicopterIsAirBorne, (INT32)fHoveringHelicopter, (INT32)fHeliReturnStraightToBase, (INT32)gubHelicopterHitsTaken, (INT32)CanHelicopterFly(),
		aboard.empty() ? " nobody" : aboard.c_str(), pPilot ? (INT32)pPilot->ubProfile : -1, (INT32)usPaid, -gMercProfiles[ usPaid ].iBalance,
		iTotalAccumulatedCostByPlayer, (INT32)VRPilotNoticeChance( 5, 65 ), (INT32)VRSkyriderCanTalk(), LaptopSaveInfo.iCurrentBalance );
}

// Every vehicle the game knows: where it is, who sits where (the driver's seat is marked), who is the
// driver, how well each passenger drives and flies, the time its group needs to each neighbouring
// sector, and the fuel it burns per minute of travel (1.13: 6).
static void WriteVehicles( const char* pLabel )
{
	Log( "VEHICLES %s: %d in the list, the helicopter is number %d; screen %s; driver settings: time -%d%%, fuel -%d of 6, at most %d and %d drivers, stacking %d",
		pLabel, (INT32)ubNumberOfVehicles, iHelicopterVehicleId, ScreenName( guiCurrentScreen ).c_str(),
		(INT32)gVRSkillValues.ubDRGroupTimeSpentForTravellingVehicle, (INT32)gVRSkillValues.ubDRFuelSavedWhileTravellingVehicle,
		(INT32)gVRSkillValues.ubDRMaxBonusesToTravelSpeed, (INT32)gVRSkillValues.ubDRMaxSavedFuel, (INT32)gVRSkillValues.ubDRStackableDriverAndRanger );

	for ( INT32 iVehicle = 0; iVehicle < ubNumberOfVehicles; ++iVehicle )
	{
		VEHICLETYPE& vehicle = pVehicleList[ iVehicle ];
		if ( !vehicle.fValid )
			continue;

		const INT32 iSeats = gNewVehicle[ vehicle.ubVehicleType ].iNewSeatingCapacities;
		std::string seats;
		char part[ 160 ];

		for ( INT32 iSeat = 0; iSeat < iSeats; ++iSeat )
		{
			SOLDIERTYPE* pPassenger = vehicle.pPassengers[ iSeat ];
			const BOOLEAN fDriversSeat = gNewVehicle[ vehicle.ubVehicleType ].VehicleSeats[ iSeat ].fDriver;
			if ( !pPassenger && !fDriversSeat )
				continue;
			if ( pPassenger )
				sprintf( part, " seat%d%s=%d(asleep %d, driver flag %d, drives %d, flies %d, may drive now %d)", iSeat, fDriversSeat ? "[wheel]" : "",
					(INT32)pPassenger->ubProfile, (INT32)pPassenger->flags.fMercAsleep, (INT32)( ( pPassenger->flags.uiStatusFlags & SOLDIER_DRIVER ) != 0 ),
					(INT32)NUM_SKILL_TRAITS( pPassenger, DRIVER_NT ), (INT32)VRPilotLevel( pPassenger ), (INT32)CanSoldierDriveVehicle( pPassenger, iVehicle, FALSE ) );
			else
				sprintf( part, " seat%d[wheel]=empty", iSeat );
			seats += part;
		}

		GROUP* pGroup = GetGroup( vehicle.ubMovementGroup );
		std::string times;
		if ( pGroup )
		{
			static const char* directions[] = { "N", "E", "S", "W" };
			for ( UINT8 ubDirection = 0; ubDirection < 4; ++ubDirection )
			{
				sprintf( part, " %s=%d", directions[ ubDirection ], GetSectorMvtTimeForGroup( (UINT8)SECTOR( vehicle.sSectorX, vehicle.sSectorY ), ubDirection, pGroup ) );
				times += part;
			}
			// inside a town every exit takes five minutes whatever travels; show the first road outside one as well
			for ( INT32 iSector = 0, iFound = 0; iSector < 256 && !iFound; ++iSector )
			{
				for ( UINT8 ubDirection = 0; ubDirection < 4 && !iFound; ++ubDirection )
				{
					if ( SectorInfo[ iSector ].ubTraversability[ ubDirection ] != ROAD )
						continue;
					sprintf( part, "; on the road out of %c%d to the %s=%d", (char)( 'A' + SECTORY( iSector ) - 1 ), (INT32)SECTORX( iSector ),
						directions[ ubDirection ], GetSectorMvtTimeForGroup( (UINT8)iSector, ubDirection, pGroup ) );
					times += part;
					iFound = 1;
				}
			}
			sprintf( part, "; fuel per minute %d", VRFuelPerMinute( pGroup, 6 ) );
			times += part;
			// who the group holds, with the survivalists counted for its travel time
			times += "; group members:";
			for ( PLAYERGROUP* pPlayer = pGroup->pPlayerList; pPlayer; pPlayer = pPlayer->next )
			{
				if ( !pPlayer->pSoldier )
					continue;
				sprintf( part, " %d(survival %d)", (INT32)pPlayer->pSoldier->ubProfile, (INT32)NUM_SKILL_TRAITS( pPlayer->pSoldier, SURVIVAL_NT ) );
				times += part;
			}
			sprintf( part, "; survivalists -%.2f%%", (DOUBLE)VRSurvivalistsPercent( pGroup ) );
			times += part;
		}

		Log( "  vehicle %d \"%ls\" in %c%d between sectors %d, group %d, %d seats:%s; minutes to the next sector%s", iVehicle,
			gNewVehicle[ vehicle.ubVehicleType ].NewVehicleStrings, (char)( 'A' + vehicle.sSectorY - 1 ), (INT32)vehicle.sSectorX,
			(INT32)vehicle.fBetweenSectors, (INT32)vehicle.ubMovementGroup, iSeats, seats.empty() ? " nobody" : seats.c_str(),
			times.empty() ? " (no group)" : times.c_str() );
	}
}

// One line per mine: where it is, whether the player has it, its head miner and how he is, what V:R's
// manager rule gives (VRForemen.h), the whole percentage 1.13 then applies, and the day's income
// with and without it.
static void WriteMines( const char* pLabel )
{
	Log( "MINES %s: penalty without a manager %d, %d mines, %d head miners", pLabel, (INT32)gVRExternalOptions.ubMineNoForemanPenalty,
		(INT32)MAX_NUMBER_OF_MINES, (INT32)gHeadMinerData.size() );

	for ( INT32 iMine = 0; iMine < MAX_NUMBER_OF_MINES && iMine < (INT32)gMineStatus.size(); ++iMine )
	{
		const MINE_STATUS_TYPE& mine = gMineStatus[ iMine ];
		const UINT8 ubHeadMiner = GetHeadMinerIndexForMine( (INT8)iMine );
		char miner[ 200 ];

		if ( ubHeadMiner < gHeadMinerData.size() )
		{
			const ProfileID profile = (ProfileID)gHeadMinerData[ ubHeadMiner ].usProfileId;
			INT16 sMine = 0, sRig = 0;
			VRBackgroundManagerValues( gMercProfiles[ profile ].usBackground, &sMine, &sRig );
			sprintf( miner, "head miner %d \"%ls\" life %d status %d in %d,%d,%d background %d (mine %d, rig %d)", (INT32)profile,
				gMercProfiles[ profile ].zNickname, (INT32)gMercProfiles[ profile ].bLife, (INT32)gMercProfiles[ profile ].bMercStatus,
				(INT32)gMercProfiles[ profile ].sSectorX, (INT32)gMercProfiles[ profile ].sSectorY, (INT32)gMercProfiles[ profile ].bSectorZ,
				(INT32)gMercProfiles[ profile ].usBackground, (INT32)sMine, (INT32)sRig );
		}
		else
			sprintf( miner, "no head miner" );

		Log( "  mine %d in %c%d town %d: player has it %d (spoke to head miner %d), shut down %d, oil rig %d; %s; manager rule %d, whole percentage %d; a day brings %u with it, %u without",
			iMine, (char)( 'A' + mine.sSectorY - 1 ), (INT32)mine.sSectorX, (INT32)mine.bAssociatedTown, (INT32)PlayerControlsMine( (INT8)iMine ),
			(INT32)mine.fSpokeToHeadMiner, (INT32)mine.fShutDown, (INT32)VRSectorHasOilRig( (UINT8)SECTOR( mine.sSectorX, mine.sSectorY ) ), miner,
			VRMineManagerModifier( (UINT8)iMine ), 100 + MineIncomeModifierFromFacility( (UINT8)iMine ),
			PredictDailyIncomeFromAMine( (INT8)iMine, TRUE ), PredictDailyIncomeFromAMine( (INT8)iMine, FALSE ) );
	}
}

// A merc takes the staff job of a facility in his sector, as choosing it in the facility menu does.
// The log says what the facility's staff job is called, whether the game lets him, and what his
// assignment is called afterwards.
static void TakeStaffJob( ProfileID profile, UINT8 ubFacilityType )
{
	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( profile, TRUE );
	static CHAR16 szStaff[] = L"(1.13's staff job)";

	if ( !pSoldier )
	{
		Log( "  profile %d is not on the team", (INT32)profile );
		return;
	}

	const BOOLEAN fHere = gFacilityLocations[ SECTOR( pSoldier->sSectorX, pSoldier->sSectorY ) ][ ubFacilityType ].fFacilityHere;
	const BOOLEAN fTaken = VRManagerJobIsTaken( pSoldier, ubFacilityType, FAC_STAFF, FALSE );
	const BOOLEAN fBorn = VRBornManager( pSoldier, ubFacilityType, FAC_STAFF );
	const BOOLEAN fMay = CanCharacterFacility( pSoldier, ubFacilityType, FAC_STAFF );

	Log( "STAFF profile %d at facility %d \"%ls\" in %c%d: facility here %d, job \"%ls\" (manager's %d, staff limit %d), the head miner has it %d, born to it %d, the game allows it %d",
		(INT32)profile, (INT32)ubFacilityType, gFacilityTypes[ ubFacilityType ].szFacilityName, (char)( 'A' + pSoldier->sSectorY - 1 ), (INT32)pSoldier->sSectorX,
		(INT32)fHere, VRFacilityJobName( ubFacilityType, FAC_STAFF, szStaff ), (INT32)VRIsManagerJob( ubFacilityType, FAC_STAFF ),
		(INT32)gFacilityTypes[ ubFacilityType ].AssignmentData[ FAC_STAFF ].ubStaffLimit, (INT32)fTaken, (INT32)fBorn, (INT32)fMay );

	if ( !fMay )
		return;

	pSoldier->bOldAssignment = pSoldier->bAssignment;
	RemoveCharacterFromSquads( pSoldier );
	ChangeSoldiersAssignment( pSoldier, FACILITY_STAFF );
	AssignMercToAMovementGroup( pSoldier );
	pSoldier->sFacilityTypeOperated = ubFacilityType;

	Log( "  he is now \"%ls\" (in full \"%ls\"); 1.13 alone would say \"%ls\"", VRAssignmentName( pSoldier, pAssignmentStrings[ pSoldier->bAssignment ], FALSE ),
		VRAssignmentName( pSoldier, pPersonnelAssignmentStrings[ pSoldier->bAssignment ], TRUE ), pAssignmentStrings[ pSoldier->bAssignment ] );
}

// TRUE if a sound file of this name is there, with either of the two endings the game looks for.
static BOOLEAN SoundFileIsThere( const char* pNameWithoutEnding )
{
	static const char* endings[] = { ".ogg", ".wav" };
	char name[ 200 ];

	for ( UINT32 i = 0; i < 2; ++i )
	{
		sprintf( name, "%s%s", pNameWithoutEnding, endings[i] );
		if ( FileExists( name ) )
			return( TRUE );
	}
	return( FALSE );
}

// How many recordings of one kind a battle sound set for generated people has, counted as the game
// counts them: the first has no number or a 1, the rest are numbered on from 2 without a gap.
static INT32 CountBattleSounds( INT32 iSet, const char* pKind )
{
	char name[ 200 ];

	sprintf( name, "BATTLESNDS\\bad%d_%s", iSet, pKind );
	BOOLEAN fFirst = SoundFileIsThere( name );
	if ( !fFirst )
	{
		sprintf( name, "BATTLESNDS\\bad%d_%s1", iSet, pKind );
		fFirst = SoundFileIsThere( name );
	}
	if ( !fFirst )
		return( 0 );

	INT32 iCount = 1;
	while ( iCount < 300 )
	{
		sprintf( name, "BATTLESNDS\\bad%d_%s%d", iSet, pKind, iCount + 1 );
		if ( !SoundFileIsThere( name ) )
			break;
		++iCount;
	}
	return( iCount );
}

// M for a man's body, W for a woman's, K for a child's, X for a body without a human voice.
static char VoiceLetter( UINT8 ubBodyType )
{
	switch ( ubBodyType )
	{
		case REGMALE: case BIGMALE: case STOCKYMALE: case FATCIV: case MANCIV: case CRIPPLECIV:
			return( 'M' );
		case REGFEMALE: case MINICIV: case DRESSCIV:
			return( 'W' );
		case HATKIDCIV: case KIDCIV:
			return( 'K' );
	}
	return( 'X' );
}

struct VRTestVoiceKind
{
	INT8				bTeam;
	UINT8				ubGroup;
	UINT8				ubClass;
	char				cVoice;
	INT32				iCount;
	std::vector<UINT8>	sets;
	SOLDIERTYPE*		pFirst;
};

// The voices of the generated people in the sector (VRCivVoices.h). One line per kind of person (team,
// civilian group, rank, voice): how many, the battle sound sets they were given, the folder their voice
// taunts come from and how many voices it has, and for civilians the quote file one of them would
// speak from now. Then one line per battle sound set in use: how many recordings of each kind exist.
static void WriteVoices( const char* pLabel )
{
	static const UINT8 teams[] = { ENEMY_TEAM, MILITIA_TEAM, CIV_TEAM };
	std::vector<VRTestVoiceKind> kinds;
	std::vector<UINT8> allSets;

	for ( UINT32 t = 0; t < 3; ++t )
	{
		for ( SoldierID id = gTacticalStatus.Team[ teams[t] ].bFirstID; id <= gTacticalStatus.Team[ teams[t] ].bLastID; ++id )
		{
			SOLDIERTYPE* pSoldier = id;
			if ( !pSoldier->bActive || !pSoldier->bInSector || pSoldier->stats.bLife <= 0 || pSoldier->ubProfile != NO_PROFILE )
				continue;

			const char cVoice = VoiceLetter( pSoldier->ubBodyType );
			if ( cVoice == 'X' )
				continue;

			size_t k = 0;
			for ( ; k < kinds.size(); ++k )
			{
				if ( kinds[k].bTeam == pSoldier->bTeam && kinds[k].ubGroup == pSoldier->ubCivilianGroup &&
					 kinds[k].ubClass == pSoldier->ubSoldierClass && kinds[k].cVoice == cVoice )
					break;
			}
			if ( k == kinds.size() )
			{
				VRTestVoiceKind kind;
				kind.bTeam = pSoldier->bTeam;
				kind.ubGroup = pSoldier->ubCivilianGroup;
				kind.ubClass = pSoldier->ubSoldierClass;
				kind.cVoice = cVoice;
				kind.iCount = 0;
				kind.pFirst = pSoldier;
				kinds.push_back( kind );
			}

			++kinds[k].iCount;
			if ( std::find( kinds[k].sets.begin(), kinds[k].sets.end(), pSoldier->ubBattleSoundID ) == kinds[k].sets.end() )
				kinds[k].sets.push_back( pSoldier->ubBattleSoundID );
			if ( cVoice != 'K' && std::find( allSets.begin(), allSets.end(), pSoldier->ubBattleSoundID ) == allSets.end() )
				allSets.push_back( pSoldier->ubBattleSoundID );
		}
	}

	Log( "VOICES %s: sector %c%d, voice taunts are %s, %d kinds of generated people", pLabel, (char)( 'A' + gWorldSectorY - 1 ), (INT32)gWorldSectorX,
		gTauntsSettings.fTauntVoice ? "on" : "off", (INT32)kinds.size() );

	for ( size_t k = 0; k < kinds.size(); ++k )
	{
		VRTestVoiceKind& kind = kinds[k];
		std::string sets;
		char part[ 300 ];

		std::sort( kind.sets.begin(), kind.sets.end() );
		for ( size_t s = 0; s < kind.sets.size(); ++s )
		{
			sprintf( part, "%s%d", s ? "," : "", (INT32)kind.sets[s] );
			sets += part;
		}

		CHAR8 szFolder[ 256 ];
		INT32 iVoices = 0;
		strcpy( szFolder, "" );
		if ( VRVoiceTauntFolder( kind.pFirst, szFolder ) )
		{
			for ( iVoices = 0; iVoices < 99; ++iVoices )
			{
				sprintf( part, "%s%02d\\alert.ogg", szFolder, iVoices + 1 );
				if ( !FileExists( part ) )
					break;
			}
		}

		std::string quote;
		if ( kind.bTeam == CIV_TEAM )
		{
			UINT16 usHint = 0;
			UINT16 usFile = DetermineCivQuoteEntry( kind.pFirst, &usHint, FALSE );
			char name[ 64 ];
			sprintf( name, ( usFile <= 9 ) ? "NPCDATA\\CIV%02d.edt" : "NPCDATA\\CIV%d.edt", (INT32)usFile );
			sprintf( part, "; quote file %d (%s)", (INT32)usFile, FileExists( name ) ? "there" : "MISSING" );
			quote = part;
		}

		Log( "  %s group %d rank %d voice %c, %d of them: battle sound sets %s; V:R voice folder %s, %d voices%s", TeamName( kind.bTeam ),
			(INT32)kind.ubGroup, (INT32)kind.ubClass, kind.cVoice, kind.iCount, sets.c_str(), szFolder[0] ? szFolder : "none", iVoices, quote.c_str() );
	}

	std::sort( allSets.begin(), allSets.end() );
	for ( size_t s = 0; s < allSets.size(); ++s )
	{
		const INT32 iSet = allSets[s];
		Log( "  battle sound set %d: curse %d, hit %d, laugh %d, dying %d recordings; under the old name \"die\": %d", iSet,
			CountBattleSounds( iSet, "curse" ), CountBattleSounds( iSet, "hit" ), CountBattleSounds( iSet, "laugh" ),
			CountBattleSounds( iSet, "dying" ), CountBattleSounds( iSet, "die" ) );
	}
}

// The living merc of the player's team nearest to a soldier, and how far.
static SOLDIERTYPE* NearestMerc( SOLDIERTYPE* pSoldier, INT32* piDistance )
{
	SOLDIERTYPE* pNearest = NULL;
	*piDistance = 99998;
	for ( SoldierID merc = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; merc <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++merc )
	{
		SOLDIERTYPE* pMerc = merc;
		if ( !pMerc->bActive || !pMerc->bInSector || pMerc->stats.bLife < OKLIFE )
			continue;
		const INT32 iDistance = (INT32)PythSpacesAway( pMerc->sGridNo, pSoldier->sGridNo );
		if ( iDistance < *piDistance )
		{
			pNearest = pMerc;
			*piDistance = iDistance;
		}
	}
	return( pNearest );
}

// "questmap": the strategic map's intel and quest markers of the surface, worked out anew as the map does each time it
// draws that view, one line per sector that has a symbol or a text. Letters outside ASCII are written as "?", since
// the log cannot hold them.
extern void DetermineMapIntelData( INT32 asSectorZ );	// Strategic/Map Screen Interface Map.cpp; its header does not name it

static std::string MapText( const CHAR16* szText )
{
	std::string plain;
	for ( ; *szText; ++szText )
		if ( *szText == L'\n' )
			plain += " / ";
		else if ( *szText != L'\r' )
			plain += ( *szText >= 32 && *szText < 127 ) ? (char)*szText : '?';
	while ( plain.size() >= 3 && plain.compare( plain.size() - 3, 3, " / " ) == 0 )
		plain.erase( plain.size() - 3 );
	return( plain );
}

static void WriteQuestMap( const std::string& label )
{
	DetermineMapIntelData( 0 );
	INT32 iSectors = 0;
	for ( INT32 iSector = 0; iSector < 256; ++iSector )
	{
		const InqMapInfo& info = gMapIntelData[ iSector ];
		if ( info.symbols.empty() && !info.text[ 0 ] && !info.shorttext[ 0 ] )
			continue;
		++iSectors;
		std::string symbols;
		char szOne[ 16 ];
		for ( size_t uiSymbol = 0; uiSymbol < info.symbols.size(); ++uiSymbol )
		{
			sprintf( szOne, " %d", info.symbols[ uiSymbol ] );
			symbols += szOne;
		}
		Log( "QUESTMAP %s %c%d: symbols%s; colour %d; on the map \"%s\"; text \"%s\"", label.c_str(), 'A' + SECTORY( iSector ) - 1, (INT32)SECTORX( iSector ),
			symbols.empty() ? " none" : symbols.c_str(), (INT32)info.mapcolour, MapText( info.shorttext ).c_str(), MapText( info.text ).c_str() );
	}
	Log( "QUESTMAP %s: %d sectors", label.c_str(), iSectors );
}

// The names of 1.13's background properties, in the order of its list (BG_POLAR and on, Tactical/Interface.h).
static const char* const gszBackgroundValues[] =
{
	"BG_POLAR", "BG_DESERT", "BG_SWAMP", "BG_URBAN", "BG_FOREST", "BG_PLAINS",
	"BG_RIVER", "BG_TROPICAL", "BG_COASTAL", "BG_MOUNTAIN", "BG_AGILITY", "BG_DEXTERITY",
	"BG_STRENGTH", "BG_LEADERSHIP", "BG_MARKSMANSHIP", "BG_MECHANICAL", "BG_EXPLOSIVE_ASSIGN", "BG_MEDICAL",
	"BG_WISDOM", "BG_HEIGHT", "BG_SWIMMING", "BG_FORTIFY", "BG_ARTILLERY", "BG_INVENTORY",
	"BG_AIRDROP", "BG_ASSAULT", "BG_TRAVEL_FOOT", "BG_TRAVEL_CAR", "BG_TRAVEL_AIR", "BG_TRAVEL_BOAT",
	"BG_RESI_FEAR", "BG_RESI_SUPPRESSION", "BG_RESI_PHYSICAL", "BG_RESI_ALCOHOL", "BG_RESI_DISEASE", "BG_PERC_INTERROGATION",
	"BG_PERC_GUARD", "BG_PERC_PRICES_GUNS", "BG_PERC_PRICES", "BG_PERC_CAPITULATION", "BG_PERC_SPEED_RUNNING", "BG_PERC_BANDAGING",
	"BG_PERC_REGEN_ENERGY", "BG_PERC_CARRYSTRENGTH", "BG_PERC_FOOD", "BG_PERC_WATER", "BG_PERC_SLEEP", "BG_PERC_DAMAGE_MELEE",
	"BG_PERC_CTH_BLADE", "BG_PERC_CAMO", "BG_PERC_STEALTH", "BG_PERC_CTH_MAX", "BG_PERC_HEARING_NIGHT", "BG_PERC_HEARING_DAY",
	"BG_PERC_DISARM", "BG_PERC_SAM_CTH", "BG_PERC_APPROACH_FRIENDLY", "BG_PERC_APPROACH_DIRECT", "BG_PERC_APPROACH_THREATEN", "BG_PERC_APPROACH_RECRUIT",
	"BG_BONUS_BREACHINGCHARGE", "BG_PERC_CTH_CREATURE", "BG_PERC_INSURANCE", "BG_PERC_SPOTTER", "BG_PERC_DISEASE_DIAGNOSE", "BG_PERC_DISEASE_TREAT",
	"BG_TRACKER_ABILITY", "BG_AMBUSH_RADIUS", "BG_SNAKEDEFENSE", "BG_DISLIKEBG", "BG_SMOKERTYPE", "BG_CROUCHEDDEFENSE",
	"BG_FORTIFY_ASSIGNMENT", "BG_HACKERSKILL", "BG_BURIAL_ASSIGNMENT", "BG_ADMINISTRATION_ASSIGNMENT", "BG_EXPLORATION_ASSIGNMENT",
};
static_assert( sizeof( gszBackgroundValues ) / sizeof( gszBackgroundValues[ 0 ] ) == BG_MAX, "1.13's list of background properties changed" );

static const CHAR16* NationalityName( INT32 iNationality )
{
	return( ( iNationality >= 0 && iNationality < NUM_NATIONALITIES ) ? szNationalityText[ iNationality ] : L"none" );
}

// "background": every property of the character's background that is not 0, by name, and the values of his own that
// 1.13 weighs with them. Reads the tables only, so it works for anybody.
static void WriteBackgroundValues( UINT32 uiProfile )
{
	const MERCPROFILESTRUCT& profile = gMercProfiles[ uiProfile ];
	std::string values;
	char szOne[ 64 ];
	if ( profile.usBackground < NUM_BACKGROUND )
	{
		const BACKGROUND_VALUES& background = zBackground[ profile.usBackground ];
		for ( UINT32 uiValue = 0; uiValue < BG_MAX; ++uiValue )
			if ( background.value[ uiValue ] != 0 )
			{
				sprintf( szOne, " %s=%d", gszBackgroundValues[ uiValue ], (INT32)background.value[ uiValue ] );
				values += szOne;
			}
		if ( background.uiFlags & BACKGROUND_ANIMALFRIEND )
			values += " BACKGROUND_ANIMALFRIEND";
		sprintf( szOne, "; all flags 0x%I64x", (unsigned __int64)background.uiFlags );
		values += szOne;
	}
	Log( "BACKGROUND profile %u values:%s", uiProfile, values.c_str() );
	Log( "BACKGROUND profile %u \"%ls\": traits %d %d %d %d, disability %d, character %d, nationality %d \"%ls\", hated nationality %d \"%ls\" (care %d)",
		uiProfile, profile.zNickname, (INT32)profile.bSkillTraits[ 0 ], (INT32)profile.bSkillTraits[ 1 ], (INT32)profile.bSkillTraits[ 2 ],
		(INT32)profile.bSkillTraits[ 3 ], (INT32)profile.bDisability, (INT32)profile.bCharacterTrait, (INT32)profile.bNationality,
		NationalityName( profile.bNationality ), (INT32)profile.bHatedNationality, NationalityName( profile.bHatedNationality ),
		(INT32)profile.bHatedNationalityCareLevel );
}

static SOLDIERTYPE* MercOnTeam( UINT32 uiProfile )
{
	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)uiProfile, FALSE );
	return( ( pSoldier && pSoldier->bActive && pSoldier->bTeam == OUR_TEAM ) ? pSoldier : NULL );
}

// "backgrounduse": what 1.13's own functions make of a merc's background. GetAdministrationModifier is the help the
// merc gets from others' administration of his sector; the background's own worth is in GetAdministrationPoints,
// which answers for a merc on that assignment only, so he is put on it for the question and back at once.
static void WriteBackgroundUse( UINT32 uiProfile, UINT32 uiOther )
{
	SOLDIERTYPE* pSoldier = MercOnTeam( uiProfile );
	if ( !pSoldier )
	{
		Log( "BACKGROUNDUSE profile %u: FAULT, not on the team", uiProfile );
		return;
	}
	const INT8 bAssignment = pSoldier->bAssignment;
	pSoldier->bAssignment = ADMINISTRATION;
	const UINT32 uiPoints = pSoldier->GetAdministrationPoints();
	pSoldier->bAssignment = bAssignment;
	Log( "BACKGROUNDUSE profile %u \"%ls\": water snake defence %d%%, disease diagnosis %d, administration modifier %.2f, administration points %u (as if on that assignment), hacking %d",
		uiProfile, gMercProfiles[ uiProfile ].zNickname, (INT32)pSoldier->GetWaterSnakeDefenseChance(), (INT32)pSoldier->GetDiseaseDiagnosePoints(),
		(double)pSoldier->GetAdministrationModifier(), uiPoints,
		(INT32)pSoldier->GetInteractiveActionSkill( pSoldier->sGridNo, (UINT8)pSoldier->pathing.bLevel, INTERACTIVE_STRUCTURE_HACKABLE ) );
	if ( uiOther == VR_TEST_NO_VALUE )
		return;
	SOLDIERTYPE* pOther = MercOnTeam( uiOther );
	if ( !pOther )
	{
		Log( "BACKGROUNDUSE profile %u: FAULT, the other one is not on the team", uiOther );
		return;
	}
	Log( "BACKGROUNDUSE profile %u \"%ls\" (smoker type %d) thinks %d of profile %u \"%ls\" (smoker type %d), who thinks %d of him", uiProfile,
		gMercProfiles[ uiProfile ].zNickname, (INT32)pSoldier->GetBackgroundValue( BG_SMOKERTYPE ), (INT32)SoldierRelation( pSoldier, pOther ), uiOther,
		gMercProfiles[ uiOther ].zNickname, (INT32)pOther->GetBackgroundValue( BG_SMOKERTYPE ), (INT32)SoldierRelation( pOther, pSoldier ) );
}

// Lets one generated soldier shout "alert" as a voice taunt: of a civilian group, of the army (1000) or of the
// militia (1001); the one nearest to a merc of the player's team, so that the shout can be heard. Shows whether the
// game finds a recording for him and, where a taunt travels as a noise, whether the team heard a recording played.
// "woman": a man of that kind is made a woman for the moment (body REGFEMALE) and given a battle sound set again,
// to see what a woman of the kind gets. "friendly": no shout; the log says which taunts a friendly member may
// shout (VRFriendlyMemberTaunts): at the nearest merc, at the nearest soldier of the army, and with nobody aimed at.
// "personalities": no shout; for every generated man and woman of that kind in the sector, the log gives his
// attitude, the personality it makes (VRTauntPersonality), whether he speaks in a new voice and its folder, and how
// many of the loaded written taunts the personalities table gives him, takes from him, or leaves to 1.13's choice
// by attitude (VRTauntFitsSpeaker).
static void ListTauntPersonalities( UINT32 uiWho )
{
	const UINT8 ubTeam = ( uiWho == 1000 ) ? ENEMY_TEAM : ( ( uiWho == 1001 ) ? MILITIA_TEAM : CIV_TEAM );
	static const char* szAttitude[] = { "defensive", "brave solo", "brave aid", "cunning solo", "cunning aid", "aggressive", "max", "attack slay only" };
	const BOOLEAN fMilitia = ( ubTeam == MILITIA_TEAM );
	INT32 iCount[ VR_NUM_PERSONALITIES + 1 ] = { 0 };	// the army's, or the militia's (fewer)
	INT32 iCensored = 0;	// taunts that came with a censored text (1.13 never read them: Tactical/XML_Taunts.cpp)
	for ( UINT16 i = 0; i < num_found_taunt; ++i )
		if ( zTaunt[ i ].szCensoredText[ 0 ] != 0 )
			++iCensored;
	Log( "PERSONALITIES kind %u: the table holds %d lines, %d written taunts are loaded, %d of them with a censored text, voice taunts are %s",
		uiWho, fMilitia ? VRMilitiaTauntLines() : VRTauntPersonalityLines(), (INT32)num_found_taunt, iCensored, gTauntsSettings.fTauntVoice ? "on" : "off" );
	for ( SoldierID id = gTacticalStatus.Team[ ubTeam ].bFirstID; id <= gTacticalStatus.Team[ ubTeam ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( !pSoldier->bActive || !pSoldier->bInSector || pSoldier->ubProfile != NO_PROFILE )
			continue;
		if ( ubTeam == CIV_TEAM && pSoldier->ubCivilianGroup != uiWho )
			continue;
		const INT8 bPersonality = fMilitia ? VRMilitiaPersonality( pSoldier ) : VRTauntPersonality( pSoldier );
		++iCount[ ( bPersonality < 0 ) ? VR_NUM_PERSONALITIES : bPersonality ];
		CHAR8 szFolder[ 200 ];
		const BOOLEAN fWritten = VRWrittenTauntVoice( pSoldier, szFolder );
		INT32 iYes = 0, iNo = 0, iAttitude = 0;
		for ( UINT16 i = 0; i < num_found_taunt; ++i )
		{
			const INT8 bFits = VRTauntFitsSpeaker( pSoldier, zTaunt[ i ].szText );
			if ( bFits > 0 ) ++iYes; else if ( bFits == 0 ) ++iNo; else ++iAttitude;
		}
		const INT32 iAtt = pSoldier->aiData.bAttitude;
		Log( "PERSONALITIES   %s class %d body %d: attitude %s, personality %s, %s; lines: %d his, %d another's, %d by attitude",
			Describe( pSoldier ).c_str(), (INT32)pSoldier->ubSoldierClass, (INT32)pSoldier->ubBodyType,
			( iAtt >= 0 && iAtt <= 7 ) ? szAttitude[ iAtt ] : "?", fMilitia ? VRMilitiaPersonalityName( bPersonality ) : VRPersonalityName( bPersonality ),
			fWritten ? szFolder : "no new voice (recorded voice, or his voice not recorded yet)", iYes, iNo, iAttitude );
	}
	if ( fMilitia )
		Log( "PERSONALITIES   in all: OverTheirHead %d, Confident %d, Heroic %d, Vengeful %d, none %d",
			iCount[ VR_OVER_THEIR_HEAD ], iCount[ VR_CONFIDENT ], iCount[ VR_HEROIC ], iCount[ VR_VENGEFUL ], iCount[ VR_NUM_PERSONALITIES ] );
	else
		Log( "PERSONALITIES   in all: Professional %d, Smartmouth %d, Brute %d, Hotshot %d, none %d",
			iCount[ VR_PROFESSIONAL ], iCount[ VR_SMARTMOUTH ], iCount[ VR_BRUTE ], iCount[ VR_HOTSHOT ], iCount[ VR_NUM_PERSONALITIES ] );
}

// "written": for each new voice heard among the generated people of that kind in the sector (one soldier per voice
// folder), the soldier says the first loaded written taunt that is his (VRTauntFitsSpeaker) and recorded in his voice,
// played straight to the speakers rather than as a noise a merc must hear (VRSayWrittenTaunt); the log gives the
// line, the recording and the words shown with it.
static void SayWrittenTaunts( UINT32 uiWho )
{
	const UINT8 ubTeam = ( uiWho == 1000 ) ? ENEMY_TEAM : ( ( uiWho == 1001 ) ? MILITIA_TEAM : CIV_TEAM );
	std::vector<std::string> done;
	INT32 iSpeakers = 0;
	const BOOLEAN fWasNoise = gTauntsSettings.fTauntMakeNoise;
	gTauntsSettings.fTauntMakeNoise = FALSE;
	for ( SoldierID id = gTacticalStatus.Team[ ubTeam ].bFirstID; id <= gTacticalStatus.Team[ ubTeam ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( !pSoldier->bActive || !pSoldier->bInSector || pSoldier->stats.bLife < OKLIFE || pSoldier->ubProfile != NO_PROFILE )
			continue;
		if ( ubTeam == CIV_TEAM && pSoldier->ubCivilianGroup != uiWho )
			continue;
		CHAR8 szFolder[ 200 ];
		if ( !VRWrittenTauntVoice( pSoldier, szFolder ) )
			continue;
		if ( std::find( done.begin(), done.end(), std::string( szFolder ) ) != done.end() )
			continue;
		done.push_back( szFolder );
		++iSpeakers;
		INT32 iRecorded = 0;
		INT32 iChosen = -1;
		for ( UINT16 i = 0; i < num_found_taunt; ++i )
		{
			if ( VRTauntFitsSpeaker( pSoldier, zTaunt[ i ].szText ) <= 0 )
				continue;
			CHAR8 szFile[ 260 ];
			sprintf( szFile, "%s%08x.ogg", szFolder, VRWrittenTauntKey( zTaunt[ i ].szText ) );
			if ( !FileExists( szFile ) )
				continue;
			++iRecorded;
			if ( iChosen < 0 )
				iChosen = i;
		}
		if ( iChosen < 0 )
		{
			Log( "WRITTEN %s, personality %s, voice %s: none of his lines is recorded", Describe( pSoldier ).c_str(),
				( ubTeam == MILITIA_TEAM ) ? VRMilitiaPersonalityName( VRMilitiaPersonality( pSoldier ) ) : VRPersonalityName( VRTauntPersonality( pSoldier ) ), szFolder );
			continue;
		}
		INT32 iWordsBefore = 0, iWordsAfter = 0;
		VRLastShownVoiceTauntWords( &iWordsBefore );
		const BOOLEAN fSaid = VRSayWrittenTaunt( pSoldier, zTaunt[ iChosen ].szText );
		const std::wstring words = VRLastShownVoiceTauntWords( &iWordsAfter );
		const std::wstring text = zTaunt[ iChosen ].szText;
		Log( "WRITTEN %s, personality %s, voice %s: %d of his lines are recorded; line \"%s\", recording %08x.ogg %s; words shown: %s",
			Describe( pSoldier ).c_str(), ( ubTeam == MILITIA_TEAM ) ? VRMilitiaPersonalityName( VRMilitiaPersonality( pSoldier ) ) : VRPersonalityName( VRTauntPersonality( pSoldier ) ), szFolder, iRecorded,
			std::string( text.begin(), text.end() ).c_str(), VRWrittenTauntKey( zTaunt[ iChosen ].szText ),
			fSaid ? "played" : "NOT played", ( iWordsAfter > iWordsBefore ) ? std::string( words.begin(), words.end() ).c_str() : "none" );
	}
	gTauntsSettings.fTauntMakeNoise = fWasNoise;
	Log( "WRITTEN in all: %d voices heard", iSpeakers );
}

// "taunt militia place": eight militia of each rank join the sector the squad is in, through 1.13's own way of
// bringing the sector's militia into the battle (StrategicAddMilitiaToSector, then ResetMilitia).
static void PlaceTestMilitia()
{
	StrategicAddMilitiaToSector( gWorldSectorX, gWorldSectorY, GREEN_MILITIA, 8 );
	StrategicAddMilitiaToSector( gWorldSectorX, gWorldSectorY, REGULAR_MILITIA, 8 );
	StrategicAddMilitiaToSector( gWorldSectorX, gWorldSectorY, ELITE_MILITIA, 8 );
	gfStrategicMilitiaChangesMade = TRUE;
	ResetMilitia();
	INT32 iCount[ 3 ] = { 0 }, iWomen = 0;
	for ( SoldierID id = gTacticalStatus.Team[ MILITIA_TEAM ].bFirstID; id <= gTacticalStatus.Team[ MILITIA_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( !pSoldier->bActive || !pSoldier->bInSector )
			continue;
		switch ( pSoldier->ubSoldierClass )
		{
			case SOLDIER_CLASS_GREEN_MILITIA:	++iCount[ 0 ];	break;
			case SOLDIER_CLASS_REG_MILITIA:		++iCount[ 1 ];	break;
			case SOLDIER_CLASS_ELITE_MILITIA:	++iCount[ 2 ];	break;
		}
		if ( pSoldier->ubBodyType == REGFEMALE )
			++iWomen;
	}
	Log( "MILITIA placed in the sector: %d green, %d regular, %d veteran in tactical, %d of them women", iCount[ 0 ], iCount[ 1 ], iCount[ 2 ], iWomen );
}

// "taunt <kind> killexplosion": the shout for a kill by an explosion (VRVoiceTauntName). Per voice of that kind the
// name asked for after such a kill; then a soldier whose voice has the recording, and one whose voice has not,
// shout over the nearest merc as if an explosion had just killed him.
static void TryKillByExplosionTaunt( UINT8 ubTeam, UINT32 uiWho )
{
	SOLDIERTYPE* pWith = NULL;
	SOLDIERTYPE* pWithout = NULL;
	std::string folderListed;

	for ( SoldierID id = gTacticalStatus.Team[ ubTeam ].bFirstID; id <= gTacticalStatus.Team[ ubTeam ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( !pSoldier->bActive || !pSoldier->bInSector || pSoldier->stats.bLife < OKLIFE || pSoldier->ubProfile != NO_PROFILE )
			continue;
		if ( pSoldier->ubBodyType > REGFEMALE || ( ubTeam == CIV_TEAM && pSoldier->ubCivilianGroup != uiWho ) )
			continue;

		CHAR8 szFolder[ 256 ] = "";
		if ( !VRVoiceTauntFolder( pSoldier, szFolder ) )
			continue;

		// his voice as PlayVoiceTaunt chooses it: the numbered folders with an "alert" shout are counted
		CHAR8 szFile[ 400 ];
		INT32 iVoices = 0;
		for ( INT32 i = 1; i < 100; ++i )
		{
			sprintf( szFile, "%s%02d\\alert.ogg", szFolder, i );
			if ( !FileExists( szFile ) )
				break;
			iVoices = i;
		}
		if ( iVoices < 1 )
			continue;

		INT32 iToMerc = 0;
		SOLDIERTYPE* pDead = NearestMerc( pSoldier, &iToMerc );
		if ( folderListed != szFolder && pDead != NULL )
		{
			folderListed = szFolder;
			const UINT8 ubOldReason = pDead->ubLastDamageReason;
			pDead->ubLastDamageReason = TAKE_DAMAGE_EXPLOSION;
			std::string line;
			for ( INT32 i = 1; i <= iVoices; ++i )
			{
				CHAR8 szVoice[ 300 ];
				sprintf( szVoice, "%s%02d\\", szFolder, i );
				CHAR8 szPart[ 80 ];
				sprintf( szPart, " %02d=%s", i, VRVoiceTauntName( szVoice, TAUNT_KILL_GUNFIRE, pDead, "KILL_GUNFIRE" ) );
				line += szPart;
			}
			pDead->ubLastDamageReason = ubOldReason;
			Log( "KILLEXPLOSION %s: %d voices; asked for after a kill by an explosion where 1.13 asks for KILL_GUNFIRE:%s", szFolder, iVoices, line.c_str() );
		}

		sprintf( szFile, "%s%02d\\KILL_EXPLOSION.ogg", szFolder, 1 + pSoldier->ubID % iVoices );
		// one who plays recordings in the game is wanted, not one of those who say written lines in a new voice
		SOLDIERTYPE** ppKind = FileExists( szFile ) ? &pWith : &pWithout;
		if ( *ppKind == NULL || ( VRSpeaksWrittenTaunts( *ppKind ) && !VRSpeaksWrittenTaunts( pSoldier ) ) )
			*ppKind = pSoldier;
	}

	if ( pWith == NULL )
		Log( "KILLEXPLOSION nobody of that kind (%u) in the sector has a voice with the recording", uiWho );

	// played straight to the speakers for the step, so that the words shown tell which recording it was; as a noise
	// (TAUNT_MAKE_NOISE) it would have to be heard by a merc first
	const BOOLEAN fOldMakeNoise = gTauntsSettings.fTauntMakeNoise;
	gTauntsSettings.fTauntMakeNoise = FALSE;

	SOLDIERTYPE* pSpeakers[ 2 ] = { pWith, pWithout };
	for ( INT32 i = 0; i < 2; ++i )
	{
		SOLDIERTYPE* pSpeaker = pSpeakers[ i ];
		INT32 iDistance = 0;
		SOLDIERTYPE* pMerc = pSpeaker ? NearestMerc( pSpeaker, &iDistance ) : NULL;
		if ( pMerc == NULL )
			continue;

		const UINT8 ubOldReason = pMerc->ubLastDamageReason;
		for ( INT32 iReason = 0; iReason < 2; ++iReason )
		{
			pMerc->ubLastDamageReason = iReason ? TAKE_DAMAGE_GUNFIRE : TAKE_DAMAGE_EXPLOSION;

			INT32 iWordsBefore = 0, iWordsAfter = 0;
			VRLastShownVoiceTauntWords( &iWordsBefore );
			const BOOLEAN fPlayed = PlayVoiceTaunt( pSpeaker, TAUNT_KILL_GUNFIRE, pMerc );
			const std::wstring words = VRLastShownVoiceTauntWords( &iWordsAfter );

			Log( "KILLEXPLOSION %s (voice %s the recording, says written lines instead in the game: %d) over a merc last hurt by %s: shout %s; words shown: %s",
				Describe( pSpeaker ).c_str(), i ? "without" : "with", (INT32)VRSpeaksWrittenTaunts( pSpeaker ),
				iReason ? "gunfire" : "an explosion", fPlayed ? "played" : "NOT played",
				( iWordsAfter > iWordsBefore ) ? std::string( words.begin(), words.end() ).c_str() : "none" );
		}
		pMerc->ubLastDamageReason = ubOldReason;
	}
	gTauntsSettings.fTauntMakeNoise = fOldMakeNoise;
}

static void TryVoiceTaunt( UINT32 uiWho, const std::string& mode )
{
	if ( Same( mode, "place" ) )
	{
		PlaceTestMilitia();
		return;
	}
	if ( Same( mode, "personalities" ) )
	{
		ListTauntPersonalities( uiWho );
		return;
	}
	if ( Same( mode, "written" ) )
	{
		SayWrittenTaunts( uiWho );
		return;
	}
	const UINT8 ubTeam = ( uiWho == 1000 ) ? ENEMY_TEAM : ( ( uiWho == 1001 ) ? MILITIA_TEAM : CIV_TEAM );
	if ( Same( mode, "killexplosion" ) )
	{
		TryKillByExplosionTaunt( ubTeam, uiWho );
		return;
	}
	const BOOLEAN fWoman = Same( mode, "woman" );
	SOLDIERTYPE* pChosen = NULL;
	INT32 iChosenDistance = 99999;

	for ( SoldierID id = gTacticalStatus.Team[ ubTeam ].bFirstID; id <= gTacticalStatus.Team[ ubTeam ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( !pSoldier->bActive || !pSoldier->bInSector || pSoldier->stats.bLife < OKLIFE || pSoldier->ubProfile != NO_PROFILE )
			continue;
		if ( pSoldier->ubBodyType > ( fWoman ? STOCKYMALE : REGFEMALE ) || ( ubTeam == CIV_TEAM && pSoldier->ubCivilianGroup != uiWho ) )
			continue;

		INT32 iDistance;
		NearestMerc( pSoldier, &iDistance );
		if ( iDistance < iChosenDistance )
		{
			pChosen = pSoldier;
			iChosenDistance = iDistance;
		}
	}

	if ( pChosen == NULL )
	{
		Log( "TAUNT nobody of that kind (%u) is in the sector with a body that taunts%s", uiWho, fWoman ? " and is a man" : "" );
		return;
	}

	if ( Same( mode, "friendly" ) )
	{
		const INT8 bWasNeutral = pChosen->aiData.bNeutral;
		pChosen->aiData.bNeutral = TRUE;

		INT32 iDistance;
		SOLDIERTYPE* pMerc = NearestMerc( pChosen, &iDistance );
		SOLDIERTYPE* pArmy = NULL;
		for ( SoldierID id = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; id <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID && !pArmy; ++id )
		{
			SOLDIERTYPE* pSoldier = id;
			if ( pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife >= OKLIFE )
				pArmy = pSoldier;
		}

		Log( "TAUNT %s (neutral %d in the game, counted as friendly here), voice taunts %s: a friendly member may shout "
			"\"got missed by gunfire\" at the nearest merc: %s; at a soldier of the army: %s; \"bleeding\" with nobody aimed at: %s; "
			"\"alert\" with nobody aimed at: %s",
			Describe( pChosen ).c_str(), (INT32)bWasNeutral, gTauntsSettings.fTauntVoice ? "on" : "off",
			pMerc ? ( VRFriendlyMemberTaunts( pChosen, TAUNT_GOT_MISSED_GUNFIRE, pMerc ) ? "yes" : "no" ) : "no merc in the sector",
			pArmy ? ( VRFriendlyMemberTaunts( pChosen, TAUNT_GOT_MISSED_GUNFIRE, pArmy ) ? "yes" : "no" ) : "no soldier of the army in the sector",
			VRFriendlyMemberTaunts( pChosen, TAUNT_GOT_HIT_BLOODLOSS, NULL ) ? "yes" : "no",
			VRFriendlyMemberTaunts( pChosen, TAUNT_ALERT, NULL ) ? "yes" : "no" );

		pChosen->aiData.bNeutral = bWasNeutral;
		return;
	}

	const UINT8 ubOldBody = pChosen->ubBodyType;
	const UINT8 ubOldSet = pChosen->ubBattleSoundID;
	if ( fWoman )
	{
		pChosen->ubBodyType = REGFEMALE;
		pChosen->ubBattleSoundID = 6;	// one of 1.13's women's sets, as the game gives a woman before V:R's choice
		VRChooseBattleSoundSet( pChosen );
	}

	CHAR8 szFolder[ 256 ];
	strcpy( szFolder, "" );
	const BOOLEAN fOwnFolder = VRVoiceTauntFolder( pChosen, szFolder );
	INT32 iHeardBefore = 0, iHeardAfter = 0;
	VRLastHeardVoiceTaunt( &iHeardBefore );
	INT32 iWordsBefore = 0, iWordsAfter = 0;
	VRLastShownVoiceTauntWords( &iWordsBefore );
	const BOOLEAN fPlayed = PlayVoiceTaunt( pChosen, TAUNT_ALERT, NULL );
	const std::string heard = VRLastHeardVoiceTaunt( &iHeardAfter );
	Log( "TAUNT %s rank %d body %d%s, %d tiles from the nearest merc: voice taunts are %s, battle sound set %d, V:R voice folder %s, "
		"the \"alert\" shout was %s",
		Describe( pChosen ).c_str(), (INT32)pChosen->ubSoldierClass, (INT32)pChosen->ubBodyType, fWoman ? " (a man made a woman for this step)" : "",
		iChosenDistance, gTauntsSettings.fTauntVoice ? "on" : "off", (INT32)pChosen->ubBattleSoundID, fOwnFolder ? szFolder : "none",
		fPlayed ? "played" : "NOT played" );
	// With TAUNT_MAKE_NOISE the shout is a noise; the merc who hears it plays the recording, or, if the name is not
	// taken for one, shows the name as the words in a speech bubble and the message log
	if ( gTauntsSettings.fTauntMakeNoise )
		Log( "TAUNT   heard by the team as a noise: %s%s", ( iHeardAfter > iHeardBefore ) ? "recording played, " :
			"no recording played (nobody heard it, or its name is shown as text)", ( iHeardAfter > iHeardBefore ) ? heard.c_str() : "" );

	// the words of the recording (VRShowVoiceTauntWords): shown with it, or none (a groan, or not written down)
	const std::wstring words = VRLastShownVoiceTauntWords( &iWordsAfter );
	Log( "TAUNT   words shown: %s", ( iWordsAfter > iWordsBefore ) ? std::string( words.begin(), words.end() ).c_str() : "none" );

	if ( fWoman )
	{
		pChosen->ubBodyType = ubOldBody;
		pChosen->ubBattleSoundID = ubOldSet;
	}
}

// Puts a merc on a tile that lies inside a room, two to seven tiles from a member of a civilian group
// who has a clear line of sight to it, and turns that member to face it. For the rooms of Kingpin's fort.
static void PutIntoRoom( ProfileID profile, UINT8 ubCivilianGroup )
{
	SOLDIERTYPE* pMerc = FindSoldierByProfileID( profile, FALSE );
	SOLDIERTYPE* pWatcher = NULL;
	INT32 sBest = NOWHERE;
	INT32 iBestDistance = 999;
	INT32 iMembers = 0, iMembersInRooms = 0;
	UINT16 usRoom = 0;

	if ( !pMerc )
	{
		Log( "  profile %d is not in the sector", (INT32)profile );
		return;
	}

	for ( SoldierID id = gTacticalStatus.Team[ CIV_TEAM ].bFirstID; id <= gTacticalStatus.Team[ CIV_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pGoon = id;
		if ( !pGoon->bActive || !pGoon->bInSector || pGoon->stats.bLife < OKLIFE || pGoon->ubCivilianGroup != ubCivilianGroup )
			continue;

		++iMembers;
		if ( InARoom( pGoon->sGridNo, &usRoom ) )
			++iMembersInRooms;

		for ( INT32 dy = -7; dy <= 7; ++dy )
		{
			for ( INT32 dx = -7; dx <= 7; ++dx )
			{
				const INT32 sTile = pGoon->sGridNo + dx + dy * WORLD_COLS;
				if ( sTile < 0 || sTile >= WORLD_MAX )
					continue;

				// a tile that wrapped round the edge of the map is far away by this measure, and dropped
				const INT32 iDistance = PythSpacesAway( pGoon->sGridNo, sTile );
				if ( iDistance < 2 || iDistance > 7 || iDistance >= iBestDistance )
					continue;

				if ( !InARoom( sTile, &usRoom ) || !NewOKDestination( pMerc, sTile, TRUE, 0 ) )
					continue;
				if ( SoldierTo3DLocationLineOfSightTest( pGoon, sTile, 0, 2, TRUE ) <= 0 )
					continue;

				sBest = sTile;
				iBestDistance = iDistance;
				pWatcher = pGoon;
			}
		}
	}

	if ( !pWatcher )
	{
		Log( "INTOROOM no room tile in sight of any of the %d members of group %d (%d of them stand in rooms)", iMembers, (INT32)ubCivilianGroup, iMembersInRooms );
		return;
	}

	const UINT8 ubDirection = GetDirectionFromGridNo( sBest, pWatcher );
	pWatcher->EVENT_SetSoldierDirection( ubDirection );
	pWatcher->EVENT_SetSoldierDesiredDirection( ubDirection );

	InARoom( sBest, &usRoom );
	const INT32 sFrom = pMerc->sGridNo;
	const BOOLEAN fMoved = TeleportSoldier( pMerc, sBest, TRUE );
	Log( "INTOROOM profile %d from tile %d to tile %d in room %d: %s; %d tiles from a member of group %d at tile %d, who now faces him; disguised %d; %d members, %d in rooms",
		(INT32)profile, sFrom, sBest, (INT32)usRoom, fMoved ? "moved" : "NOT moved", iBestDistance, (INT32)ubCivilianGroup, (INT32)pWatcher->sGridNo,
		(INT32)( ( pMerc->usSoldierFlagMask & ( SOLDIER_COVERT_CIV | SOLDIER_COVERT_SOLDIER ) ) != 0 ), iMembers, iMembersInRooms );
}

// Sets off an explosive on a wall of a room: the wall tile that is farthest from every living soldier.
static void BlowUpRoomWall( UINT16 usItem )
{
	INT32 sBest = NOWHERE;
	INT32 iBestDistance = -1;
	INT32 iWalls = 0;
	UINT16 usRoom = 0;

	for ( INT32 sTile = 0; sTile < WORLD_MAX; ++sTile )
	{
		if ( !InARoom( sTile, &usRoom ) || !FindStructure( sTile, STRUCTURE_WALL ) )
			continue;
		++iWalls;

		INT32 iNearest = 999;
		for ( UINT32 uiSlot = 0; uiSlot < guiNumMercSlots; ++uiSlot )
		{
			const SOLDIERTYPE* pSoldier = MercSlots[ uiSlot ];
			if ( pSoldier && pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife > 0 )
				iNearest = __min( iNearest, (INT32)PythSpacesAway( sTile, pSoldier->sGridNo ) );
		}
		if ( iNearest > iBestDistance )
		{
			iBestDistance = iNearest;
			sBest = sTile;
		}
	}

	if ( sBest == NOWHERE )
	{
		Log( "BLOWWALL no room tile with a wall on it in this sector" );
		return;
	}

	INT16 sX = 0, sY = 0;
	ConvertGridNoToCenterCellXY( sBest, &sX, &sY );
	InARoom( sBest, &usRoom );
	Log( "BLOWWALL item %d goes off at tile %d, a wall of room %d, %d tiles from the nearest soldier (%d wall tiles of rooms in the sector)",
		(INT32)usItem, sBest, (INT32)usRoom, iBestDistance, iWalls );
	IgniteExplosion( NOBODY, sX, sY, 0, sBest, usItem, 0 );
}

// One line per civilian group that has members in the sector: how many live, how many of them are
// hostile, and the side they are on. Then the same count for the army and the player's squad.
static void WriteCivReport( const char* pLabel )
{
	std::string line;
	char part[96];

	for ( UINT32 group = 0; group < NUM_CIV_GROUPS; ++group )
	{
		INT32 iAlive = 0, iHostile = 0, iSide = -1;
		for ( SoldierID id = gTacticalStatus.Team[ CIV_TEAM ].bFirstID; id <= gTacticalStatus.Team[ CIV_TEAM ].bLastID; ++id )
		{
			const SOLDIERTYPE* pSoldier = id;
			if ( !pSoldier->bActive || !pSoldier->bInSector || pSoldier->stats.bLife <= 0 || pSoldier->ubCivilianGroup != group )
				continue;
			++iAlive;
			if ( !pSoldier->aiData.bNeutral )
				++iHostile;
			iSide = pSoldier->bSide;
		}
		if ( iAlive > 0 )
		{
			sprintf( part, " group%u(alive=%d hostile=%d side=%d flag=%d)", group, iAlive, iHostile, iSide, (INT32)gTacticalStatus.fCivGroupHostile[ group ] );
			line += part;
		}
	}

	static const UINT8 teams[] = { ENEMY_TEAM, OUR_TEAM, MILITIA_TEAM };
	static const char* names[] = { "army", "squad", "militia" };
	for ( UINT32 i = 0; i < 3; ++i )
	{
		INT32 iAlive = 0;
		for ( SoldierID id = gTacticalStatus.Team[ teams[i] ].bFirstID; id <= gTacticalStatus.Team[ teams[i] ].bLastID; ++id )
		{
			const SOLDIERTYPE* pSoldier = id;
			if ( pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife > 0 )
				++iAlive;
		}
		sprintf( part, " %s=%d", names[i], iAlive );
		line += part;
	}

	Log( "CIVS %s: sector %c%d combat=%d%s", pLabel, (char)( 'A' + gWorldSectorY - 1 ), (INT32)gWorldSectorX,
		( gTacticalStatus.uiFlags & INCOMBAT ) ? 1 : 0, line.c_str() );
}

static const char* TeamName( INT8 bTeam )
{
	switch ( bTeam )
	{
		case OUR_TEAM:		return( "squad" );
		case ENEMY_TEAM:	return( "army" );
		case CREATURE_TEAM:	return( "creature" );
		case MILITIA_TEAM:	return( "militia" );
		case CIV_TEAM:		return( "civ" );
	}
	return( "other" );
}

// "civ group131 side10 profile704" for the log
static std::string Describe( const SOLDIERTYPE* pSoldier )
{
	char text[96];
	sprintf( text, "%s group%d side%d", TeamName( pSoldier->bTeam ), (INT32)pSoldier->ubCivilianGroup, (INT32)pSoldier->bSide );
	std::string result( text );
	if ( pSoldier->ubProfile != NO_PROFILE )
	{
		sprintf( text, " profile%d", (INT32)pSoldier->ubProfile );
		result += text;
	}
	return( result );
}

// Every soldier in the sector who has a profile: number, nickname from the profile table, team, group,
// side, life, the face number of the profile.
static void WriteProfileReport( const char* pLabel )
{
	INT32 iCount = 0;

	Log( "PROFILES %s: sector %c%d", pLabel, (char)( 'A' + gWorldSectorY - 1 ), (INT32)gWorldSectorX );
	for ( UINT32 uiLoop = 0; uiLoop < guiNumMercSlots; ++uiLoop )
	{
		const SOLDIERTYPE* pSoldier = MercSlots[ uiLoop ];
		if ( !pSoldier || !pSoldier->bActive || !pSoldier->bInSector || pSoldier->ubProfile == NO_PROFILE )
			continue;

		const MERCPROFILESTRUCT& profile = gMercProfiles[ pSoldier->ubProfile ];
		Log( "  PROFILE %d \"%ls\" %s neutral=%d life=%d face=%d tile=%d home=%c%d", (INT32)pSoldier->ubProfile, profile.zNickname,
			Describe( pSoldier ).c_str(), (INT32)pSoldier->aiData.bNeutral, (INT32)pSoldier->stats.bLife, (INT32)profile.ubFaceIndex, (INT32)pSoldier->sGridNo,
			( profile.sSectorY > 0 ) ? (char)( 'A' + profile.sSectorY - 1 ) : '-', (INT32)profile.sSectorX );
		++iCount;
	}
	Log( "PROFILES %s: %d with a profile", pLabel, iCount );
}

// Logs every hit and every death in which a civilian, or an enemy tank, jeep or robot, is the victim or the
// attacker, so the log shows who fights whom (for a vehicle or robot also the attacker's weapon).
static void WatchFights( void )
{
	static std::vector<INT16> lastLife;

	if ( guiCurrentScreen != GAME_SCREEN )
		return;

	if ( lastLife.size() != TOTAL_SOLDIERS )
		lastLife.assign( TOTAL_SOLDIERS, -1 );

	for ( UINT32 uiLoop = 0; uiLoop < guiNumMercSlots; ++uiLoop )
	{
		const SOLDIERTYPE* pSoldier = MercSlots[ uiLoop ];
		if ( !pSoldier || !pSoldier->bActive || !pSoldier->bInSector || pSoldier->ubID >= TOTAL_SOLDIERS )
			continue;

		INT16& sBefore = lastLife[ pSoldier->ubID ];
		INT16 sNow = pSoldier->stats.bLife;

		if ( sBefore > 0 && sNow < sBefore )
		{
			const SOLDIERTYPE* pAttacker = ( pSoldier->ubAttackerID != NOBODY ) ? (const SOLDIERTYPE*)MercPtrs[ pSoldier->ubAttackerID ] : NULL;
			const BOOLEAN fMachine = ARMED_VEHICLE( pSoldier ) || ENEMYROBOT( pSoldier ) || ( pAttacker && ( ARMED_VEHICLE( pAttacker ) || ENEMYROBOT( pAttacker ) ) );
			if ( pSoldier->bTeam == CIV_TEAM || ( pAttacker && pAttacker->bTeam == CIV_TEAM ) )
			{
				Log( "  %s %s life %d->%d by %s", ( sNow <= 0 ) ? "DEATH" : "HIT", Describe( pSoldier ).c_str(), (INT32)sBefore, (INT32)sNow,
					pAttacker ? Describe( pAttacker ).c_str() : "nobody" );
			}
			else if ( fMachine )
			{
				Log( "  %s %s body %d life %d->%d by %s with weapon %d", ( sNow <= 0 ) ? "DEATH" : "HIT", Describe( pSoldier ).c_str(), (INT32)pSoldier->ubBodyType,
					(INT32)sBefore, (INT32)sNow, pAttacker ? Describe( pAttacker ).c_str() : "nobody", pAttacker ? (INT32)pAttacker->usAttackingWeapon : 0 );
			}
		}
		sBefore = sNow;
	}
}

// A line of the notes about a saved game's load (VRLoadNotes.h, VROldSave.h).
static void LogLoadStep( const CHAR8* szStep, INT32 iStart )
{
	Log( "    %-40s %10d", szStep, iStart );
}

// Logs every change of screen, message box, helicopter run and time compression, so that the log
// shows what the game did between the steps.
static void WatchGame( void )
{
	WatchFights();

	if ( VRLoadsFinished() != gVRTest.uiSeenLoads )
	{
		Log( "  a saved game was loaded to the end: %s", VRDescribeLoad().c_str() );
		gVRTest.uiSeenLoads = VRLoadsFinished();
	}
	if ( guiCurrentScreen != gVRTest.uiSeenScreen )
	{
		Log( "  screen %s -> %s", ScreenName( gVRTest.uiSeenScreen ).c_str(), ScreenName( guiCurrentScreen ).c_str() );
		gVRTest.uiSeenScreen = guiCurrentScreen;
	}
	if ( gfInMsgBox != gVRTest.fSeenMsgBox )
	{
		Log( "  message box %s", gfInMsgBox ? "opened" : "closed" );
		if ( gfInMsgBox && VRLoadIsUnfinished() )
		{
			Log( "  LOAD NOT FINISHED: %s", VRDescribeLoad().c_str() );
			Log( "  where each step of the load began to read:" );
			VRReportLoadSteps( LogLoadStep );
			Log( "  where V:R's readers of old blocks began:" );
			VRReportOldBlocks( LogLoadStep );
		}
		gVRTest.fSeenMsgBox = gfInMsgBox;
	}
	if ( gfHandleHeli != gVRTest.fSeenHeli )
	{
		Log( "  helicopter run %s", gfHandleHeli ? "started" : "ended" );
		gVRTest.fSeenHeli = gfHandleHeli;
		if ( gfHandleHeli )
			gVRTest.fHeliHappened = TRUE;
	}
	if ( giTimeCompressMode != gVRTest.iSeenTimeCompress )
	{
		Log( "  time compression %d -> %d", gVRTest.iSeenTimeCompress, giTimeCompressMode );
		gVRTest.iSeenTimeCompress = giTimeCompressMode;
	}
}

// ---------------------------------------------------------------------------------------
// pressing keys

static void PressKey( const VRTestStep& step )
{
	gVRTest.uiKey = step.uiKey;
	gVRTest.uiModifier = step.uiModifier;
	gVRTest.iKeyPhase = step.uiModifier ? 1 : 2;
	gVRTest.uiLastKeyPress = Now();
}

// One part of a key press per frame, through the same functions the window procedure calls.
// The modifier goes down a frame before the key and up a frame after it, so the game sees it held.
static void ContinueKeyPress( void )
{
	switch ( gVRTest.iKeyPhase )
	{
		case 1:	KeyDown( gVRTest.uiModifier, 0 );	gVRTest.iKeyPhase = 2;	break;
		case 2:	KeyDown( gVRTest.uiKey, 0 );		gVRTest.iKeyPhase = 3;	break;
		case 3:										gVRTest.iKeyPhase = 4;	break;
		case 4:	KeyUp( gVRTest.uiKey, 0 );			gVRTest.iKeyPhase = gVRTest.uiModifier ? 5 : 0;	break;
		case 5:	KeyUp( gVRTest.uiModifier, 0 );		gVRTest.iKeyPhase = 0;	break;
	}
}

// ---------------------------------------------------------------------------------------
// running the script

static void Finish( BOOLEAN fOk )
{
	Log( fOk ? "END ok" : "END fail" );
	if ( gVRTest.pLog )
	{
		fclose( gVRTest.pLog );
		gVRTest.pLog = NULL;
	}
	gVRTest.mode = VRMODE_DONE;
	gfProgramIsRunning = FALSE;
}

static void Fail( const VRTestStep& step, const char* pReason )
{
	Log( "FAIL %s at line %d: %s", pReason, step.iLine, step.text.c_str() );
	WriteReport( "at-failure" );
	gVRTest.mode = VRMODE_FAILED;
	gVRTest.uiFailTime = Now();
}

static void Start( void )
{
	if ( strncmp( gzCommandLine, VR_TEST_ARGUMENT, strlen( VR_TEST_ARGUMENT ) ) != 0 )
	{
		gVRTest.mode = VRMODE_OFF;
		return;
	}

	std::string script( gzCommandLine + strlen( VR_TEST_ARGUMENT ) );
	std::string log = script + ".log";

	gVRTest.mode = VRMODE_RUNNING;
	gVRTest.pLog = fopen( log.c_str(), "w" );
	gVRTest.uiSeenScreen = guiCurrentScreen;
	gVRTest.iSeenTimeCompress = giTimeCompressMode;

	Log( "test script %s, first screen %s", script.c_str(), ScreenName( guiCurrentScreen ).c_str() );

	if ( !LoadScript( script.c_str() ) )
		Finish( FALSE );
}

// --- enemy supply convoys (VRConvoys.h): the steps "convoy ..." ---

static std::string VRTestSectorText( UINT8 ubSector )
{
	if ( ubSector == 255 )
		return( "none" );
	char text[8];
	sprintf( text, "%c%d", (char)( 'A' + SECTORY( ubSector ) - 1 ), (INT32)SECTORX( ubSector ) );
	return( text );
}

static BOOLEAN VRTestIsConvoy( GROUP* pGroup )
{
	return( pGroup && pGroup->usGroupTeam == ENEMY_TEAM && pGroup->pEnemyGroup && pGroup->pEnemyGroup->ubIntention == TRANSPORT );
}

// where the convoy is: its sector, or the two it is between
static std::string VRTestConvoyWhere( GROUP* pGroup )
{
	std::string where = VRTestSectorText( (UINT8)SECTOR( pGroup->ubSectorX, pGroup->ubSectorY ) );
	if ( pGroup->fBetweenSectors )
		where = "between " + where + " and " + VRTestSectorText( (UINT8)SECTOR( pGroup->ubNextX, pGroup->ubNextY ) );
	return( where );
}

static UINT8 VRTestConvoyGoal( GROUP* pGroup )
{
	WAYPOINT* pWaypoint = pGroup->pWaypoints;
	while ( pWaypoint && pWaypoint->next )
		pWaypoint = pWaypoint->next;
	return( pWaypoint ? (UINT8)SECTOR( pWaypoint->x, pWaypoint->y ) : 255 );
}

static void VRTestLogEnemyPurse( const char* label )
{
	Log( "%s enemy money %d, fuel %d, stock jeeps %d tanks %d robots %d; reinforcement pool %d; convoys caught in the last 7 days %d (day %d %02d:%02d)",
		label, gASDResource[ ASD_MONEY ], gASDResource[ ASD_FUEL ], gASDResource[ ASD_JEEP ], gASDResource[ ASD_TANK ], gASDResource[ ASD_ROBOT ],
		giReinforcementPool, (INT32)GetAllStrategicEventsOfType( EVENT_TRANSPORT_GROUP_DEFEATED ).size(), (INT32)GetWorldDay(), (INT32)GetWorldHour(), (INT32)guiMin );
}

static void VRTestLogConvoy( const char* label, GROUP* pGroup )
{
	ENEMYGROUP* pEnemy = pGroup->pEnemyGroup;
	Log( "%s group %d: at %s, going to %s, %s; left from %s, home %s; admins %d troops %d elites %d robots %d jeeps %d tanks %d (size %d); next arrival minute %u (now %u)",
		label, (INT32)pGroup->ubGroupID, VRTestConvoyWhere( pGroup ).c_str(), VRTestSectorText( VRTestConvoyGoal( pGroup ) ).c_str(),
		VRConvoyOutbound( pGroup ) ? "outward bound" : "going home", VRTestSectorText( pGroup->ubCreatedSectorID ).c_str(),
		VRTestSectorText( VRConvoyHomeSector( pGroup ) ).c_str(), (INT32)pEnemy->ubNumAdmins, (INT32)pEnemy->ubNumTroops, (INT32)pEnemy->ubNumElites,
		(INT32)pEnemy->ubNumRobots, (INT32)pEnemy->ubNumJeeps, (INT32)pEnemy->ubNumTanks, (INT32)pGroup->ubGroupSize, pGroup->uiArrivalTime, GetWorldTotalMin() );
}

static void VRTestConvoyReport( void )
{
	std::string bases;
	for ( UINT8 i = 0; i < VRConvoyBaseCount(); ++i )
	{
		const UINT8 ubBase = VRConvoyBase( i );
		bases += ( i ? ", " : "" ) + VRTestSectorText( ubBase ) +
			( StrategicMap[ CALCULATE_STRATEGIC_INDEX( SECTORX( ubBase ), SECTORY( ubBase ) ) ].fEnemyControlled ? " (enemy's)" : " (not the enemy's)" );
	}
	Log( "CONVOY settings: enabled %d, at most %d at once, debug %d; bases %s; a convoy now leaves from %s; strategic AI headquarters %c%d; "
		"strategic AI awake %d; difficulty %d; highest progress %d, current progress %d, loot chosen at %d; jeep/tank/robot minimum progress %d/%d/%d",
		(INT32)gGameExternalOptions.fStrategicTransportGroupsEnabled, (INT32)gGameExternalOptions.iMaxSimultaneousTransportGroups,
		(INT32)gGameExternalOptions.fStrategicTransportGroupsDebug, bases.empty() ? "none (the headquarters)" : bases.c_str(),
		VRTestSectorText( VRConvoyDepartureSector() ).c_str(), (char)( 'A' + gModSettings.ubSAISpawnSectorY - 1 ), (INT32)gModSettings.ubSAISpawnSectorX,
		(INT32)gfQueenAIAwake, (INT32)gGameOptions.ubDifficultyLevel, (INT32)HighestPlayerProgressPercentage(), (INT32)CurrentPlayerProgressPercentage(), (INT32)VRConvoyLootProgress(),
		(INT32)gGameExternalOptions.usJeepMinimumProgress, (INT32)gGameExternalOptions.usTankMinimumProgress, (INT32)gGameExternalOptions.usRobotMinimumProgress );
	VRTestLogEnemyPurse( "CONVOY" );

	// the mines, and whether each is a destination now (1.13's rule in DeployTransportGroup)
	const BOOLEAN fWholeTown = ( gGameOptions.ubDifficultyLevel == DIF_LEVEL_HARD || gGameOptions.ubDifficultyLevel == DIF_LEVEL_INSANE );
	for ( INT32 i = 0; i < MAX_NUMBER_OF_MINES && i < (INT32)gMineStatus.size(); ++i )
	{
		const MINE_STATUS_TYPE& mine = gMineStatus[ i ];
		if ( mine.sSectorX < 1 )
			continue;
		const INT8 bTown = mine.bAssociatedTown;
		const BOOLEAN fLoyalty = ( bTown > 0 && bTown < NUM_TOWNS ) ? gfTownUsesLoyalty[ bTown ] : FALSE;
		const BOOLEAN fShut = IsMineShutDown( (INT8)i );
		const BOOLEAN fMineEnemy = StrategicMap[ CALCULATE_STRATEGIC_INDEX( mine.sSectorX, mine.sSectorY ) ].fEnemyControlled;
		const BOOLEAN fTownPlayer = ( bTown > 0 ) ? ( IsTownUnderCompleteControlByPlayer( bTown ) != 0 ) : FALSE;
		const BOOLEAN fTownEnemy = ( bTown > 0 ) ? ( IsTownUnderCompleteControlByEnemy( bTown ) != 0 ) : FALSE;
		const BOOLEAN fDestination = fLoyalty && !fShut && fMineEnemy && !fTownPlayer && ( !fWholeTown || fTownEnemy ) && GetMineIndexForTown( bTown ) == i;
		Log( "CONVOY mine %d at %c%d, town %d \"%ls\": town uses loyalty %d, shut down %d, mine sector the enemy's %d, town wholly the player's %d, "
			"wholly the enemy's %d: destination %d", i, (char)( 'A' + mine.sSectorY - 1 ), (INT32)mine.sSectorX, (INT32)bTown,
			( bTown > 0 && bTown < NUM_TOWNS ) ? pTownNames[ bTown ] : L"", (INT32)fLoyalty, (INT32)fShut, (INT32)fMineEnemy, (INT32)fTownPlayer,
			(INT32)fTownEnemy, (INT32)fDestination );
	}

	INT32 iConvoys = 0;
	for ( GROUP* pGroup = gpGroupList; pGroup; pGroup = pGroup->next )
	{
		if ( VRTestIsConvoy( pGroup ) )
		{
			VRTestLogConvoy( "CONVOY", pGroup );
			++iConvoys;
		}
	}
	Log( "CONVOY %d convoy(s) on the map; return orders waiting %d", iConvoys, (INT32)GetAllStrategicEventsOfType( EVENT_RETURN_TRANSPORT_GROUP ).size() );
}

struct VRTestConvoyState { std::string where; UINT8 ubGoal; BOOLEAN fOutbound; };

// the clock runs on five minutes at a time, at most this long; every change of a convoy is written down: a new one,
// one reaching or leaving a sector, one called home, one gone (with what the enemy has then). Ends early when the
// convoys there were at the start are all gone, or when a convoy or any enemy stands in the loaded sector (the game
// then opens its pre-battle panel), so that the clock never runs through a fight.
static void VRTestConvoyWatch( UINT32 uiMinutes )
{
	std::map<UINT8, VRTestConvoyState> seen;
	std::set<UINT8> watched;
	for ( GROUP* pGroup = gpGroupList; pGroup; pGroup = pGroup->next )
	{
		if ( VRTestIsConvoy( pGroup ) )
		{
			VRTestConvoyState state = { VRTestConvoyWhere( pGroup ), VRTestConvoyGoal( pGroup ), VRConvoyOutbound( pGroup ) };
			seen[ pGroup->ubGroupID ] = state;
			watched.insert( pGroup->ubGroupID );
		}
	}
	const BOOLEAN fWatching = !watched.empty();
	VRTestLogEnemyPurse( "CONVOYWATCH start:" );

	UINT32 uiWaited = 0;
	const char* pEnd = "time is up";
	while ( uiWaited < uiMinutes )
	{
		// what the enemy had before this step, to set against what it has after a convoy got home
		const INT32 iMoneyBefore = gASDResource[ ASD_MONEY ], iFuelBefore = gASDResource[ ASD_FUEL ], iPoolBefore = giReinforcementPool;
		WarpGameTime( 5 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY );
		uiWaited += 5;

		std::set<UINT8> present;
		BOOLEAN fConvoyHere = FALSE;
		for ( GROUP* pGroup = gpGroupList; pGroup; pGroup = pGroup->next )
		{
			if ( !VRTestIsConvoy( pGroup ) )
				continue;
			present.insert( pGroup->ubGroupID );
			VRTestConvoyState state = { VRTestConvoyWhere( pGroup ), VRTestConvoyGoal( pGroup ), VRConvoyOutbound( pGroup ) };
			std::map<UINT8, VRTestConvoyState>::iterator it = seen.find( pGroup->ubGroupID );
			if ( it == seen.end() )
			{
				VRTestLogConvoy( "CONVOYWATCH new", pGroup );
				VRTestLogEnemyPurse( "CONVOYWATCH" );
			}
			else if ( !it->second.fOutbound && state.fOutbound )
			{
				// group numbers are reused: the one going home got in and ended, and a new convoy left with its number
				Log( "CONVOYWATCH gone group %d, last at %s; five minutes before: enemy money %d, fuel %d, reinforcement pool %d (its number taken by a new convoy)",
					(INT32)pGroup->ubGroupID, it->second.where.c_str(), iMoneyBefore, iFuelBefore, iPoolBefore );
				VRTestLogConvoy( "CONVOYWATCH new", pGroup );
				VRTestLogEnemyPurse( "CONVOYWATCH" );
				watched.erase( pGroup->ubGroupID );
			}
			else if ( it->second.fOutbound && !state.fOutbound )
				VRTestLogConvoy( "CONVOYWATCH called home", pGroup );
			else if ( it->second.where != state.where || it->second.ubGoal != state.ubGoal )
				VRTestLogConvoy( "CONVOYWATCH moved", pGroup );
			seen[ pGroup->ubGroupID ] = state;
			if ( !pGroup->fBetweenSectors && pGroup->ubSectorX == gWorldSectorX && pGroup->ubSectorY == gWorldSectorY && gbWorldSectorZ == 0 )
				fConvoyHere = TRUE;
		}
		for ( std::map<UINT8, VRTestConvoyState>::iterator it = seen.begin(); it != seen.end(); )
		{
			if ( present.find( it->first ) == present.end() )
			{
				GROUP* pLeft = GetGroup( it->first );
				if ( pLeft && pLeft->usGroupTeam == ENEMY_TEAM && pLeft->pEnemyGroup )
					Log( "CONVOYWATCH no longer a convoy group %d, last at %s: now at %s with intention %d, going to %s", (INT32)it->first, it->second.where.c_str(),
						VRTestConvoyWhere( pLeft ).c_str(), (INT32)pLeft->pEnemyGroup->ubIntention, VRTestSectorText( VRTestConvoyGoal( pLeft ) ).c_str() );
				else
					Log( "CONVOYWATCH gone group %d, last at %s; five minutes before: enemy money %d, fuel %d, reinforcement pool %d", (INT32)it->first,
						it->second.where.c_str(), iMoneyBefore, iFuelBefore, iPoolBefore );
				VRTestLogEnemyPurse( "CONVOYWATCH" );
				watched.erase( it->first );
				it = seen.erase( it );
			}
			else
				++it;
		}

		INT32 iOnMap = 0;
		for ( SoldierID id = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; id <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID; ++id )
		{
			SOLDIERTYPE* pEnemy = id;
			if ( pEnemy->bActive && pEnemy->bInSector )
				++iOnMap;
		}
		if ( fConvoyHere )
		{
			pEnd = "a convoy is in the loaded sector";
			break;
		}
		if ( iOnMap > 0 )
		{
			pEnd = "enemies stand on the loaded map";
			break;
		}
		if ( fWatching && watched.empty() )
		{
			pEnd = "the convoys there were at the start are gone";
			break;
		}
	}
	Log( "CONVOYWATCH ended after %u minutes: %s", uiWaited, pEnd );
	VRTestLogEnemyPurse( "CONVOYWATCH end:" );
}

// what the enemies on the loaded map carry, and whether each thing would drop
static void VRTestConvoyLoot( void )
{
	for ( SoldierID id = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; id <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pEnemy = id;
		if ( !pEnemy->bActive || !pEnemy->bInSector )
			continue;
		GROUP* pGroup = pEnemy->ubGroupID ? GetGroup( pEnemy->ubGroupID ) : NULL;
		std::string items;
		INT32 iThings = 0, iUndroppable = 0;
		for ( UINT32 j = 0; j < pEnemy->inv.size(); ++j )
		{
			OBJECTTYPE& obj = pEnemy->inv[ j ];
			if ( !obj.exists() )
				continue;
			char text[160];
			sprintf( text, "%s%d %s x%d%s", items.empty() ? "" : "; ", (INT32)obj.usItem, PlainText( Item[ obj.usItem ].szItemName, 30 ).c_str(),
				(INT32)obj.ubNumberOfObjects, ( obj.fFlags & OBJECT_UNDROPPABLE ) ? " (undroppable)" : "" );
			items += text;
			++iThings;
			if ( obj.fFlags & OBJECT_UNDROPPABLE )
				++iUndroppable;
		}
		Log( "CONVOYLOOT soldier %d class %d group %d (%s), life %d: %d things, %d undroppable: %s", (INT32)pEnemy->ubID, (INT32)pEnemy->ubSoldierClass,
			(INT32)pEnemy->ubGroupID, VRTestIsConvoy( pGroup ) ? "convoy" : ( pGroup ? "other group" : "no group" ), (INT32)pEnemy->stats.bLife, iThings,
			iUndroppable, items.c_str() );
	}
}

// a deadly wound for every enemy on the loaded map (as "kill" deals one)
static void VRTestConvoyKill( void )
{
	INT32 iKilled = 0;
	for ( SoldierID id = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; id <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pEnemy = id;
		if ( !pEnemy->bActive || !pEnemy->bInSector || pEnemy->stats.bLife <= 0 )
			continue;
		pEnemy->SoldierTakeDamage( ANIM_STAND, 500, 0, ( pEnemy->flags.uiStatusFlags & SOLDIER_VEHICLE ) ? TAKE_DAMAGE_EXPLOSION : TAKE_DAMAGE_BLOODLOSS,
			NOBODY, NOWHERE, 0, TRUE );
		++iKilled;
	}
	Log( "CONVOYKILL %d enemies dealt a deadly wound", iKilled );
}

// what lies on the loaded map's floor, item by item
static void VRTestConvoyFloor( void )
{
	std::map<UINT16, INT32> counts;
	INT32 iPiles = 0;
	for ( UINT32 uiItem = 0; uiItem < guiNumWorldItems; ++uiItem )
	{
		if ( !gWorldItems[ uiItem ].fExists || gWorldItems[ uiItem ].object.usItem == OWNERSHIP )
			continue;
		counts[ gWorldItems[ uiItem ].object.usItem ] += gWorldItems[ uiItem ].object.ubNumberOfObjects;
		++iPiles;
	}
	std::string items;
	for ( std::map<UINT16, INT32>::iterator it = counts.begin(); it != counts.end(); ++it )
	{
		char text[160];
		sprintf( text, "%s%d %s x%d", items.empty() ? "" : "; ", (INT32)it->first, PlainText( Item[ it->first ].szItemName, 30 ).c_str(), it->second );
		items += text;
	}
	Log( "CONVOYFLOOR %d things on the floor, %d different: %s", iPiles, (INT32)counts.size(), items.c_str() );
}

// the strategic AI is woken (a convoy that reaches its town is seen to only while it is awake), then a convoy is sent
// as the strategic AI sends one, or to the given sector as Rebel Command's forged orders send one
static void VRTestConvoySend( UINT32 uiSector )
{
	if ( !gfQueenAIAwake )
	{
		gfQueenAIAwake = TRUE;	// as WakeUpQueen, without its mass fortification of the towns
		Log( "CONVOYSEND the strategic AI is woken" );
	}
	std::set<UINT8> before;
	for ( GROUP* pGroup = gpGroupList; pGroup; pGroup = pGroup->next )
	{
		if ( VRTestIsConvoy( pGroup ) )
			before.insert( pGroup->ubGroupID );
	}
	const BOOLEAN fSent = ( uiSector == VR_TEST_NO_VALUE ) ? DeployTransportGroup() : ForceDeployTransportGroup( (UINT8)uiSector );
	const std::string target = ( uiSector == VR_TEST_NO_VALUE ) ? std::string( "as the strategic AI sends one" ) : "to " + VRTestSectorText( (UINT8)uiSector );
	Log( "CONVOYSEND %s: the game says %d", target.c_str(), (INT32)fSent );
	for ( GROUP* pGroup = gpGroupList; pGroup; pGroup = pGroup->next )
	{
		if ( VRTestIsConvoy( pGroup ) && before.find( pGroup->ubGroupID ) == before.end() )
			VRTestLogConvoy( "CONVOYSEND new", pGroup );
	}
	VRTestLogEnemyPurse( "CONVOYSEND" );
}

void VRTestTick( void )
{
	if ( gVRTest.mode == VRMODE_OFF || gVRTest.mode == VRMODE_DONE )
		return;

	if ( gVRTest.mode == VRMODE_UNCHECKED )
	{
		Start();
		if ( gVRTest.mode != VRMODE_RUNNING )
			return;
	}

	WatchGame();

	if ( gVRTest.mode == VRMODE_FAILED )
	{
		if ( Now() - gVRTest.uiFailTime >= VR_TEST_FAIL_HOLD_MS )
			Finish( FALSE );
		return;
	}

	if ( gVRTest.iKeyPhase != 0 )
	{
		ContinueKeyPress();
		return;
	}

	if ( gVRTest.uiCurrent >= gVRTest.steps.size() )
	{
		Finish( TRUE );
		return;
	}

	const VRTestStep& step = gVRTest.steps[ gVRTest.uiCurrent ];
	BOOLEAN fDone = FALSE;

	if ( !gVRTest.fStepStarted )
	{
		gVRTest.fStepStarted = TRUE;
		gVRTest.uiStepStart = Now();
		gVRTest.uiStableFrames = 0;
		gVRTest.uiLastKeyPress = 0;
		if ( step.kind == VRSTEP_SHOT )
			Log( "SHOT %s", step.text.c_str() );
		else if ( step.kind != VRSTEP_REPORT && step.kind != VRSTEP_CIVS && step.kind != VRSTEP_PROFILES && step.kind != VRSTEP_NPCQUESTS && step.kind != VRSTEP_QUESTTEXT && step.kind != VRSTEP_DEALERS && step.kind != VRSTEP_FACT && step.kind != VRSTEP_EMAILS && step.kind != VRSTEP_NPCSAID && step.kind != VRSTEP_SIGHTINGS && step.kind != VRSTEP_SPECIAL && step.kind != VRSTEP_WHEREIS )
			Log( "%s", step.text.c_str() );
	}

	switch ( step.kind )
	{
		case VRSTEP_WAIT:
		case VRSTEP_TRY:
		case VRSTEP_UNTIL:
			if ( StateHolds( step ) )
			{
				if ( ++gVRTest.uiStableFrames >= VR_TEST_STABLE_FRAMES )
					fDone = TRUE;
			}
			else
			{
				gVRTest.uiStableFrames = 0;
				if ( Now() - gVRTest.uiStepStart >= step.uiTimeoutMs )
				{
					if ( step.kind == VRSTEP_TRY )
					{
						Log( "  (not reached in time; going on)" );
						fDone = TRUE;
						break;
					}
					Fail( step, "timeout" );
					return;
				}
				if ( step.kind == VRSTEP_UNTIL && ( gVRTest.uiLastKeyPress == 0 || Now() - gVRTest.uiLastKeyPress >= step.uiMilliseconds ) )
					PressKey( step );
			}
			break;

		case VRSTEP_IF:
			if ( StateHolds( step ) )
				PressKey( step );
			else
				Log( "  (not in that state: key not pressed)" );
			fDone = TRUE;
			break;

		case VRSTEP_KEY:
			PressKey( step );
			fDone = TRUE;
			break;

		case VRSTEP_SLEEP:
		case VRSTEP_SHOT:
			fDone = ( Now() - gVRTest.uiStepStart >= step.uiMilliseconds );
			break;

		case VRSTEP_REPORT:
			WriteReport( step.text.c_str() );
			fDone = TRUE;
			break;

		case VRSTEP_CIVS:
			WriteCivReport( step.text.c_str() );
			fDone = TRUE;
			break;

		case VRSTEP_PROFILES:
			WriteProfileReport( step.text.c_str() );
			fDone = TRUE;
			break;

		case VRSTEP_CIVHOSTILE:
			CivilianGroupChangesSides( (UINT8)step.uiMilliseconds );
			fDone = TRUE;
			break;

		case VRSTEP_CIVFRIENDLY:
			VRMakeCivGroupFriendly( (UINT8)step.uiMilliseconds );
			fDone = TRUE;
			break;

		case VRSTEP_CIVMOVE:
			MoveCivGroup( (UINT8)step.uiMilliseconds, (INT32)step.uiKey );
			fDone = TRUE;
			break;

		case VRSTEP_NPCQUESTS:
			WriteNPCQuestReport( (ProfileID)step.uiMilliseconds );
			fDone = TRUE;
			break;

		case VRSTEP_QUESTMAP:
			WriteQuestMap( step.text );
			fDone = TRUE;
			break;

		case VRSTEP_QUESTTEXT:
			WriteQuestText( (UINT8)step.uiMilliseconds );
			fDone = TRUE;
			break;

		case VRSTEP_QUEST:
			if ( step.uiKey )
				StartQuest( (UINT8)step.uiMilliseconds, gWorldSectorX, gWorldSectorY );
			else
				EndQuest( (UINT8)step.uiMilliseconds, gWorldSectorX, gWorldSectorY );
			fDone = TRUE;
			break;

		case VRSTEP_DEALERS:
			WriteDealers();
			fDone = TRUE;
			break;

		case VRSTEP_NPCRECORD:
			TriggerNPCRecord( (ProfileID)step.uiMilliseconds, (UINT8)step.uiKey );
			fDone = TRUE;
			break;

		case VRSTEP_NPCACTION:
			HandleNPCDoAction( (ProfileID)step.uiMilliseconds, (UINT16)step.uiKey, 0 );
			fDone = TRUE;
			break;

		case VRSTEP_ESCORT:
			StartEscort( (ProfileID)step.uiMilliseconds );
			fDone = TRUE;
			break;

		case VRSTEP_FACT:
			Log( "FACT %d = %d", (INT32)step.uiMilliseconds, (INT32)CheckFact( (UINT16)step.uiMilliseconds, NO_PROFILE ) );
			fDone = TRUE;
			break;

		case VRSTEP_MOVE:
			MoveProfile( (ProfileID)step.uiMilliseconds, (INT32)step.uiKey );
			fDone = TRUE;
			break;

		case VRSTEP_MOVESEE:
			MoveProfileInSightOf( (ProfileID)step.uiMilliseconds, (ProfileID)step.uiKey, (INT16)( step.uiModifier / 100 ), (INT16)( step.uiModifier % 100 ) );
			fDone = TRUE;
			break;

		case VRSTEP_CHECKHOUR:
			// the daily checks of V:R's quests run at one hour of the day; make that hour "now"
			gVRExternalOptions.ubWeeklyLeaksCheckHour = (UINT8)GetWorldHour();
			fDone = TRUE;
			break;

		case VRSTEP_HOURLY:
			VRHourlyUpdate();
			fDone = TRUE;
			break;

		case VRSTEP_EMAILS:
			WriteEmails();
			fDone = TRUE;
			break;

		case VRSTEP_NPCSAID:
			WriteSaidRecords( (ProfileID)step.uiMilliseconds );
			fDone = TRUE;
			break;

		case VRSTEP_SIGHTINGS:
			WriteSightings( step.text );
			fDone = TRUE;
			break;

		case VRSTEP_ATTACK:
		{
			// what the game works out when a merc attacks this character; no shot is fired
			SOLDIERTYPE* pTarget = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			SOLDIERTYPE* pAttacker = NULL;
			for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID && !pAttacker; ++id )
			{
				SOLDIERTYPE* pMerc = id;
				if ( pMerc->bActive && pMerc->bInSector && pMerc->stats.bLife >= OKLIFE )
					pAttacker = pMerc;
			}
			if ( pTarget && pAttacker )
			{
				BOOLEAN fEnterCombat = ProcessImplicationsOfPCAttack( pAttacker, &pTarget, REASON_NORMAL_ATTACK );
				Log( "  attack by profile %d worked out; the game would %s combat", (INT32)pAttacker->ubProfile, fEnterCombat ? "enter" : "not enter" );
			}
			else
				Log( "  profile %d or a merc to attack him is not in the sector", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_CIVLIST:
		{
			// every living civilian in the sector, one line each
			INT32 iCount = 0;
			for ( SoldierID id = gTacticalStatus.Team[ CIV_TEAM ].bFirstID; id <= gTacticalStatus.Team[ CIV_TEAM ].bLastID; ++id )
			{
				SOLDIERTYPE* pCiv = id;
				if ( !pCiv->bActive || !pCiv->bInSector || pCiv->stats.bLife <= 0 )
					continue;
				Log( "  CIV #%d group %d side %d neutral %d body %d tile %d profile %d class %d", (INT32)(UINT16)pCiv->ubID, (INT32)pCiv->ubCivilianGroup,
					(INT32)pCiv->bSide, (INT32)pCiv->aiData.bNeutral, (INT32)pCiv->ubBodyType, (INT32)pCiv->sGridNo, (INT32)pCiv->ubProfile,
					(INT32)pCiv->ubSoldierClass );
				++iCount;
			}
			Log( "CIVLIST %d civilians alive in the sector", iCount );
			fDone = TRUE;
			break;
		}

		case VRSTEP_MORNING:
			// everything the game does early in the morning, 1.13's script included
			HandleEarlyMorningEvents();
			fDone = TRUE;
			break;

		case VRSTEP_VICTORY:
			// what the game works out for the characters of a surface sector when a fight in it is won
			HandleVictoryInNPCSector( (INT16)step.uiMilliseconds, (INT16)step.uiKey, 0 );
			fDone = TRUE;
			break;

		case VRSTEP_DEALERVALUE:
			Log( "DEALERVALUE dealer %d (shopkeeper %d) offers %d for item %d", (INT32)step.uiMilliseconds,
				(INT32)armsDealerInfo[ step.uiMilliseconds ].ubShopKeeperID,
				(INT32)CalcValueOfItemToDealer( (UINT8)step.uiMilliseconds, (UINT16)step.uiKey, FALSE ), (INT32)step.uiKey );
			fDone = TRUE;
			break;

		case VRSTEP_SHOP:
			// what the game checks when the player asks a dealer to trade
			Log( "SHOP %d: %s", (INT32)step.uiMilliseconds,
				HandleShopKeepHasBeenShutDown( (ProfileID)step.uiMilliseconds ) ? "closed, he says why" : "open" );
			fDone = TRUE;
			break;

		case VRSTEP_PROFILEDEAD:
			// for a character who is not in the sector: only the mark in his profile, nothing else of a death
			gMercProfiles[ step.uiMilliseconds ].bMercStatus = MERC_IS_DEAD;
			gMercProfiles[ step.uiMilliseconds ].bLife = 0;
			Log( "  profile %d marked dead", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;

		case VRSTEP_SETFACT:
			if ( step.uiKey )
				SetFactTrue( (UINT16)step.uiMilliseconds );
			else
				SetFactFalse( (UINT16)step.uiMilliseconds );
			Log( "  fact %d set to %d", (INT32)step.uiMilliseconds, (INT32)step.uiKey );
			fDone = TRUE;
			break;

		case VRSTEP_GIVEMONEY:
		{
			// what the game works out when a merc hands this character money, and the record that answers
			UINT8 ubRecord = VR_TEST_NO_RECORD;
			INT32 iBefore = gMercProfiles[ step.uiMilliseconds ].iBalance;
			HandleNPCBeingGivenMoneyByPlayer( (ProfileID)step.uiMilliseconds, step.uiKey, &ubRecord );
			Log( "GIVEMONEY %d gets %d: balance %d -> %d, hospital holds %d, answers with record %d (255: none)", (INT32)step.uiMilliseconds,
				(INT32)step.uiKey, iBefore, (INT32)gMercProfiles[ step.uiMilliseconds ].iBalance, giHospitalTempBalance, (INT32)ubRecord );
			if ( ubRecord != VR_TEST_NO_RECORD )
				TriggerNPCRecord( (ProfileID)step.uiMilliseconds, ubRecord );
			fDone = TRUE;
			break;
		}

		case VRSTEP_CONVERSE:
		{
			// the first merc in the sector talks to the character with this approach (1 friendly, 2 direct,
			// 3 threaten, 4 recruit), as choosing it in the talk panel does
			SOLDIERTYPE* pNPC = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			SOLDIERTYPE* pMerc = NULL;
			for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID && !pMerc; ++id )
			{
				SOLDIERTYPE* pCandidate = id;
				if ( pCandidate->bActive && pCandidate->bInSector && pCandidate->stats.bLife >= OKLIFE &&
					 ( step.uiModifier == VR_TEST_NO_VALUE || pCandidate->ubProfile == (ProfileID)step.uiModifier ) )
					pMerc = pCandidate;
			}
			if ( pNPC && pMerc )
				Log( "  profile %d talks to %d, approach %d: %s", (INT32)pMerc->ubProfile, (INT32)step.uiMilliseconds, (INT32)step.uiKey,
					InitiateConversation( pNPC, pMerc, (INT8)step.uiKey, 0 ) ? "started" : "refused" );
			else
				Log( "  profile %d or a merc to talk to him is not in the sector", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_WARP:
			// the game clock jumps ahead and everything due in between happens (schedules, hourly and daily events)
			WarpGameTime( step.uiMilliseconds * 60, WARPTIME_PROCESS_EVENTS_NORMALLY );
			Log( "  clock moved on %d minutes: day %d %02d:%02d", (INT32)step.uiMilliseconds, (INT32)GetWorldDay(), (INT32)GetWorldHour(), (INT32)guiMin );
			fDone = TRUE;
			break;

		case VRSTEP_MAYUSE:
			Log( "MAYUSE vehicle profile %d: %d", (INT32)step.uiMilliseconds, (INT32)OKUseVehicle( (ProfileID)step.uiMilliseconds ) );
			fDone = TRUE;
			break;

		case VRSTEP_WHEREIS:
		{
			const MERCPROFILESTRUCT& profile = gMercProfiles[ step.uiMilliseconds ];
			Log( "WHEREIS %d \"%ls\": sector %d,%d,%d counter=%d last_spoken_to=%d life=%d status=%d town=%d balance=%d grumpy_list=%d hired_as_civilian=%d hired_as_soldier=%d quits_over_hate=%d",
				(INT32)step.uiMilliseconds, profile.zNickname,
				(INT32)profile.sSectorX, (INT32)profile.sSectorY, (INT32)profile.bSectorZ, (INT32)profile.bNPCData, (INT32)profile.ubLastDateSpokenTo,
				(INT32)profile.bLife, (INT32)profile.bMercStatus, (INT32)profile.bTown, (INT32)profile.iBalance,
				(INT32)( VRGrumpyListProfile( (ProfileID)step.uiMilliseconds ) != (ProfileID)step.uiMilliseconds ),
				(INT32)VRRecruitIsCovertCivilian( (ProfileID)step.uiMilliseconds ), (INT32)VRRecruitIsCovertSoldier( (ProfileID)step.uiMilliseconds ),
				(INT32)VRRecruitQuitsOverHate( (ProfileID)step.uiMilliseconds ) );

			// the profile's life is what he had when he was last filed away; the man on the map has his own
			SOLDIERTYPE* pThere = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			if ( pThere )
			{
				Log( "  his soldier: team %d, tile %d, life %d of %d, bleeding %d, breath %d, animation state %d", (INT32)pThere->bTeam, (INT32)pThere->sGridNo,
					(INT32)pThere->stats.bLife, (INT32)pThere->stats.bLifeMax, (INT32)pThere->bBleeding, (INT32)pThere->bBreath, (INT32)pThere->usAnimState );
				// what the AI has him doing: a character with a schedule stands still for a reason
				if ( pThere->bTeam != gbPlayerNum )
					Log( "  his AI: schedule %d at step %d, action %d on %d (in progress %d), next action %d, pending %d, final destination %d", (INT32)pThere->ubScheduleID,
						(INT32)pThere->bAIScheduleProgress, (INT32)pThere->aiData.bAction, (INT32)pThere->aiData.usActionData, (INT32)pThere->aiData.bActionInProgress,
						(INT32)pThere->aiData.bNextAction, (INT32)pThere->aiData.ubPendingAction, (INT32)pThere->sAbsoluteFinalDestination );
			}
			fDone = TRUE;
			break;
		}

		case VRSTEP_LEAKS:
			gVRExternalOptions.ubWeeklyLeaksFrequency = (UINT8)step.uiMilliseconds;
			gVRExternalOptions.ubWeeklyLeaksMaximumProgress = (UINT8)step.uiKey;
			Log( "  Weekly Leaks: frequency %d, maximum progress %d (progress now %d, day %d)", (INT32)step.uiMilliseconds, (INT32)step.uiKey,
				(INT32)CurrentPlayerProgressPercentage(), (INT32)GetWorldDay() );
			fDone = TRUE;
			break;

		case VRSTEP_SPECIAL:
			WriteSpecialEnemy( (ProfileID)step.uiMilliseconds );
			fDone = TRUE;
			break;

		case VRSTEP_QUICKSAVE:
			// what alt+s does; the key itself is swallowed while a message lies over the tactical screen
			if ( ( guiCurrentScreen == GAME_SCREEN || guiCurrentScreen == MAP_SCREEN ) && CanGameBeSaved() )
			{
				SetOptionsPreviousScreen( guiCurrentScreen );
				DoQuickSave();
				Log( "  quick save asked for (a message box now means it failed)" );
			}
			else
				Log( "  the game cannot be saved now" );
			fDone = TRUE;
			break;

		case VRSTEP_SAVESLOT:
			// a save into a numbered slot, as the save screen makes it, with the given description
			if ( ( guiCurrentScreen == GAME_SCREEN || guiCurrentScreen == MAP_SCREEN ) && CanGameBeSaved() )
			{
				std::wstring desc( step.text.begin(), step.text.end() );
				CHAR16 szDesc[ 128 ];
				wcsncpy( szDesc, desc.c_str(), 127 );
				szDesc[ 127 ] = 0;
				const BOOLEAN fSaved = SaveGame( (int)step.uiMilliseconds + SAVE__END_TURN_NUM_2, szDesc );	// slot N is SaveGameNN.sav: 1.13 numbers the quick save, the timed and the end-of-turn saves first
				Log( "SAVESLOT %u \"%s\": %s", step.uiMilliseconds, step.text.c_str(), fSaved ? "saved" : "NOT saved" );
			}
			else
				Log( "SAVESLOT %u: the game cannot be saved now", step.uiMilliseconds );
			fDone = TRUE;
			break;

		case VRSTEP_OVERVIEW:
		{
			// what the Insert key does in the tactical view, and what leaving the overview does; the free address
			// space is what its colour variants used to eat, 3.7 megabytes at each opening in a newly loaded sector
			MEMORYSTATUSEX memory;
			memory.dwLength = sizeof( memory );
			GlobalMemoryStatusEx( &memory );
			if ( guiCurrentScreen != GAME_SCREEN )
				Log( "  overview: not in the tactical view" );
			else if ( step.uiKey && !InOverheadMap() )
				GoIntoOverheadMap();
			else if ( !step.uiKey && InOverheadMap() )
				KillOverheadMap();
			Log( "  overview: asked %s, open=%d, free address space %u KB", step.uiKey ? "on" : "off", (INT32)InOverheadMap(), (UINT32)( memory.ullAvailVirtual / 1024 ) );
			fDone = TRUE;
			break;
		}

		case VRSTEP_STARTBUTTON:
			if ( guiCurrentScreen == GAME_INIT_OPTIONS_SCREEN )
				BtnGIODoneCallback( ButtonList[ guiGIODoneButton ], MSYS_CALLBACK_REASON_LBUTTON_UP );
			else
				Log( "  not on the start screen" );
			fDone = TRUE;
			break;

		case VRSTEP_ADDRESS:
		{
			SOLDIERTYPE* pNPC = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			SOLDIERTYPE* pMerc = FindSoldierByProfileID( (ProfileID)step.uiKey, TRUE );
			if ( pNPC && pMerc && pMerc->bInSector )
				Log( "ADDRESS profile %d addresses %d, %d tiles away: %s", (INT32)step.uiKey, (INT32)step.uiMilliseconds,
					(INT32)PythSpacesAway( pMerc->sGridNo, pNPC->sGridNo ), pMerc->PlayerSoldierStartTalking( pNPC->ubID, TRUE ) ? "answered" : "nothing" );
			else
				Log( "ADDRESS profile %d or merc %d is not in the sector", (INT32)step.uiMilliseconds, (INT32)step.uiKey );
			fDone = TRUE;
			break;
		}

		case VRSTEP_RECRUIT:
		{
			// as 1.13's "recruit" action, without the talk that leads to it
			const ProfileID profile = (ProfileID)step.uiMilliseconds;
			if ( !FindSoldierByProfileID( profile, FALSE ) )
				Log( "RECRUIT profile %d is not in the sector", (INT32)profile );
			else if ( PlayerTeamFull() )
				Log( "RECRUIT profile %d: the team is full", (INT32)profile );
			else
			{
				const BOOLEAN fJoined = RecruitRPC( profile );
				SOLDIERTYPE* pRecruit = FindSoldierByProfileID( profile, TRUE );
				Log( "RECRUIT profile %d \"%ls\": %s; on the team %d, recruited flag %d", (INT32)profile, gMercProfiles[ profile ].zNickname,
					fJoined ? "joined" : "refused", (INT32)( pRecruit != NULL ),
					(INT32)( ( gMercProfiles[ profile ].ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED ) != 0 ) );
			}
			fDone = TRUE;
			break;
		}

		case VRSTEP_MORRIS:
		{
			CHAR8 szReport[ 2048 ];
			szReport[ 0 ] = 0;
			VRMorrisReport( szReport, sizeof( szReport ) );
			Log( "%s", szReport );
			fDone = TRUE;
			break;
		}

		case VRSTEP_HITAT:
		{
			// a gunshot wound from the first merc, without a shot: no noise, and no fight starts over it
			SoldierID idVictim = WhoIsThere2( (INT32)step.uiMilliseconds, 0 );
			SoldierID idFirst = gTacticalStatus.Team[ gbPlayerNum ].bFirstID;
			if ( idVictim == NOBODY )
			{
				Log( "  nobody stands on tile %d", (INT32)step.uiMilliseconds );
			}
			else
			{
				SOLDIERTYPE* pVictim = idVictim;
				pVictim->SoldierTakeDamage( ANIM_STAND, (INT16)step.uiKey, 0, TAKE_DAMAGE_GUNFIRE, idFirst, NOWHERE, 0, TRUE );
				Log( "  HITAT tile %d: id %d team %d now has life %d", (INT32)step.uiMilliseconds, (INT32)pVictim->ubID, (INT32)pVictim->bTeam, (INT32)pVictim->stats.bLife );
			}
			fDone = TRUE;
			break;
		}

		case VRSTEP_KILL:
		{
			// a wound nobody inflicted, large enough to kill
			SOLDIERTYPE* pVictim = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			// a vehicle takes no damage from a bleeding wound (Tactical/Vehicles.cpp VehicleTakeDamage), so it is dealt as a blast
			if ( pVictim )
				pVictim->SoldierTakeDamage( ANIM_STAND, 500, 0, ( pVictim->flags.uiStatusFlags & SOLDIER_VEHICLE ) ? TAKE_DAMAGE_EXPLOSION : TAKE_DAMAGE_BLOODLOSS,
					NOBODY, NOWHERE, 0, TRUE );
			else
				Log( "  profile %d is not in the sector", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_TOWNLOYALTY:
		{
			INT8 bTown = gMercProfiles[ step.uiMilliseconds ].bTown;
			if ( bTown < FIRST_TOWN || bTown >= NUM_TOWNS )
			{
				Log( "TOWNLOYALTY profile %d names no town (%d)", (INT32)step.uiMilliseconds, (INT32)bTown );
			}
			else
			{
				if ( step.uiKey != VR_TEST_NO_VALUE )
					SetTownLoyalty( bTown, (UINT8)step.uiKey );
				Log( "TOWNLOYALTY profile %d, town %d: rating %d (and %d hundredths) started=%d uses_loyalty=%d", (INT32)step.uiMilliseconds,
					(INT32)bTown, (INT32)gTownLoyalty[ bTown ].ubRating, (INT32)gTownLoyalty[ bTown ].sChange,
					(INT32)gTownLoyalty[ bTown ].fStarted, (INT32)gfTownUsesLoyalty[ bTown ] );
			}
			fDone = TRUE;
			break;
		}

		case VRSTEP_PLACE:
		{
			// for a sector that is not loaded yet: the character stands there when it is entered, as a
			// character who has walked over from another sector does
			MERCPROFILESTRUCT& profile = gMercProfiles[ step.uiMilliseconds ];
			profile.sSectorX = (INT16)( step.uiModifier & 0xFF );
			profile.sSectorY = (INT16)( ( step.uiModifier >> 8 ) & 0xFF );
			profile.bSectorZ = 0;
			profile.fUseProfileInsertionInfo = TRUE;
			profile.ubStrategicInsertionCode = INSERTION_CODE_GRIDNO;
			profile.usStrategicInsertionData = (UINT16)step.uiKey;
			Log( "  profile %d will be in sector %d,%d at tile %d", (INT32)step.uiMilliseconds, (INT32)profile.sSectorX, (INT32)profile.sSectorY,
				(INT32)step.uiKey );
			fDone = TRUE;
			break;
		}

		case VRSTEP_NPCEVENTS:
		{
			// what the NPC system has asked to happen later: facts to set (below 10000), actions (10000 + the action)
			INT32 iFound = 0;
			for ( STRATEGICEVENT* pEvent = gpEventList; pEvent; pEvent = pEvent->next )
			{
				if ( pEvent->ubCallbackID != EVENT_SET_BY_NPC_SYSTEM )
					continue;
				++iFound;
				Log( "NPCEVENT %u due in %d minutes", pEvent->uiParam, ( (INT32)pEvent->uiTimeStamp - (INT32)GetWorldTotalSeconds() ) / 60 );
			}
			Log( "NPCEVENTS %d waiting", iFound );
			fDone = TRUE;
			break;
		}

		case VRSTEP_PLACEMENTS:
		{
			// the placements of the loaded map that name a character, and whether each has a soldier standing for it
			INT32 iFound = 0;
			for ( SOLDIERINITNODE* pNode = gSoldierInitHead; pNode; pNode = pNode->next )
			{
				if ( !pNode->pDetailedPlacement || pNode->pDetailedPlacement->ubProfile == NO_PROFILE )
					continue;
				++iFound;
				ProfileID profile = pNode->pDetailedPlacement->ubProfile;
				Log( "PLACEMENT profile %d \"%ls\" tile %d team %d: soldier=%d; his profile is in sector %d,%d,%d life=%d flags=%d own_position=%d", (INT32)profile,
					( profile < NUM_PROFILES ) ? gMercProfiles[ profile ].zNickname : L"?", (INT32)pNode->pBasicPlacement->usStartingGridNo,
					(INT32)pNode->pBasicPlacement->bTeam, (INT32)( pNode->pSoldier != NULL ),
					(INT32)gMercProfiles[ profile ].sSectorX, (INT32)gMercProfiles[ profile ].sSectorY, (INT32)gMercProfiles[ profile ].bSectorZ,
					(INT32)gMercProfiles[ profile ].bLife, (INT32)gMercProfiles[ profile ].ubMiscFlags, (INT32)gMercProfiles[ profile ].fUseProfileInsertionInfo );
				if ( pNode->pSoldier )
					Log( "    his soldier: active=%d in_sector=%d tile=%d life=%d profile=%d team=%d", (INT32)pNode->pSoldier->bActive, (INT32)pNode->pSoldier->bInSector,
						(INT32)pNode->pSoldier->sGridNo, (INT32)pNode->pSoldier->stats.bLife, (INT32)pNode->pSoldier->ubProfile, (INT32)pNode->pSoldier->bTeam );
				SCHEDULENODE* pSchedule = pNode->pDetailedPlacement->ubScheduleID ? GetSchedule( pNode->pDetailedPlacement->ubScheduleID ) : NULL;
				if ( pSchedule )
				{
					for ( INT32 iAction = 0; iAction < MAX_SCHEDULE_ACTIONS; ++iAction )
					{
						if ( pSchedule->ubAction[ iAction ] != SCHEDULE_ACTION_NONE )
							Log( "    schedule %d: at %02d:%02d action %d, tile %d", (INT32)pNode->pDetailedPlacement->ubScheduleID, (INT32)( pSchedule->usTime[ iAction ] / 60 ),
								(INT32)( pSchedule->usTime[ iAction ] % 60 ), (INT32)pSchedule->ubAction[ iAction ], (INT32)pSchedule->usData1[ iAction ] );
					}
				}
				else
					Log( "    no schedule (id %d)", (INT32)pNode->pDetailedPlacement->ubScheduleID );
			}
			Log( "PLACEMENTS %d name a character (schedule actions: 5 walk to a tile, 6 leave the sector, 7 enter it, 8 stay, 9 sleep, 10 wake)", iFound );
			fDone = TRUE;
			break;
		}

		case VRSTEP_OWNERS:
		{
			// the ownership markers of the sector: who owns what lies at that tile
			INT32 iFound = 0;
			for ( UINT32 uiItem = 0; uiItem < guiNumWorldItems; ++uiItem )
			{
				if ( !gWorldItems[ uiItem ].fExists || gWorldItems[ uiItem ].object.usItem != OWNERSHIP )
					continue;
				++iFound;
				Log( "OWNER tile %d: profile %d, civilian group %d", (INT32)gWorldItems[ uiItem ].sGridNo,
					(INT32)gWorldItems[ uiItem ].object[0]->data.owner.ubOwnerProfile, (INT32)gWorldItems[ uiItem ].object[0]->data.owner.ubOwnerCivGroup );
			}
			Log( "OWNERS %d markers", iFound );
			fDone = TRUE;
			break;
		}

		case VRSTEP_ARMYELITE:
		{
			// what the game does when it creates an elite soldier for a fight: a named character may take his place
			SOLDIERCREATE_STRUCT create;
			create.initialize();
			create.ubProfile = NO_PROFILE;
			gfProfiledEnemyAdded = FALSE;
			OkayToUpgradeEliteToSpecialProfiledEnemy( &create );
			Log( "ARMYELITE the elite soldier is profile %d (%d: nobody in particular)", (INT32)create.ubProfile, (INT32)NO_PROFILE );
			gfProfiledEnemyAdded = FALSE;
			fDone = TRUE;
			break;
		}

		case VRSTEP_TALKFACTS:
		{
			// V:R's facts about who is talking and who stands near, as a script of the character's would get them
			// if the other one had just started talking to him
			SOLDIERTYPE* pCharacter = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			SOLDIERTYPE* pTalker = FindSoldierByProfileID( (ProfileID)step.uiKey, FALSE );
			if ( pCharacter && pTalker )
			{
				SOLDIERTYPE* pOldSrc = gpSrcSoldier;
				SOLDIERTYPE* pOldDest = gpDestSoldier;
				gpSrcSoldier = pTalker;
				gpDestSoldier = pCharacter;
				Log( "TALKFACTS %d talks to %d (%d tiles apart): 510=%d 511=%d 512=%d 513=%d 514=%d 515=%d", (INT32)step.uiKey, (INT32)step.uiMilliseconds,
					(INT32)PythSpacesAway( pCharacter->sGridNo, pTalker->sGridNo ),
					(INT32)CheckFact( 510, (ProfileID)step.uiMilliseconds ), (INT32)CheckFact( 511, (ProfileID)step.uiMilliseconds ),
					(INT32)CheckFact( 512, (ProfileID)step.uiMilliseconds ), (INT32)CheckFact( 513, (ProfileID)step.uiMilliseconds ),
					(INT32)CheckFact( 514, (ProfileID)step.uiMilliseconds ), (INT32)CheckFact( 515, (ProfileID)step.uiMilliseconds ) );
				gpSrcSoldier = pOldSrc;
				gpDestSoldier = pOldDest;
			}
			else
				Log( "  profile %d or %d is not in the sector", (INT32)step.uiMilliseconds, (INT32)step.uiKey );
			fDone = TRUE;
			break;
		}

		case VRSTEP_TALKNEAR:
		{
			// the rule behind facts 510 and 515, asked of any character: is he the one talking, or near him and in sight?
			SOLDIERTYPE* pWho = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			SOLDIERTYPE* pTalker = FindSoldierByProfileID( (ProfileID)step.uiKey, FALSE );
			if ( pWho && pTalker )
			{
				SOLDIERTYPE* pOldSrc = gpSrcSoldier;
				gpSrcSoldier = pTalker;
				Log( "TALKNEAR %d talks; %d is %d tiles away, same team %d: counts as talking or near = %d", (INT32)step.uiKey, (INT32)step.uiMilliseconds,
					(INT32)PythSpacesAway( pWho->sGridNo, pTalker->sGridNo ), (INT32)( pWho->bTeam == pTalker->bTeam ),
					(INT32)VRTalkerIsOrHasNear( (ProfileID)step.uiMilliseconds ) );
				gpSrcSoldier = pOldSrc;
			}
			else
				Log( "  profile %d or %d is not in the sector", (INT32)step.uiMilliseconds, (INT32)step.uiKey );
			fDone = TRUE;
			break;
		}

		case VRSTEP_BUDDY:
			// for this run only: put someone on a character's list of buddies
			gMercProfiles[ step.uiMilliseconds ].bBuddy[ step.uiModifier ] = (ProfileID)step.uiKey;
			Log( "  profile %d now has %d at place %d of his buddies", (INT32)step.uiMilliseconds, (INT32)step.uiKey, (INT32)step.uiModifier );
			fDone = TRUE;
			break;

		case VRSTEP_HISTORYTEXT:
		{
			// what the laptop's history page shows for a line with this code
			HistoryUnit line;
			CHAR16 zText[ 512 ];
			memset( &line, 0, sizeof( line ) );
			line.ubCode = (UINT8)step.uiMilliseconds;
			zText[0] = 0;
			ProcessHistoryTransactionString( zText, &line );
			Log( "HISTORYTEXT %d: %ls", (INT32)step.uiMilliseconds, zText );
			fDone = TRUE;
			break;
		}

		case VRSTEP_MERGE:
		{
			// the first merc merges two items, as dropping the second on the first in his inventory does
			SOLDIERTYPE* pMerc = FirstMerc();
			OBJECTTYPE first, second;
			if ( pMerc && CreateItem( (UINT16)step.uiMilliseconds, 100, &first ) && CreateItem( (UINT16)step.uiKey, 100, &second ) )
			{
				BOOLEAN fDone2 = first.AttachObject( pMerc, &second, FALSE );
				Log( "MERGE item %d with item %d by profile %d: %s; the first item is now %d", (INT32)step.uiMilliseconds, (INT32)step.uiKey,
					(INT32)pMerc->ubProfile, fDone2 ? "done" : "refused", (INT32)first.usItem );
			}
			else
				Log( "  no merc in the sector, or an item could not be made" );
			fDone = TRUE;
			break;
		}

		case VRSTEP_HELI:
			WriteHelicopter( step.text.c_str() );
			fDone = TRUE;
			break;

		case VRSTEP_HELISETUP:
		{
			// the helicopter service starts, in the sector of the first merc, as Skyrider's deal starts it
			SOLDIERTYPE* pMerc = FirstMerc();
			if ( pMerc )
			{
				fSkyRiderSetUp = FALSE;
				SetUpHelicopterForPlayer( pMerc->sSectorX, pMerc->sSectorY, SKYRIDER, HELICOPTER );
				Log( "HELISETUP in %c%d: the helicopter is vehicle number %d", (char)( 'A' + pMerc->sSectorY - 1 ), (INT32)pMerc->sSectorX, iHelicopterVehicleId );
			}
			else
				Log( "  no merc in the sector" );
			fDone = TRUE;
			break;
		}

		case VRSTEP_FILES:
			WriteFiles( step.text.c_str() );
			fDone = TRUE;
			break;

		case VRSTEP_HELIHOME:
		{
			// the sector the helicopter stands in before it is the player's, and whether it has been taken over
			INT16 sX = 0, sY = 0;
			VRHelicopterHomeSector( &sX, &sY );
			const BOOLEAN fValid = ( sX >= 1 && sX <= 16 && sY >= 1 && sY <= 16 );
			Log( "HELIHOME %s: the helicopter's first sector is %c%d; enemy controlled %d, hostiles there %d; taken over %d, destroyed %d, helicopter number %d, may fly %d",
				step.text.c_str(), fValid ? (char)( 'A' + sY - 1 ) : '?', (INT32)sX,
				fValid ? (INT32)StrategicMap[ CALCULATE_STRATEGIC_INDEX( sX, sY ) ].fEnemyControlled : -1,
				fValid ? (INT32)NumHostilesInSector( sX, sY, 0 ) : -1,
				(INT32)fSkyRiderSetUp, (INT32)fHelicopterDestroyed, iHelicopterVehicleId, (INT32)CanHelicopterFly() );
			fDone = TRUE;
			break;
		}

		case VRSTEP_SECTOROWNER:
		{
			INT16 sX = (INT16)( step.uiModifier & 0xFF ), sY = (INT16)( ( step.uiModifier >> 8 ) & 0xFF );
			if ( step.uiModifier == 0 )
				VRHelicopterHomeSector( &sX, &sY );
			if ( sX < 1 || sX > 16 || sY < 1 || sY > 16 )
			{
				Log( "SECTOROWNER: no such sector (%d, %d)", (INT32)sX, (INT32)sY );
				fDone = TRUE;
				break;
			}

			const UINT16 usIndex = CALCULATE_STRATEGIC_INDEX( sX, sY );
			INT32 iAnswer = -1;
			if ( step.uiKey == 0 )
			{
				// what the game does when the player has won the sector; it refuses while enemies are in it
				iAnswer = (INT32)SetThisSectorAsPlayerControlled( sX, sY, 0, TRUE );
			}
			else if ( step.uiKey == 1 )
			{
				iAnswer = (INT32)SetThisSectorAsEnemyControlled( sX, sY, 0, TRUE );
			}
			else
			{
				// for a test only: the sector counts as the player's although nothing else has happened in it
				StrategicMap[ usIndex ].fEnemyControlled = FALSE;
				SectorInfo[ SECTOR( sX, sY ) ].fPlayer[ 0 ] = TRUE;
			}
			Log( "SECTOROWNER %c%d %s: the game answered %d; enemy controlled %d, hostiles there %d", (char)( 'A' + sY - 1 ), (INT32)sX,
				( step.uiKey == 0 ) ? "to the player" : ( ( step.uiKey == 1 ) ? "to the enemy" : "marked as the player's" ), iAnswer,
				(INT32)StrategicMap[ usIndex ].fEnemyControlled, (INT32)NumHostilesInSector( sX, sY, 0 ) );
			fDone = TRUE;
			break;
		}

		case VRSTEP_HELIAIR:
			// for a test only: the helicopter counts as flying, or as landed, without going anywhere
			fHelicopterIsAirBorne = ( step.uiMilliseconds != 0 );
			Log( "  the helicopter now counts as %s", fHelicopterIsAirBorne ? "in the air" : "on the ground" );
			fDone = TRUE;
			break;

		case VRSTEP_HELIENTER:
		{
			// what happens to the helicopter on flying into a sector, that many times over: enemy missiles, and V:R's
			// rules for its pilot. Stops when it is destroyed.
			const INT16 sX = (INT16)( step.uiModifier & 0xFF );
			const INT16 sY = (INT16)( ( step.uiModifier >> 8 ) & 0xFF );
			UINT32 uiDone = 0;
			BOOLEAN fDestroyed = FALSE;
			const UINT8 ubHitsBefore = gubHelicopterHitsTaken;
			for ( ; uiDone < step.uiKey && !fDestroyed && iHelicopterVehicleId >= 0; ++uiDone )
				fDestroyed = HandleHeliEnteringSector( sX, sY );
			Log( "HELIENTER %c%d %u times: destroyed %d, hits %d before and %d now, helicopter number now %d", (char)( 'A' + sY - 1 ), (INT32)sX, uiDone,
				(INT32)fDestroyed, (INT32)ubHitsBefore, (INT32)gubHelicopterHitsTaken, iHelicopterVehicleId );
			fDone = TRUE;
			break;
		}

		case VRSTEP_HELIBILL:
		{
			// a flight that has cost this much is paid for
			const ProfileID usPaid = VRPilotProfile();
			const INT32 iMoneyBefore = LaptopSaveInfo.iCurrentBalance;
			iTotalAccumulatedCostByPlayer = (INT32)step.uiMilliseconds;
			PaySkyriderBill();
			Log( "HELIBILL %d to profile %d: the player had %d and has %d; the pilot is now owed %d", (INT32)step.uiMilliseconds, (INT32)usPaid, iMoneyBefore,
				LaptopSaveInfo.iCurrentBalance, -gMercProfiles[ usPaid ].iBalance );
			fDone = TRUE;
			break;
		}

		case VRSTEP_PILOTLINE:
		{
			// a helicopter line is asked for, as the game asks for it; the log says whether anyone spoke it
			BOOLEAN fSaid = FALSE;
			SOLDIERTYPE* pPilot = VRHelicopterPilot();
			VRPilotSpeaks( (UINT16)step.uiMilliseconds, &fSaid );
			Log( "PILOTLINE %d: pilot %d, spoken %d", (INT32)step.uiMilliseconds, pPilot ? (INT32)pPilot->ubProfile : -1, (INT32)fSaid );
			fDone = TRUE;
			break;
		}

		case VRSTEP_PATH:
		{
			SOLDIERTYPE* pWalker = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			if ( !pWalker || !pWalker->bInSector )
				Log( "  profile %d is not in the sector", (INT32)step.uiMilliseconds );
			else
				Log( "PATH profile %d from tile %d to tile %d: the game's path costs %d (0: there is none)", (INT32)step.uiMilliseconds, (INT32)pWalker->sGridNo,
					(INT32)step.uiKey, (INT32)FindBestPath( pWalker, (INT32)step.uiKey, pWalker->pathing.bLevel, WALKING, NO_COPYROUTE, 0 ) );
			fDone = TRUE;
			break;
		}

		case VRSTEP_DOOR:
		{
			const INT32 iDoorGridNo = FindDoorAtGridNoOrAdjacent( (INT32)step.uiKey );
			if ( TileIsOutOfBounds( iDoorGridNo ) )
			{
				Log( "DOOR %d: the game finds no door at that tile, north of it or west of it", (INT32)step.uiKey );
			}
			else
			{
				STRUCTURE* pStructure = FindStructure( iDoorGridNo, STRUCTURE_ANYDOOR );
				DOOR* pDoor = FindDoorInfoAtGridNo( iDoorGridNo );
				DOOR_STATUS* pStatus = GetDoorStatus( iDoorGridNo );
				Log( "DOOR %d: door at tile %d, open %d; lock table entry %d (locked %d, lock %d, perceived locked %d); door status flags %d (busy %d)", (INT32)step.uiKey, iDoorGridNo,
					( pStructure && ( pStructure->fFlags & STRUCTURE_OPEN ) ) ? 1 : 0, pDoor ? 1 : 0, pDoor ? (INT32)pDoor->fLocked : -1, pDoor ? (INT32)pDoor->ubLockID : -1,
					pDoor ? (INT32)pDoor->bPerceivedLocked : -1, pStatus ? (INT32)pStatus->ubFlags : -1, ( pStatus && ( pStatus->ubFlags & DOOR_BUSY ) ) ? 1 : 0 );
			}
			fDone = TRUE;
			break;
		}

		case VRSTEP_SPOKEN:
		{
			ProfileID usProfile = NO_PROFILE;
			UINT16 usQuote = 0;
			UINT8 ubHandler = 0;
			const INT32 iCount = VRSpokenLines( -1, &usProfile, &usQuote, &ubHandler );
			std::string line;
			for ( INT32 i = 0; i < iCount; ++i )
			{
				CHAR8 szOne[ 48 ];
				VRSpokenLines( i, &usProfile, &usQuote, &ubHandler );
				sprintf( szOne, " %d/%d/%d", (INT32)usProfile, (INT32)usQuote, (INT32)ubHandler );
				line += szOne;
			}
			Log( "SPOKEN lines begun (profile/line/how shown):%s", line.empty() ? " none" : line.c_str() );
			fDone = TRUE;
			break;
		}

		case VRSTEP_TEAMTALK:
		{
			SOLDIERTYPE* pMate = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, TRUE );
			if ( pMate && pMate->bInSector )
				Log( "TEAMTALK %d: V:R answered %d", (INT32)step.uiMilliseconds, (INT32)VRTeammateTalkedTo( pMate ) );
			else
				Log( "TEAMTALK %d: not on the team in this sector", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_TEAMLINES:
		{
			ProfileID usProfile = NO_PROFILE;
			UINT16 usQuote = 0;
			const INT32 iCount = VRSpokenTeamLines( -1, &usProfile, &usQuote );
			std::string line;
			for ( INT32 i = 0; i < iCount; ++i )
			{
				CHAR8 szOne[ 32 ];
				VRSpokenTeamLines( i, &usProfile, &usQuote );
				sprintf( szOne, " %d/%d", (INT32)usProfile, (INT32)usQuote );
				line += szOne;
			}
			Log( "TEAMLINES begun from an NPC-style set (profile/line):%s", line.empty() ? " none" : line.c_str() );
			fDone = TRUE;
			break;
		}

		case VRSTEP_PILOTRULES:
		{
			// what a merc may not do while he flies
			SOLDIERTYPE* pMerc = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, TRUE );
			if ( pMerc )
				Log( "PILOTRULES profile %d: is flying %d, cannot be reassigned %d, may sleep %d, may get out %d, a destination is taken %d",
					(INT32)step.uiMilliseconds, (INT32)VRPilotIsFlying( pMerc ), (INT32)VRPilotCannotBeReassigned( pMerc, FALSE ),
					(INT32)CanCharacterSleep( pMerc, FALSE ), (INT32)!VRPilotCannotGetOut( pMerc ), (INT32)VRPilotTakesDestination() );
			else
				Log( "  profile %d is not on the team", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_VEHICLES:
			WriteVehicles( step.text.c_str() );
			fDone = TRUE;
			break;

		case VRSTEP_BOARD:
		case VRSTEP_UNBOARD:
		case VRSTEP_ASLEEP:
		{
			SOLDIERTYPE* pMerc = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, TRUE );
			if ( !pMerc )
				Log( "  profile %d is not on the team", (INT32)step.uiMilliseconds );
			else if ( step.kind == VRSTEP_BOARD )
			{
				// as assigning him to the vehicle on the map screen does: the first free seat
				const INT32 iVehicle = ( step.uiKey == VR_TEST_NO_VALUE ) ? iHelicopterVehicleId : (INT32)step.uiKey;
				const BOOLEAN fIn = ( iVehicle >= 0 && iVehicle < ubNumberOfVehicles ) ? AddSoldierToVehicle( pMerc, iVehicle ) : FALSE;
				Log( "BOARD profile %d into vehicle %d: %s; he sits on seat %d", (INT32)step.uiMilliseconds, iVehicle, fIn ? "in" : "REFUSED",
					(INT32)GetSeatIndexFromSoldier( pMerc ) );
			}
			else if ( step.kind == VRSTEP_UNBOARD )
			{
				// as the map screen does it: he is put onto a squad, and that takes him out of the vehicle. (Taking him
				// out alone leaves him assigned to the vehicle, and the game then throws him out again when he boards.)
				const BOOLEAN fWasIn = ( pMerc->bAssignment == VEHICLE );
				const BOOLEAN fOut = fWasIn ? AddCharacterToAnySquad( pMerc ) : FALSE;
				Log( "UNBOARD profile %d: %s; his assignment is now %d", (INT32)step.uiMilliseconds, fOut ? "out" : "REFUSED", (INT32)pMerc->bAssignment );
			}
			else
			{
				// the game lets nobody sleep who is fully rested: for the test he is tired
				if ( step.uiKey && pMerc->bBreathMax > 60 )
					pMerc->bBreathMax = 60;
				const BOOLEAN fDone2 = step.uiKey ? SetMercAsleep( pMerc, FALSE ) : SetMercAwake( pMerc, FALSE, TRUE );
				Log( "ASLEEP profile %d %s: %s; asleep now %d", (INT32)step.uiMilliseconds, step.uiKey ? "to sleep" : "woken", fDone2 ? "done" : "REFUSED",
					(INT32)pMerc->flags.fMercAsleep );
			}
			fDone = TRUE;
			break;
		}

		case VRSTEP_TRAIT:
		{
			// for this run: a character has a new-system trait at this level (0 takes it away); the profile and, if he is
			// on the team, his soldier. Written into the first slots that are free.
			MERCPROFILESTRUCT& profile = gMercProfiles[ step.uiMilliseconds ];
			SOLDIERTYPE* pMerc = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, TRUE );
			INT32 iLeft = (INT32)step.uiModifier;

			for ( INT32 iSlot = 0; iSlot < 30; ++iSlot )
			{
				if ( profile.bSkillTraits[ iSlot ] == (INT8)step.uiKey )
					profile.bSkillTraits[ iSlot ] = 0;
			}
			for ( INT32 iSlot = 0; iSlot < 30 && iLeft > 0; ++iSlot )
			{
				if ( profile.bSkillTraits[ iSlot ] == 0 )
				{
					profile.bSkillTraits[ iSlot ] = (INT8)step.uiKey;
					--iLeft;
				}
			}
			if ( pMerc )
			{
				for ( INT32 iSlot = 0; iSlot < 30; ++iSlot )
					pMerc->stats.ubSkillTraits[ iSlot ] = (UINT8)profile.bSkillTraits[ iSlot ];
			}
			Log( "TRAIT profile %d, trait %d: the profile now counts %d, his soldier %d", (INT32)step.uiMilliseconds, (INT32)step.uiKey,
				(INT32)ProfileHasSkillTrait( (INT32)step.uiMilliseconds, (INT8)step.uiKey ), pMerc ? (INT32)NUM_SKILL_TRAITS( pMerc, (UINT8)step.uiKey ) : -1 );
			fDone = TRUE;
			break;
		}

		case VRSTEP_MINES:
			WriteMines( step.text.c_str() );
			fDone = TRUE;
			break;

		case VRSTEP_WALK:
		{
			// a character is told to walk to a tile, as a click sends a merc there; what the game does for someone
			// who arrives at each new tile on the way then happens ("move" puts him down without that)
			SOLDIERTYPE* pWalker = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			if ( !pWalker || !pWalker->bInSector )
				Log( "  profile %d is not in the sector", (INT32)step.uiMilliseconds );
			else
			{
				Log( "WALK profile %d from tile %d to tile %d (%d tiles away), team %d; the game's path there costs %d (0: there is none)", (INT32)step.uiMilliseconds,
					(INT32)pWalker->sGridNo, (INT32)step.uiKey, (INT32)PythSpacesAway( pWalker->sGridNo, (INT32)step.uiKey ), (INT32)pWalker->bTeam,
					(INT32)FindBestPath( pWalker, (INT32)step.uiKey, pWalker->pathing.bLevel, WALKING, NO_COPYROUTE, 0 ) );
				SendGetNewSoldierPathEvent( pWalker, (INT32)step.uiKey, WALKING );
			}
			fDone = TRUE;
			break;
		}

		case VRSTEP_BOSSLISTS:
			WriteBossLists( step.text.c_str() );
			fDone = TRUE;
			break;

		case VRSTEP_BOSSDIED:
		{
			// as the game does when a character of one of the two lists dies: his profile is dead, and the others of
			// his list get tougher. For one of 1.13's own on a list, 1.13's own function is called, as its code does.
			const ProfileID dead = (ProfileID)step.uiMilliseconds;
			ProfileID listed = NO_PROFILE;
			INT32 iOnList = -1;

			for ( INT32 iList = 0; iList < 2 && iOnList < 0; ++iList )
			{
				for ( INT32 iPlace = 0; VRBossListEntry( iList, iPlace, &listed ); ++iPlace )
				{
					if ( listed == dead )
						iOnList = iList;
				}
			}

			gMercProfiles[ dead ].bMercStatus = MERC_IS_DEAD;
			if ( iOnList == 0 )
				MakeRemainingTerroristsTougher();
			else if ( iOnList == 1 )
				MakeRemainingAssassinsTougher();

			Log( "BOSSDIED profile %d \"%ls\": on list %d (0 the wanted men, 1 the hitmen, -1 neither), one of V:R's bosses %d", (INT32)dead,
				gMercProfiles[ dead ].zNickname, iOnList, (INT32)VRIsSpecialEnemy( dead ) );
			fDone = TRUE;
			break;
		}

		case VRSTEP_PANELS:
		{
			// the extended panels: the layout as read, how many fit, and every row for one merc
			SOLDIERTYPE* pMerc = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, TRUE );
			Log( "PANELS for profile %d%s, selected soldier %d", (INT32)step.uiMilliseconds, pMerc ? "" : " (not on the team: settings only)",
				(INT32)(UINT16)gusSelectedSoldier );
			VRDescribeExtendedPanels( pMerc, []( const char* szLine ) { Log( "  %s", szLine ); } );
			fDone = TRUE;
			break;
		}

		case VRSTEP_PHOSPHORUS:
		{
			// whether an item burns through armour, and what that makes of a blast of 40 for the first merc
			const UINT16 usItem = (UINT16)step.uiMilliseconds;
			if ( step.uiKey )
				VRSetPhosphorus( usItem, step.uiKey == 1 );

			INT32 iMarked = 0;
			std::string marked;
			char part[ 24 ];
			for ( UINT32 uiItem = 1; uiItem < MAXITEMS; ++uiItem )
			{
				if ( !VRIsPhosphorus( (UINT16)uiItem ) )
					continue;
				++iMarked;
				if ( iMarked <= 12 )
				{
					sprintf( part, " %u", uiItem );
					marked += part;
				}
			}

			SOLDIERTYPE* pMerc = FirstMerc();
			const INT16 sBlast = 40;
			const INT16 sUsual = pMerc ? (INT16)( sBlast - __min( sBlast, 35 ) * ArmourVersusExplosivesPercent( pMerc ) / 100 ) : sBlast;
			Log( "PHOSPHORUS item %d \"%s\"%s: burns through armour %d; items so marked: %d (%s ); a blast of %d would wound profile %d (armour takes %d%%) for %d, as 1.13 has it %d",
				(INT32)usItem, PlainText( Item[ usItem ].szItemName, 40 ).c_str(), step.uiKey == 1 ? ", marked for this run" : ( step.uiKey == 2 ? ", mark taken off" : "" ),
				(INT32)VRIsPhosphorus( usItem ), iMarked, marked.empty() ? " none" : marked.c_str(), (INT32)sBlast, pMerc ? (INT32)pMerc->ubProfile : -1,
				pMerc ? (INT32)ArmourVersusExplosivesPercent( pMerc ) : 0, pMerc ? (INT32)VRBlastWound( pMerc, usItem, sBlast, sUsual ) : 0, (INT32)sUsual );
			fDone = TRUE;
			break;
		}

		case VRSTEP_BLASTAT:
		{
			// the item goes off on the tile a character stands on
			SOLDIERTYPE* pTarget = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			if ( !pTarget || !pTarget->bInSector )
				Log( "  profile %d is not in the sector", (INT32)step.uiMilliseconds );
			else if ( TileIsOutOfBounds( pTarget->sGridNo ) )
				// a dead man is taken off the map (tile -1); a blast there reads outside the map and the game crashes
				Log( "BLASTAT FAULT: profile %d is on no tile (%d, life %d), nothing goes off", (INT32)step.uiMilliseconds, (INT32)pTarget->sGridNo,
					(INT32)pTarget->stats.bLife );
			else
			{
				INT16 sX = 0, sY = 0;
				ConvertGridNoToCenterCellXY( pTarget->sGridNo, &sX, &sY );
				Log( "BLASTAT item %d goes off under profile %d at tile %d: life %d, burns through armour %d", (INT32)step.uiKey, (INT32)step.uiMilliseconds,
					(INT32)pTarget->sGridNo, (INT32)pTarget->stats.bLife, (INT32)VRIsPhosphorus( (UINT16)step.uiKey ) );
				IgniteExplosion( NOBODY, sX, sY, 0, pTarget->sGridNo, (UINT16)step.uiKey, pTarget->pathing.bLevel );
			}
			fDone = TRUE;
			break;
		}

		case VRSTEP_CLEARENEMIES:
		{
			// for a test only: the army's garrison of the loaded sector is gone, its soldiers on the map and its numbers
			// on the strategic map, so that the sector can become the player's without a fight
			INT32 iRemoved = 0;
			for ( SoldierID id = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; id <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID; ++id )
			{
				SOLDIERTYPE* pEnemy = id;
				if ( !pEnemy->bActive || !pEnemy->bInSector )
					continue;
				TacticalRemoveSoldier( id );
				++iRemoved;
			}

			if ( gbWorldSectorZ == 0 && gWorldSectorX >= 1 && gWorldSectorX <= 16 && gWorldSectorY >= 1 && gWorldSectorY <= 16 )
			{
				SECTORINFO& sector = SectorInfo[ SECTOR( gWorldSectorX, gWorldSectorY ) ];
				sector.ubNumAdmins = sector.ubNumTroops = sector.ubNumElites = 0;
				sector.ubNumTanks = sector.ubNumJeeps = sector.ubNumRobots = 0;
				sector.ubAdminsInBattle = sector.ubTroopsInBattle = sector.ubElitesInBattle = 0;
				sector.ubTanksInBattle = sector.ubJeepsInBattle = sector.ubRobotsInBattle = 0;
			}
			gTacticalStatus.fEnemyInSector = FALSE;
			if ( gTacticalStatus.uiFlags & INCOMBAT )
				ExitCombatMode();

			// civilians who took cover from them stand up again (a cowering civilian has only his cowering lines)
			for ( SoldierID id = gTacticalStatus.Team[ CIV_TEAM ].bFirstID; id <= gTacticalStatus.Team[ CIV_TEAM ].bLastID; ++id )
			{
				SOLDIERTYPE* pCiv = id;
				if ( pCiv->bActive && pCiv->bInSector )
					pCiv->flags.uiStatusFlags &= ~SOLDIER_COWERING;
			}

			// the soldiers may belong to a group that stands in the sector rather than to its garrison
			INT32 iGroups = 0;
			for ( GROUP* pGroup = gpGroupList; pGroup; )
			{
				GROUP* pNext = pGroup->next;
				if ( pGroup->usGroupTeam == ENEMY_TEAM && !pGroup->fVehicle && gbWorldSectorZ == 0 &&
					 pGroup->ubSectorX == gWorldSectorX && pGroup->ubSectorY == gWorldSectorY )
				{
					RemovePGroup( pGroup );
					++iGroups;
				}
				pGroup = pNext;
			}

			Log( "CLEARENEMIES sector %c%d: %d soldiers taken off the map, %d groups removed; hostiles the game still counts here: %d", (char)( 'A' + gWorldSectorY - 1 ),
				(INT32)gWorldSectorX, iRemoved, iGroups, (INT32)NumHostilesInSector( gWorldSectorX, gWorldSectorY, gbWorldSectorZ ) );
			fDone = TRUE;
			break;
		}

		case VRSTEP_TAKEMINE:
		{
			// the loaded sector becomes the player's, and its mine counts as arranged with the head miner
			const INT8 bMine = GetMineIndexForSector( gWorldSectorX, gWorldSectorY );
			SetThisSectorAsPlayerControlled( gWorldSectorX, gWorldSectorY, 0, TRUE );
			if ( bMine >= 0 && bMine < (INT8)gMineStatus.size() )
				gMineStatus[ bMine ].fSpokeToHeadMiner = TRUE;
			Log( "TAKEMINE sector %c%d is the player's; its mine is %d and the player has it: %d", (char)( 'A' + gWorldSectorY - 1 ), (INT32)gWorldSectorX,
				(INT32)bMine, ( bMine >= 0 ) ? (INT32)PlayerControlsMine( bMine ) : 0 );
			fDone = TRUE;
			break;
		}

		case VRSTEP_BACKGROUND:
		{
			// a character's background and what V:R's two values make of it; with a number, give him that background for this run
			INT16 sMine = 0, sRig = 0;
			if ( step.uiKey != VR_TEST_NO_VALUE )
				gMercProfiles[ step.uiMilliseconds ].usBackground = (UINT16)step.uiKey;
			const UINT16 usBackground = gMercProfiles[ step.uiMilliseconds ].usBackground;
			VRBackgroundManagerValues( usBackground, &sMine, &sRig );
			Log( "BACKGROUND profile %d has background %d \"%ls\": worth %d at a mine, %d at an oil rig; backgrounds in use %d", (INT32)step.uiMilliseconds,
				(INT32)usBackground, ( usBackground < NUM_BACKGROUND ) ? zBackground[ usBackground ].szName : L"?", (INT32)sMine, (INT32)sRig,
				(INT32)UsingBackGroundSystem() );
			WriteBackgroundValues( step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_BACKGROUNDUSE:
			WriteBackgroundUse( step.uiMilliseconds, step.uiKey );
			fDone = TRUE;
			break;

		case VRSTEP_STAFF:
			TakeStaffJob( (ProfileID)step.uiMilliseconds, (UINT8)step.uiKey );
			fDone = TRUE;
			break;

		case VRSTEP_VOICES:
			WriteVoices( step.text.c_str() );
			fDone = TRUE;
			break;

		case VRSTEP_TAUNT:
			TryVoiceTaunt( step.uiMilliseconds, step.text );
			fDone = TRUE;
			break;

		case VRSTEP_INTOROOM:
			PutIntoRoom( (ProfileID)step.uiMilliseconds, (UINT8)step.uiKey );
			fDone = TRUE;
			break;

		case VRSTEP_COVERT:
		case VRSTEP_DOORMESS:
		{
			SOLDIERTYPE* pMerc = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			UINT16 usRoom = 0;
			if ( !pMerc )
				Log( "  profile %d is not in the sector", (INT32)step.uiMilliseconds );
			else if ( step.kind == VRSTEP_COVERT )
			{
				// the flag only: the game may take it away again when someone sees through the disguise
				pMerc->usSoldierFlagMask |= SOLDIER_COVERT_CIV;
				Log( "COVERT profile %d now counts as disguised as a civilian", (INT32)step.uiMilliseconds );
			}
			else
			{
				// what the game works out when a merc forces, picks or blows a lock where he stands
				const BOOLEAN fInRoom = InARoom( pMerc->sGridNo, &usRoom );
				Log( "DOORMESS profile %d at tile %d, in a room %d (room %d), disguised %d", (INT32)step.uiMilliseconds, (INT32)pMerc->sGridNo, (INT32)fInRoom,
					(INT32)usRoom, (INT32)( ( pMerc->usSoldierFlagMask & ( SOLDIER_COVERT_CIV | SOLDIER_COVERT_SOLDIER ) ) != 0 ) );
				ProcessImplicationsOfPCMessingWithDoor( pMerc );
			}
			fDone = TRUE;
			break;
		}

		case VRSTEP_BLOWWALL:
			BlowUpRoomWall( (UINT16)step.uiMilliseconds );
			fDone = TRUE;
			break;

		case VRSTEP_TEAMTURN:
			// V:R's part of the beginning of a team's turn (1.13's own part is not run)
			VRTeamTurnBegins( (UINT8)step.uiMilliseconds );
			VRTeamTurnStarts( (UINT8)step.uiMilliseconds );
			Log( "  V:R's rules for the beginning of team %d's turn have run", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;

		case VRSTEP_DRINK:
		case VRSTEP_CONSUME:
		{
			// the merc with this profile drinks a bottle of alcohol, or takes the item named
			SOLDIERTYPE* pDrinker = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			UINT16 usTaken = ( step.kind == VRSTEP_DRINK ) ? (UINT16)ALCOHOL : (UINT16)step.uiKey;
			OBJECTTYPE bottle;
			if ( pDrinker && CreateItem( usTaken, 100, &bottle ) )
			{
				const BOOLEAN fAsks = ( step.kind == VRSTEP_CONSUME && step.text == "asks" );
				const INT32 iMorale = pDrinker->aiData.bMorale;
				BOOLEAN fTaken = ApplyConsumable( pDrinker, &bottle, !fAsks, FALSE );
				if ( fAsks )
					Log( "CONSUME profile %d is asked, not forced: %s; morale %d -> %d", (INT32)step.uiMilliseconds, fTaken ? "taken" : "refused",
						iMorale, (INT32)pDrinker->aiData.bMorale );
				Log( "CONSUME profile %d takes item %d (kind of drug %d): %s; the soldier's profile is now %d", (INT32)step.uiMilliseconds, (INT32)usTaken,
					(INT32)Item[ usTaken ].drugtype, fTaken ? "taken" : "not taken", (INT32)pDrinker->ubProfile );
			}
			else
				Log( "  profile %d is not in the sector", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_DRUGSTATE:
		{
			SOLDIERTYPE* pMerc = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			if ( !pMerc )
			{
				Log( "  profile %d is not in the sector", (INT32)step.uiMilliseconds );
			}
			else
			{
				std::string list, has;
				CHAR8 szOne[ 48 ];
				for ( UINT32 uiDisability = NO_DISABILITY + 1; uiDisability < NUM_DISABILITIES; ++uiDisability )
				{
					if ( VRDrugDisabilityTurns( pMerc, (UINT8)uiDisability ) > 0 )
					{
						sprintf( szOne, " %u (%u turns)", uiDisability, (UINT32)VRDrugDisabilityTurns( pMerc, (UINT8)uiDisability ) );
						list += szOne;
					}
					if ( DoesMercHaveDisability( pMerc, (UINT8)uiDisability ) )
					{
						sprintf( szOne, " %u", uiDisability );
						has += szOne;
					}
				}
				Log( "DRUGSTATE profile %d: in 1.13's place disability %d (%d turns); beside it:%s; the game says he has:%s; his own by profile: %d", (INT32)step.uiMilliseconds,
					(INT32)pMerc->newdrugs.drugdisability, (INT32)pMerc->newdrugs.drugdisability_duration, list.empty() ? " none" : list.c_str(),
					has.empty() ? " none" : has.c_str(), (INT32)gMercProfiles[ pMerc->ubProfile ].bDisability );

				std::string running, waiting;
				for ( UINT32 uiEffect = 0; uiEffect < DRUG_EFFECT_MAX; ++uiEffect )
				{
					if ( pMerc->newdrugs.duration[ uiEffect ] || pMerc->newdrugs.size[ uiEffect ] )
					{
						sprintf( szOne, " %u(%d, %d)", uiEffect, (INT32)pMerc->newdrugs.duration[ uiEffect ], (INT32)pMerc->newdrugs.size[ uiEffect ] );
						running += szOne;
					}
				}
				BOOLEAN fDisability = FALSE;
				UINT8 ubWhich = 0;
				UINT16 usToGo = 0, usTurns = 0;
				INT16 sSize = 0;
				const INT32 iWaiting = VRWaitingDrugEffects( pMerc, -1, &fDisability, &ubWhich, &usToGo, &usTurns, &sSize );
				for ( INT32 i = 0; i < iWaiting; ++i )
				{
					CHAR8 szWait[ 96 ];
					VRWaitingDrugEffects( pMerc, i, &fDisability, &ubWhich, &usToGo, &usTurns, &sSize );
					if ( fDisability )
						sprintf( szWait, " [disability %d for %d turns, in %d]", (INT32)ubWhich, (INT32)usTurns, (INT32)usToGo );
					else
						sprintf( szWait, " [effect %d of %d for %d turns, in %d]", (INT32)ubWhich, (INT32)sSize, (INT32)usTurns, (INT32)usToGo );
					waiting += szWait;
				}
				Log( "  effects running, kind(turns, size):%s; waiting to start:%s; drugged flag %d", running.empty() ? " none" : running.c_str(),
					waiting.empty() ? " none" : waiting.c_str(), ( pMerc->usSoldierFlagMask & SOLDIER_DRUGGED ) ? 1 : 0 );
			}
			fDone = TRUE;
			break;
		}

		case VRSTEP_HAND:
		{
			SOLDIERTYPE* pMerc = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			OBJECTTYPE held;
			if ( pMerc && CreateItem( (UINT16)step.uiKey, 100, &held ) )
			{
				// the attached items go on in the order given (a launcher first, then its grenade)
				std::string attached;
				{
					std::istringstream items( step.text );
					INT32 iAttached = 0;
					while ( items >> iAttached )
					{
						OBJECTTYPE attachment;
						const BOOLEAN fOn = CreateItem( (UINT16)iAttached, 100, &attachment ) && held.AttachObject( pMerc, &attachment, FALSE );
						char szOne[ 160 ];
						sprintf( szOne, ", item %d \"%ls\" %s", iAttached, Item[ iAttached ].szItemName, fOn ? "attached" : "did NOT attach" );
						attached += szOne;
					}
				}

				// what he held goes elsewhere on him, or to the ground at his feet; the new item takes the hand first, or
				// the old one could be put right back into it
				OBJECTTYPE old;
				const UINT16 usOldItem = pMerc->inv[ HANDPOS ].exists() ? pMerc->inv[ HANDPOS ].usItem : (UINT16)NOTHING;
				if ( usOldItem != NOTHING )
				{
					old = pMerc->inv[ HANDPOS ];
					DeleteObj( &pMerc->inv[ HANDPOS ] );
				}
				pMerc->inv[ HANDPOS ] = held;
				if ( usOldItem != NOTHING && !AutoPlaceObject( pMerc, &old, FALSE ) )
					AutoPlaceObjectToWorld( pMerc, &old );
				// his figure and his weapon's mode follow, as when the player changes what he holds
				if ( pMerc->bInSector )
					pMerc->ReLoadSoldierAnimationDueToHandItemChange( usOldItem, held.usItem );
				Log( "HAND profile %d holds item %d \"%ls\" (camera %d, shoulder-launched missile %d)%s", (INT32)step.uiMilliseconds, (INT32)step.uiKey,
					Item[ step.uiKey ].szItemName, HasItemFlag( (UINT16)step.uiKey, CAMERA ) ? 1 : 0, HasItemFlag( (UINT16)step.uiKey, MANPAD ) ? 1 : 0,
					attached.c_str() );
			}
			else
				Log( "  profile %d is not in the sector, or item %d cannot be made", (INT32)step.uiMilliseconds, (INT32)step.uiKey );
			fDone = TRUE;
			break;
		}

		case VRSTEP_SANDBAG:
			VRSandbagTestUse( (UINT16)step.uiMilliseconds, step.uiKey != 0, (INT32)step.uiModifier, Log );
			fDone = TRUE;
			break;

		case VRSTEP_COMMONTILES:
			VRTilePoolTest( (UINT16)step.uiMilliseconds, step.uiKey != 0, Log );
			fDone = TRUE;
			break;

		case VRSTEP_SAMTERMINAL:
			VRSamTerminalTest( step.text.c_str(), (INT32)step.uiKey, Log );
			fDone = TRUE;
			break;

		case VRSTEP_SNITCH:
			VRSnitchTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_SANDBAGS:
			VRSandbagTestWrite( (UINT16)step.uiMilliseconds, step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_VEHICLELIST:
			VRVehicleListTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_VIEWZOOM:
			if ( guiCurrentScreen != GAME_SCREEN )
				Log( "  viewzoom: not in the tactical view" );
			else
				VRZoomTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_VIEWDRAG:
			if ( guiCurrentScreen != GAME_SCREEN )
				Log( "  viewdrag: not in the tactical view" );
			else
				VRViewDragTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_MILITIA:
			VRMilitiaTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_MISSING:
			VRMissingTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_BUBBA:
			VRBubbaTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_ARMYHELIS:
			VREnemyHeliTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_OFFICE:
			VRCommandOfficeTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_COMPUTER:
			VRComputerTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_SECTORVAL:
			VRSectorTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_MINIEVENT:
			VRMiniEventTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_UNSEEN:
			VRUnseenTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_GUNPICTURE:
			VRGunPictureTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_OLDSAVE:
			VROldSaveTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_PORTED:
			VRPortedTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_SWEEP:
			VRSweepTest( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_ARRIVAL:
			VRArrivalTestWrite( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_INTEL:
			VRIntelTestWrite( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_UPLOAD:
			VRIntelTestUpload( (INT16)step.uiMilliseconds, Log );
			fDone = TRUE;
			break;

		case VRSTEP_BUYINTEL:
			VRIntelTestBuy( (INT32)step.uiMilliseconds, Log );
			fDone = TRUE;
			break;

		case VRSTEP_RIS:
			VRIntelTestScreen( step.text.c_str(), Log );
			fDone = TRUE;
			break;

		case VRSTEP_PHOTO:
		{
			SOLDIERTYPE* pMerc = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			if ( pMerc )
			{
				const BOOLEAN fCamera = HasItemFlag( pMerc->inv[ HANDPOS ].usItem, CAMERA );
				if ( fCamera )
					TakePhoto( pMerc, (INT32)step.uiKey, 0 );
				Log( "PHOTO profile %d at tile %d: %s (he holds item %d)", (INT32)step.uiMilliseconds, (INT32)step.uiKey,
					fCamera ? "taken" : "NOT taken, what he holds is no camera", (INT32)pMerc->inv[ HANDPOS ].usItem );
			}
			else
				Log( "  profile %d is not in the sector", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_ENEMYHELI:
		{
			ENEMY_HELI heli;
			heli.flagmask = VR_TEST_ENEMYHELI_KNOWNTOPLAYER;
			heli.sector_home = SECTOR( gModSettings.usEnemyHeliBaseSectorX, gModSettings.usEnemyHeliBaseSectorY );
			heli.sector_current = (UINT8)SECTOR( step.uiMilliseconds, step.uiKey );
			heli.sector_destination = heli.sector_current;
			heli.sector_waypoint = heli.sector_current;
			heli.troopcount = 0;
			heli.hp = (UINT8)gGameExternalOptions.gEnemyHeliMaxHP;
			heli.fuel = 100;
			gEnemyHeliVector.push_back( heli );
			Log( "ENEMYHELI number %d put over %c%d with %d hit points, known to the player", (INT32)gEnemyHeliVector.size() - 1, (char)( 'A' + step.uiKey - 1 ),
				(INT32)step.uiMilliseconds, (INT32)heli.hp );
			fDone = TRUE;
			break;
		}

		case VRSTEP_GROWTH:
		{
			// what the profile needs for a point of each stat and for its next level; then, for one attribute, one
			// skill and the level, many single rolls with the gain put back after each, so that every roll has the
			// same chance: how often one succeeds, and what that makes a point cost in rolls, now and in the old game
			MERCPROFILESTRUCT& profile = gMercProfiles[ step.uiMilliseconds ];
			const UINT8 ubLevelPercent = VRLevelGrowthPercent( step.uiMilliseconds );
			struct GrowthStat { UINT8 ubStat; const char* name; INT32 iRating; INT32 iModifier; INT16* psGain; UINT16 usUsual; };
			const UINT16 usLevelUsual = (UINT16)( gGameExternalOptions.usLevelSubpointsToImprove * profile.bExpLevel );
			GrowthStat stats[] =
			{
				{ HEALTHAMT, "health", profile.bLifeMax, profile.bGrowthModifierLife, &profile.sLifeGain, gGameExternalOptions.usHealthSubpointsToImprove },
				{ STRAMT, "strength", profile.bStrength, profile.bGrowthModifierStrength, &profile.sStrengthGain, gGameExternalOptions.usStrengthSubpointsToImprove },
				{ AGILAMT, "agility", profile.bAgility, profile.bGrowthModifierAgility, &profile.sAgilityGain, gGameExternalOptions.usAgilitySubpointsToImprove },
				{ DEXTAMT, "dexterity", profile.bDexterity, profile.bGrowthModifierDexterity, &profile.sDexterityGain, gGameExternalOptions.usDexteritySubpointsToImprove },
				{ WISDOMAMT, "wisdom", profile.bWisdom, profile.bGrowthModifierWisdom, &profile.sWisdomGain, gGameExternalOptions.usWisdomSubpointsToImprove },
				{ MARKAMT, "marksmanship", profile.bMarksmanship, profile.bGrowthModifierMarksmanship, &profile.sMarksmanshipGain, gGameExternalOptions.usMarksmanshipSubpointsToImprove },
				{ EXPLODEAMT, "explosives", profile.bExplosive, profile.bGrowthModifierExplosive, &profile.sExplosivesGain, gGameExternalOptions.usExplosivesSubpointsToImprove },
				{ LDRAMT, "leadership", profile.bLeadership, profile.bGrowthModifierLeadership, &profile.sLeadershipGain, gGameExternalOptions.usLeadershipSubpointsToImprove },
				{ MEDICALAMT, "medical", profile.bMedical, profile.bGrowthModifierMedical, &profile.sMedicalGain, gGameExternalOptions.usMedicalSubpointsToImprove },
				{ MECHANAMT, "mechanical", profile.bMechanical, profile.bGrowthModifierMechanical, &profile.sMechanicGain, gGameExternalOptions.usMechanicalSubpointsToImprove },
				{ EXPERAMT, "level", profile.bExpLevel, profile.bGrowthModifierExpLevel, &profile.sExpLevelGain, usLevelUsual },
			};
			std::string needs;
			char part[ 200 ];

			for ( UINT32 uiStat = 0; uiStat < sizeof( stats ) / sizeof( stats[ 0 ] ); ++uiStat )
			{
				sprintf( part, " %s %d (usual %d, modifier %d)", stats[ uiStat ].name, (INT32)SubpointsPerPoint( stats[ uiStat ].ubStat, &profile ),
					(INT32)stats[ uiStat ].usUsual, stats[ uiStat ].iModifier );
				needs += part;
			}
			Log( "GROWTH profile %u \"%ls\": growth modifiers %s, level growth %d%%; subpoints for a point:%s", step.uiMilliseconds,
				profile.zNickname, gGameExternalOptions.fMercGrowthModifiersEnabled ? "on" : "off", (INT32)ubLevelPercent, needs.c_str() );

			// the counters the rolls change, to be put back
			const INT16 sExpLevelGain = profile.sExpLevelGain;
			UINT16 usChances[ 12 ], usSuccesses[ 12 ];
			memcpy( usChances, profile.usStatChangeChances, sizeof( usChances ) );
			memcpy( usSuccesses, profile.usStatChangeSuccesses, sizeof( usSuccesses ) );

			const UINT8 aubMeasured[] = { STRAMT, MARKAMT, EXPERAMT };
			for ( UINT32 uiMeasured = 0; uiMeasured < sizeof( aubMeasured ) / sizeof( aubMeasured[ 0 ] ); ++uiMeasured )
			{
				GrowthStat* pStat = NULL;
				for ( UINT32 uiStat = 0; uiStat < sizeof( stats ) / sizeof( stats[ 0 ] ); ++uiStat )
				{
					if ( stats[ uiStat ].ubStat == aubMeasured[ uiMeasured ] )
						pStat = &stats[ uiStat ];
				}
				if ( !pStat )
					continue;

				const INT16 sGain = *pStat->psGain;
				UINT32 uiSucceeded = 0;
				for ( UINT32 uiRoll = 0; uiRoll < step.uiKey; ++uiRoll )
				{
					ProcessStatChange( &profile, pStat->ubStat, 1, FROM_SUCCESS );
					if ( *pStat->psGain != sGain )
						++uiSucceeded;
					*pStat->psGain = sGain;
					profile.sExpLevelGain = sExpLevelGain;
				}

				const UINT16 usNeeded = SubpointsPerPoint( pStat->ubStat, &profile );
				const DOUBLE dRate = (DOUBLE)uiSucceeded / (DOUBLE)step.uiKey;
				// the old game: the subpoints of the INI, each roll's chance times the slow learner's share
				const DOUBLE dOldRate = dRate * ubLevelPercent / 100.0;
				Log( "  %s %d: %u rolls, %u succeeded (%.2f%%); %d subpoints a %s, so about %.0f rolls a %s; the old game: %d subpoints at %.2f%% a roll, about %.0f",
					pStat->name, pStat->iRating, step.uiKey, uiSucceeded, dRate * 100.0, (INT32)usNeeded, pStat->ubStat == EXPERAMT ? "level" : "point",
					dRate > 0 ? usNeeded / dRate : 0.0, pStat->ubStat == EXPERAMT ? "level" : "point", (INT32)pStat->usUsual, dOldRate * 100.0,
					dOldRate > 0 ? pStat->usUsual / dOldRate : 0.0 );
			}

			profile.sExpLevelGain = sExpLevelGain;
			memcpy( profile.usStatChangeChances, usChances, sizeof( usChances ) );
			memcpy( profile.usStatChangeSuccesses, usSuccesses, sizeof( usSuccesses ) );
			fDone = TRUE;
			break;
		}

		case VRSTEP_TRAITVALUES:
		{
			const SKILL_TRAIT_VALUES& v = gSkillTraitValues;
			Log( "TRAITVALUES [Ranger] rifles CtH +%d, shotguns CtH +%d, pump shotgun APs -%d%%, shotgun firing APs -%d%%, aim clicks +%d, "
				"shotgun range +%d%%, manual shotgun reload -%d%%", (INT32)v.ubRABonusCtHRifles, (INT32)v.ubRABonusCtHShotguns,
				(INT32)v.ubRAPumpShotgunsAPsReduction, (INT32)v.ubRAFiringSpeedBonusShotguns, (INT32)v.ubRAAimClicksAdded,
				(INT32)v.ubRAEffectiveRangeBonusShotguns, (INT32)v.ubRAReloadSpeedShotgunsManual );
			Log( "  [Survival] travel on foot -%d%%, in a vehicle -%d%%, at most %d count, travel energy -%d%%, weather -%.2f, camo wear -%d%%, "
				"camo +%d%%", (INT32)v.ubSVGroupTimeSpentForTravellingFoot, (INT32)v.ubSVGroupTimeSpentForTravellingVehicle,
				(INT32)v.ubSVMaxBonusesToTravelSpeed, (INT32)v.ubSVBreathForTravellingReduction, (DOUBLE)v.dSVWeatherPenaltiesReduction,
				(INT32)v.ubSVCamoWornountSpeedReduction, (INT32)v.ubSVCamoEffectivenessBonus );
			Log( "  [Throwing] grenade APs -%d%%, grenade range +%d%%, grenade CtH +%d", (INT32)v.ubTHAPsNeededToThrowGrenadesReduction,
				(INT32)v.ubTHMaxRangeToThrowGrenades, (INT32)v.ubTHCtHWhenThrowingGrenades );
			Log( "  [Demolitions] bombs and mines damage +%d%%, detonator +%d, plant and remove +%d, detection difficulty +%d, shaped charge x%d",
				(INT32)v.ubDEDamageOfBombsAndMines, (INT32)v.ubDEAttachDetonatorCheckBonus, (INT32)v.ubDEPlantAndRemoveBombCheckBonus,
				(INT32)v.ubDEPlacedBombLevelBonus, (INT32)v.ubDEShapedChargeDamageMultiplier );
			Log( "  [Driver] travel in a vehicle -%d%%, at most %d count, stacking with survivalists %d", (INT32)gVRSkillValues.ubDRGroupTimeSpentForTravellingVehicle,
				(INT32)gVRSkillValues.ubDRMaxBonusesToTravelSpeed, (INT32)gVRSkillValues.ubDRStackableDriverAndRanger );
			fDone = TRUE;
			break;
		}

		case VRSTEP_ITEMFEATURES:
		{
			const UINT16 usItem = (UINT16)step.uiKey;
			const INVTYPE& item = Item[ usItem ];
			std::string has;
			struct { FLAGS64 flag; const char* name; } firstFlags[] =
			{
				{ CAMERA, " camera" }, { MANPAD, " shoulder-launched-missile" }, { BLOOD_BAG, " blood-bag" }, { EMPTY_BLOOD_BAG, " empty-blood-bag" },
				{ BEARTRAP, " bear-trap" }, { SODA, " soda" }, { MEDICAL_SPLINT, " splint" }, { LBE_EXPLOSIONPROOF, " explosion-proof-pouch" },
				{ DISEASEPROTECTION_1, " disease-protection-face" }, { DISEASEPROTECTION_2, " disease-protection-hand" },
				{ AMMO_BELT, " ammo-belt" }, { BELT_FED, " belt-fed" },
			};
			for ( size_t i = 0; i < sizeof( firstFlags ) / sizeof( firstFlags[0] ); ++i )
			{
				if ( item.usItemFlag & firstFlags[ i ].flag )
					has += firstFlags[ i ].name;
			}
			struct { FLAGS64 flag; const char* name; } secondFlags[] =
			{
				{ ITEM_fProvidesRobotCamo, " robot-camouflage" }, { ITEM_fProvidesRobotNightVision, " robot-night-vision" },
				{ ITEM_fProvidesRobotLaserBonus, " robot-laser" }, { ITEM_fAllowClimbing, " climbing-with-it" },
				{ ITEM_DiseaseSystemExclusive, " disease-system-only" }, { ITEM_antitankmine, " anti-tank-mine" },
			};
			for ( size_t i = 0; i < sizeof( secondFlags ) / sizeof( secondFlags[0] ); ++i )
			{
				if ( item.usItemFlag2 & secondFlags[ i ].flag )
					has += secondFlags[ i ].name;
			}
			if ( ItemIsCigarette( usItem ) )
				has += " cigarette";
			if ( ItemIsDirectional( usItem ) )
				has += " directional-fragments";
			if ( HasSeveralBarrelConfigurations( usItem ) )
				has += " several-barrel-modes";
			if ( ( item.usItemClass & IC_GUN ) && Weapon[ item.ubClassIndex ].fBurstOnlyByFanTheHammer )
			{
				CHAR8 szFan[ 48 ];
				sprintf( szFan, " fan-the-hammer(%d shots)", (INT32)Weapon[ item.ubClassIndex ].ubShotsPerBurst );
				has += szFan;
			}
			Log( "  item %d: disarm modifier %d, lock-pick modifier %d, enemy use by time of day %d (0 always), first default attachment %d", (INT32)usItem,
				(INT32)item.DisarmModifier, (INT32)item.LockPickModifier, (INT32)item.usItemChoiceTimeSetting, (INT32)item.defaultattachments[ 0 ] );
			{
				// the built-in parts (28 November): every default attachment, and whether the attachment table lets it on this
				// item at all: without that row the game leaves it off without a word
				std::string defaults;
				for ( UINT8 cnt = 0; cnt < MAX_DEFAULT_ATTACHMENTS && item.defaultattachments[ cnt ] != 0; ++cnt )
				{
					CHAR8 szOne[ 64 ];
					sprintf( szOne, " %d(%s)", (INT32)item.defaultattachments[ cnt ],
						ValidAttachment( item.defaultattachments[ cnt ], usItem ) ? "fits" : "NO ROW IN THE ATTACHMENT TABLE" );
					defaults += szOne;
				}
				// what the item turns into on the gun (a folded stock)
				std::string turnsInto;
				for ( INT32 x = 0; x < MAXITEMS && Transform[ x ].usItem != (UINT16)-1; ++x )
				{
					if ( Transform[ x ].usItem != usItem )
						continue;
					for ( INT32 r = 0; r < MAX_NUM_TRANSFORMATION_RESULTS && Transform[ x ].usResult[ r ] != 0; ++r )
					{
						CHAR8 szOne[ 48 ];
						sprintf( szOne, " %d(%d AP)", (INT32)Transform[ x ].usResult[ r ], (INT32)Transform[ x ].usAPCost );
						turnsInto += szOne;
					}
				}
				Log( "  item %d: default attachments:%s; cannot be taken off %d (1 never, 2 only replaced); turns into:%s", (INT32)usItem,
					defaults.empty() ? " none" : defaults.c_str(), (INT32)item.inseparable, turnsInto.empty() ? " nothing" : turnsInto.c_str() );
				Log( "  item %d: to-hit %d, burst to-hit %d, auto to-hit %d, bipod %d, raised faster by %d%%, size %d, size change %d; standing: handling %d%%, counter-force %d%%/%d%%, aim levels %d; prone: handling %d%%, counter-force %d%%/%d%%",
					(INT32)usItem, (INT32)item.tohitbonus, (INT32)item.bursttohitbonus, (INT32)item.autofiretohitbonus, (INT32)item.bipod,
					(INT32)item.percentreadytimeapreduction, (INT32)item.ItemSize, (INT32)item.itemsizebonus,
					(INT32)item.percenthandlingmodifier[ 0 ], (INT32)item.maxcounterforcemodifier[ 0 ], (INT32)item.counterforceaccuracymodifier[ 0 ], (INT32)item.aimlevelsmodifier[ 0 ],
					(INT32)item.percenthandlingmodifier[ 2 ], (INT32)item.maxcounterforcemodifier[ 2 ], (INT32)item.counterforceaccuracymodifier[ 2 ] );
			}
			Log( "ITEMFEATURES %d \"%ls\":%s; fire resistance %d, backpack weight modifier %d, bloodied version %d, burial %d, hacking %d, administration %d, riot shield %d, robot damage reduction %d/1000, robot strength bonus %d",
				(INT32)usItem, item.szItemName, has.empty() ? " (no flag of these)" : has.c_str(), (INT32)item.sFireResistance, (INT32)item.sBackpackWeightModifier,
				(INT32)item.bloodieditem, (INT32)item.usBurialModifier, (INT32)item.usHackingModifier, (INT32)item.usAdministrationModifier,
				(INT32)item.usRiotShieldStrength, (INT32)( item.fRobotDamageReductionModifier * 1000.0f ), (INT32)item.bRobotStrBonus );
			fDone = TRUE;
			break;
		}

		case VRSTEP_ENEMYHELIS:
		{
			if ( gEnemyHeliVector.empty() )
				Log( "ENEMYHELIS none" );
			for ( size_t i = 0; i < gEnemyHeliVector.size(); ++i )
			{
				const ENEMY_HELI& heli = gEnemyHeliVector[ i ];
				Log( "ENEMYHELIS number %d: over %c%d, home %c%d, %d hit points, troops %d, flags 0x%X (destroyed %d)", (INT32)i,
					(char)( 'A' + SECTORY( heli.sector_current ) - 1 ), (INT32)SECTORX( heli.sector_current ),
					(char)( 'A' + SECTORY( heli.sector_home ) - 1 ), (INT32)SECTORX( heli.sector_home ), (INT32)heli.hp, (INT32)heli.troopcount,
					(UINT32)heli.flagmask, ( heli.flagmask & VR_TEST_ENEMYHELI_DESTROYED ) ? 1 : 0 );
			}
			fDone = TRUE;
			break;
		}

		case VRSTEP_MANPADS:
		{
			if ( step.uiMilliseconds < gEnemyHeliVector.size() )
			{
				const INT32 iBefore = gEnemyHeliVector[ step.uiMilliseconds ].hp;
				EnemyHeliMANPADSCheck( (INT16)step.uiMilliseconds );
				Log( "MANPADS at helicopter %d: hit points %d -> %d, destroyed %d", (INT32)step.uiMilliseconds, iBefore, (INT32)gEnemyHeliVector[ step.uiMilliseconds ].hp,
					( gEnemyHeliVector[ step.uiMilliseconds ].flagmask & VR_TEST_ENEMYHELI_DESTROYED ) ? 1 : 0 );
			}
			else
				Log( "MANPADS: there is no enemy helicopter %d", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_LUA:
		{
			// everything after the word "lua"
			size_t uiStart = 0;
			while ( uiStart < step.text.size() && ( step.text[ uiStart ] == ' ' || step.text[ uiStart ] == '	' ) )
				++uiStart;
			uiStart += 3;
			const std::string chunk = ( uiStart < step.text.size() ) ? step.text.substr( uiStart ) : "";

			LuaState state( LuaState::GET( lua::LUA_STATE_OVERHEAD ) );
			lua_State* pLua = state();
			const int iTop = lua_gettop( pLua );
			std::string results;
			if ( luaL_dostring( pLua, chunk.c_str() ) != 0 )
			{
				const char* pError = lua_tostring( pLua, -1 );
				results = std::string( " ERROR: " ) + ( pError ? pError : "(no message)" );
			}
			else
			{
				for ( int i = iTop + 1; i <= lua_gettop( pLua ); ++i )
				{
					results += " ";
					if ( lua_isnil( pLua, i ) )
						results += "nil";
					else if ( lua_isboolean( pLua, i ) )
						results += lua_toboolean( pLua, i ) ? "true" : "false";
					else
					{
						const char* pValue = lua_tostring( pLua, i );
						results += pValue ? pValue : "(a value that is not text)";
					}
				}
				if ( results.empty() )
					results = " (nothing returned)";
			}
			lua_settop( pLua, iTop );
			Log( "LUA%s ->%s", chunk.c_str(), results.c_str() );
			fDone = TRUE;
			break;
		}

		case VRSTEP_DRUGSENSES:
		{
			SOLDIERTYPE* pMerc = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			if ( pMerc )
				Log( "DRUGSENSES profile %d: sight range %d; tunnel vision +%d (the game's total %d); interrupts %d (the game's total at one tile %d); stealth %d; blind for %d turns",
					(INT32)step.uiMilliseconds, (INT32)VRDrugSightRangeBonus( pMerc ), (INT32)VRDrugTunnelVision( pMerc, 0 ), (INT32)GetPercentTunnelVision( pMerc ),
					(INT32)VRDrugInterruptModifier( pMerc ), (INT32)pMerc->GetInterruptModifier( 1 ), (INT32)VRDrugStealthModifier( pMerc ), (INT32)pMerc->bBlindedCounter );
			else
				Log( "  profile %d is not in the sector", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_DRUGLATER:
		{
			// druglater <profile> effect|disability <which> <delay> <turns> <size>
			std::vector<std::string> words;
			{
				std::string word;
				for ( size_t i = 0; i <= step.text.size(); ++i )
				{
					if ( i == step.text.size() || step.text[ i ] == ' ' || step.text[ i ] == '	' )
					{
						if ( !word.empty() )
							words.push_back( word );
						word.clear();
					}
					else
						word += step.text[ i ];
				}
			}
			SOLDIERTYPE* pMerc = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			if ( pMerc && words.size() == 7 )
			{
				const BOOLEAN fDisability = Same( words[2], "disability" );
				const UINT8 ubWhich = (UINT8)atoi( words[3].c_str() );
				const UINT16 usDelay = (UINT16)atoi( words[4].c_str() );
				const UINT16 usTurns = (UINT16)atoi( words[5].c_str() );
				const INT16 sSize = (INT16)atoi( words[6].c_str() );
				const BOOLEAN fTaken = fDisability ? VRDrugDisabilityStartsLater( pMerc, usDelay, ubWhich, usTurns, 1.0f )
												   : VRDrugEffectStartsLater( pMerc, usDelay, ubWhich, usTurns, sSize, 1.0f );
				Log( "DRUGLATER profile %d: %s %d in %d turns for %d turns, size %d: %s", (INT32)step.uiMilliseconds, fDisability ? "disability" : "effect",
					(INT32)ubWhich, (INT32)usDelay, (INT32)usTurns, (INT32)sSize, fTaken ? "put on the waiting list" : "not taken (no delay: it would start at once)" );
			}
			else
				Log( "  profile %d is not in the sector", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_DRUGDATA:
		{
			const DRUG& drug = NewDrug[ step.uiMilliseconds ];
			std::string effects, disabilities;
			CHAR8 szOne[ 96 ];
			for ( size_t i = 0; i < drug.drug_effects.size(); ++i )
			{
				sprintf( szOne, " [kind %d, size %d, %d turns, chance %d, delay %d]", (INT32)drug.drug_effects[ i ].effect, (INT32)drug.drug_effects[ i ].size,
					(INT32)drug.drug_effects[ i ].duration, (INT32)drug.drug_effects[ i ].chance, (INT32)drug.drug_effects[ i ].delay );
				effects += szOne;
			}
			for ( size_t i = 0; i < drug.disability_effects.size(); ++i )
			{
				sprintf( szOne, " [%d, %d turns, chance %d, delay %d]", (INT32)drug.disability_effects[ i ].disability, (INT32)drug.disability_effects[ i ].duration,
					(INT32)drug.disability_effects[ i ].chance, (INT32)drug.disability_effects[ i ].delay );
				disabilities += szOne;
			}
			Log( "DRUGDATA drug %d \"%ls\": effects:%s; disabilities:%s", (INT32)step.uiMilliseconds, drug.szName, effects.empty() ? " none" : effects.c_str(),
				disabilities.empty() ? " none" : disabilities.c_str() );
			fDone = TRUE;
			break;
		}

		case VRSTEP_DRUGTURNS:
		{
			SOLDIERTYPE* pMerc = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			if ( pMerc )
			{
				for ( UINT32 uiTurn = 0; uiTurn < step.uiKey; ++uiTurn )
					HandleEndTurnDrugAdjustments_New( pMerc );
				Log( "  drugs have worn off in profile %d as over %u turns", (INT32)step.uiMilliseconds, step.uiKey );
			}
			else
				Log( "  profile %d is not in the sector", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_DRINKHOURS:
		{
			// 1.13's hourly look for drink and drugs, that many times; on the tactical screen nobody takes any
			for ( UINT32 uiHour = 0; uiHour < step.uiMilliseconds; ++uiHour )
				HourlyLarryUpdate();
			Log( "  the hourly look for drink and drugs has run %u times", step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_SWAPSTATE:
		{
			// a merc with two profiles: which one the soldier has, the pair as 1.13 sees it, and the counter
			ProfileID profile = (ProfileID)step.uiMilliseconds;
			ProfileID partner = GetMercSwapPartner( profile );
			SOLDIERTYPE* pOne = FindSoldierByProfileID( profile, TRUE );
			SOLDIERTYPE* pOther = ( partner != NO_PROFILE ) ? FindSoldierByProfileID( partner, TRUE ) : NULL;
			Log( "SWAPSTATE %d: partner %d, on the team as %d, shown at A.I.M. as %d, counter %d, relapse fact %d, hireable %d/%d, status %d/%d",
				(INT32)profile, (INT32)partner, pOne ? (INT32)profile : ( pOther ? (INT32)partner : -1 ), (INT32)VRActiveHalf( profile ),
				(INT32)gMercProfiles[ profile ].bNPCData, (INT32)CheckFact( VR_FACT_EXEC_CHANGED, 0 ),
				(INT32)IsMercHireable( profile ), ( partner != NO_PROFILE ) ? (INT32)IsMercHireable( partner ) : -1,
				(INT32)gMercProfiles[ profile ].bMercStatus, ( partner != NO_PROFILE ) ? (INT32)gMercProfiles[ partner ].bMercStatus : -1 );
			fDone = TRUE;
			break;
		}

		case VRSTEP_NPCEVENT:
			HandleNPCSystemEvent( step.uiMilliseconds );
			Log( "  NPC event %u carried out", step.uiMilliseconds );
			fDone = TRUE;
			break;

		case VRSTEP_PATIENT:
		{
			// the first merc stands next to the character and is hurt, so that a doctor has someone to treat
			SOLDIERTYPE* pDoctor = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			SOLDIERTYPE* pMerc = FirstMerc();
			if ( pDoctor && pMerc )
			{
				MoveProfile( pMerc->ubProfile, pDoctor->sGridNo );
				pMerc->stats.bLife = (INT8)step.uiKey;
				pMerc->bBleeding = 0;
				Log( "PATIENT profile %d, life %d of %d, %d tiles from profile %d, who would charge %d", (INT32)pMerc->ubProfile,
					(INT32)pMerc->stats.bLife, (INT32)pMerc->stats.bLifeMax, (INT32)PythSpacesAway( pMerc->sGridNo, pDoctor->sGridNo ),
					(INT32)step.uiMilliseconds, (INT32)CalcMedicalCost( (ProfileID)step.uiMilliseconds ) );
			}
			else
				Log( "  profile %d or a merc for him to treat is not in the sector", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_HANDOVER:
		{
			// the first merc hands the character money, as giving it by hand does once the merc stands next to him:
			// the game looks for a record of his script that takes it
			SOLDIERTYPE* pNPC = FindSoldierByProfileID( (ProfileID)step.uiMilliseconds, FALSE );
			SOLDIERTYPE* pMerc = FirstMerc();
			if ( pNPC && pMerc && CreateMoney( step.uiKey, &gVRTestMoney ) )
			{
				INT32 iBefore = gMercProfiles[ step.uiMilliseconds ].iBalance;
				BOOLEAN fStarted = InitiateConversation( pNPC, pMerc, APPROACH_GIVINGITEM, (UINT32)(UINT_PTR)&gVRTestMoney );
				Log( "HANDOVER profile %d hands %d to %d: %s, his balance %d -> %d, hospital holds %d, last record %d", (INT32)pMerc->ubProfile,
					(INT32)step.uiKey, (INT32)step.uiMilliseconds, fStarted ? "started" : "refused or put off", iBefore,
					(INT32)gMercProfiles[ step.uiMilliseconds ].iBalance, giHospitalTempBalance,
					(INT32)gMercProfiles[ step.uiMilliseconds ].ubLastQuoteSaid );
			}
			else
				Log( "  profile %d or a merc to hand him the money is not in the sector", (INT32)step.uiMilliseconds );
			fDone = TRUE;
			break;
		}

		case VRSTEP_ASD:
		{
			const UINT32 uiAll = ASDFACT_JEEP_UNLOCKED | ASDFACT_TANK_UNLOCKED | ASDFACT_ROBOT_UNLOCKED;
			switch ( step.uiKey )
			{
				case 1:
					// for a test: as if the player's progress had reached the minimum of all three
					SetASDFlag( uiAll );
					Log( "ASD jeeps, tanks and robots unlocked" );
					break;
				case 2:
					gASDResource[ ASD_JEEP ] = (INT32)( step.uiMilliseconds / 10000 );
					gASDResource[ ASD_TANK ] = (INT32)( ( step.uiMilliseconds / 100 ) % 100 );
					gASDResource[ ASD_ROBOT ] = (INT32)( step.uiMilliseconds % 100 );
					Log( "ASD stock set" );
					break;
				case 3:
				{
					// what the deployment orders now, as its 90-minute update would
					const INT32 iJeeps = gASDResource_Ordered[ ASD_JEEP ], iTanks = gASDResource_Ordered[ ASD_TANK ], iRobots = gASDResource_Ordered[ ASD_ROBOT ];
					ASDDecideOnPurchases();
					Log( "ASD buy: newly ordered %d jeeps, %d tanks, %d robots", gASDResource_Ordered[ ASD_JEEP ] - iJeeps,
						gASDResource_Ordered[ ASD_TANK ] - iTanks, gASDResource_Ordered[ ASD_ROBOT ] - iRobots );
					break;
				}
				case 4:
					// 1.13's setting for the whole game (FF_ENEMY_VEHICLES_CAN_MOVE, ENEMY_TANKS_CAN_MOVE_IN_TACTICAL)
					gGameExternalOptions.fEnemyTanksCanMoveInTactical = step.uiMilliseconds ? TRUE : FALSE;
					Log( "ASD enemy tanks and jeeps %s drive in tactical", step.uiMilliseconds ? "may" : "may not" );
					break;
			}
			Log( "ASD active %d; unlocked jeeps %d tanks %d robots %d; assigned to groups: jeeps %d tanks %d robots %d; jeeps beside tanks %d; "
				"vehicles drive %d; money %d, fuel %d; stock: jeeps %d tanks %d robots %d; ordered: jeeps %d tanks %d robots %d fuel %d; "
				"highest progress %d; supply sector %c%d is the enemy's %d",
				(INT32)gGameExternalOptions.fASDActive, ( gASD_Flags & ASDFACT_JEEP_UNLOCKED ) ? 1 : 0, ( gASD_Flags & ASDFACT_TANK_UNLOCKED ) ? 1 : 0,
				( gASD_Flags & ASDFACT_ROBOT_UNLOCKED ) ? 1 : 0, (INT32)gGameExternalOptions.fASDAssignsJeeps, (INT32)gGameExternalOptions.fASDAssignsTanks,
				(INT32)gGameExternalOptions.fASDAssignsRobots, (INT32)gVRExternalOptions.fASDBuysJeepsBesideTanks,
				(INT32)gGameExternalOptions.fEnemyTanksCanMoveInTactical, gASDResource[ ASD_MONEY ], gASDResource[ ASD_FUEL ],
				gASDResource[ ASD_JEEP ], gASDResource[ ASD_TANK ], gASDResource[ ASD_ROBOT ], gASDResource_Ordered[ ASD_JEEP ],
				gASDResource_Ordered[ ASD_TANK ], gASDResource_Ordered[ ASD_ROBOT ], gASDResource_Ordered[ ASD_FUEL ],
				(INT32)HighestPlayerProgressPercentage(), (char)( 'A' + gModSettings.usASDSupplyArrivalSectorY - 1 ), (INT32)gModSettings.usASDSupplyArrivalSectorX,
				(INT32)IsSectorEnemyControlled( gModSettings.usASDSupplyArrivalSectorX, gModSettings.usASDSupplyArrivalSectorY, 0 ) );
			fDone = TRUE;
			break;
		}

		case VRSTEP_ASDGROUP:
		{
			// an attack group made up as the strategic AI makes one, its vehicles taken from the deployment's stock
			// (InitializeGroup with the upgrade), sent from a sector to the one that is loaded
			const UINT8 ubFromX = (UINT8)step.uiMilliseconds, ubFromY = (UINT8)( step.uiKey / 100 );
			const UINT16 usSize = (UINT16)( step.uiKey % 100 );
			UINT16 usTroops = 0, usElites = 0, usRobots = 0, usJeeps = 0, usTanks = 0;
			InitializeGroup( GROUP_TYPE_ATTACK, usSize, usTroops, usElites, usRobots, usJeeps, usTanks, TRUE );
			GROUP* pGroup = CreateNewEnemyGroupDepartingFromSector( SECTOR( ubFromX, ubFromY ), 0, (UINT8)usTroops, (UINT8)usElites, (UINT8)usRobots,
				(UINT8)usTanks, (UINT8)usJeeps );
			if ( !pGroup )
			{
				Log( "ASDGROUP: the game made no group" );
				fDone = TRUE;
				break;
			}
			MoveSAIGroupToSector( &pGroup, (UINT8)SECTOR( gWorldSectorX, gWorldSectorY ), DIRECT, ASSAULT );
			gubVRTestASDGroup = pGroup->ubGroupID;
			Log( "ASDGROUP group %d from %c%d to %c%d: troops %d, elites %d, robots %d, jeeps %d, tanks %d (size %d); next sector %c%d at minute %u (now %u); "
				"stock left: jeeps %d tanks %d robots %d", (INT32)pGroup->ubGroupID, (char)( 'A' + ubFromY - 1 ), (INT32)ubFromX,
				(char)( 'A' + gWorldSectorY - 1 ), (INT32)gWorldSectorX, (INT32)pGroup->pEnemyGroup->ubNumTroops, (INT32)pGroup->pEnemyGroup->ubNumElites,
				(INT32)pGroup->pEnemyGroup->ubNumRobots, (INT32)pGroup->pEnemyGroup->ubNumJeeps, (INT32)pGroup->pEnemyGroup->ubNumTanks,
				(INT32)pGroup->ubGroupSize, (char)( 'A' + pGroup->ubNextY - 1 ), (INT32)pGroup->ubNextX, pGroup->uiArrivalTime, GetWorldTotalMin(),
				gASDResource[ ASD_JEEP ], gASDResource[ ASD_TANK ], gASDResource[ ASD_ROBOT ] );
			fDone = TRUE;
			break;
		}

		case VRSTEP_ASDARRIVE:
		{
			// the clock runs on five minutes at a time until enemies stand on the loaded map or the group of the last
			// "asdgroup" has reached the loaded sector (the game then opens its pre-battle panel on the strategic map,
			// where "e" enters the sector), so that it never jumps through the fight that follows
			UINT32 uiWaited = 0;
			INT32 iOnMap = 0;
			BOOLEAN fGroupHere = FALSE;
			// the player's groups as the battle check sees them (Strategic Movement.cpp CheckConditionsForBattle: a
			// battle needs one of them in the arriving group's sector, not between sectors, nobody of it in transit)
			for ( GROUP* pOurs = gpGroupList; pOurs; pOurs = pOurs->next )
				if ( pOurs->usGroupTeam == OUR_TEAM && pOurs->ubGroupSize )
					Log( "ASDARRIVE the player's group %d: sector %c%d level %d, between sectors %d, size %d, vehicle %d, someone in transit, dead or captured %d",
						(INT32)pOurs->ubGroupID, (char)( 'A' + pOurs->ubSectorY - 1 ), (INT32)pOurs->ubSectorX, (INT32)pOurs->ubSectorZ, (INT32)pOurs->fBetweenSectors,
						(INT32)pOurs->ubGroupSize, (INT32)pOurs->fVehicle, (INT32)GroupHasInTransitDeadOrPOWMercs( pOurs ) );
			INT32 iLastPlace = -1, iTraced = 0;	// the group's place as one number, to write only its changes
			while ( uiWaited < step.uiMilliseconds )
			{
				WarpGameTime( 5 * 60, WARPTIME_PROCESS_EVENTS_NORMALLY );
				uiWaited += 5;
				{
					GROUP* pTraced = gubVRTestASDGroup ? GetGroup( gubVRTestASDGroup ) : NULL;
					const INT32 iPlace = !pTraced ? 0 : ( ( ( pTraced->ubSectorX * 20 + pTraced->ubSectorY ) * 20 + pTraced->ubNextX ) * 20 + pTraced->ubNextY ) * 2 + ( pTraced->fBetweenSectors ? 1 : 0 );
					if ( iPlace != iLastPlace && iTraced < 60 )
					{
						++iTraced;
						iLastPlace = iPlace;
						if ( !pTraced )
							Log( "ASDARRIVE minute %u: the group is gone", GetWorldTotalMin() );
						else
							Log( "ASDARRIVE minute %u: the group in %c%d, next %c%d, between sectors %d, arrival at %u, size %d, team %d, intention %d, flags %u",
								GetWorldTotalMin(), (char)( 'A' + pTraced->ubSectorY - 1 ), (INT32)pTraced->ubSectorX,
								pTraced->ubNextY ? (char)( 'A' + pTraced->ubNextY - 1 ) : '-', (INT32)pTraced->ubNextX, (INT32)pTraced->fBetweenSectors,
								pTraced->uiArrivalTime, (INT32)pTraced->ubGroupSize, (INT32)pTraced->usGroupTeam,
								pTraced->pEnemyGroup ? (INT32)pTraced->pEnemyGroup->ubIntention : -1, (UINT32)pTraced->uiFlags );
					}
				}
				iOnMap = 0;
				for ( SoldierID id = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; id <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID; ++id )
				{
					SOLDIERTYPE* pEnemy = id;
					if ( pEnemy->bActive && pEnemy->bInSector )
						++iOnMap;
				}
				GROUP* pGroup = gubVRTestASDGroup ? GetGroup( gubVRTestASDGroup ) : NULL;
				fGroupHere = pGroup && !pGroup->fBetweenSectors && pGroup->ubSectorX == gWorldSectorX && pGroup->ubSectorY == gWorldSectorY;
				if ( iOnMap > 0 || fGroupHere )
					break;
			}
			Log( "ASDARRIVE after %u minutes: %d enemies on the map, the group in the sector %d (day %d %02d:%02d)", uiWaited, iOnMap, (INT32)fGroupHere,
				(INT32)GetWorldDay(), (INT32)GetWorldHour(), (INT32)guiMin );
			fDone = TRUE;
			break;
		}

		case VRSTEP_AUTORESOLVEDONE:
			// what the Done button of the auto-resolve screen does once the battle is over (the driver has no mouse)
			if ( IsAutoResolveActive() )
			{
				DoneButtonCallback( NULL, MSYS_CALLBACK_REASON_LBUTTON_UP );
				Log( "AUTORESOLVEDONE pressed" );
			}
			else
				Log( "AUTORESOLVEDONE: the auto-resolve screen is not up" );
			fDone = TRUE;
			break;

		case VRSTEP_GARRISON:
		{
			if ( gbWorldSectorZ != 0 || gWorldSectorX < 1 || gWorldSectorX > 16 || gWorldSectorY < 1 || gWorldSectorY > 16 )
			{
				Log( "GARRISON: no surface sector is loaded" );
				fDone = TRUE;
				break;
			}
			SECTORINFO& sector = SectorInfo[ SECTOR( gWorldSectorX, gWorldSectorY ) ];
			sector.ubNumAdmins = sector.ubNumElites = sector.ubNumRobots = 0;
			sector.ubNumTroops = (UINT8)step.uiKey;
			sector.ubNumTanks = (UINT8)( step.uiMilliseconds / 100 );
			sector.ubNumJeeps = (UINT8)( step.uiMilliseconds % 100 );
			sector.ubAdminsInBattle = sector.ubTroopsInBattle = sector.ubElitesInBattle = 0;
			sector.ubTanksInBattle = sector.ubJeepsInBattle = sector.ubRobotsInBattle = 0;
			VRTankPlacesTakeReport();
			const BOOLEAN fPlaced = PrepareEnemyForSectorBattle();
			INT32 iOnMap = 0;
			for ( SoldierID id = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; id <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID; ++id )
			{
				SOLDIERTYPE* pEnemy = id;
				if ( pEnemy->bActive && pEnemy->bInSector )
					++iOnMap;
			}
			Log( "GARRISON %c%d: %u troops, %u tanks, %u jeeps; prepared %d; %d enemies on the map; in battle %u troops, %u tanks, %u jeeps",
				'A' + gWorldSectorY - 1, (int)gWorldSectorX, (UINT32)sector.ubNumTroops, (UINT32)sector.ubNumTanks, (UINT32)sector.ubNumJeeps,
				(int)fPlaced, iOnMap, (UINT32)sector.ubTroopsInBattle, (UINT32)sector.ubTanksInBattle, (UINT32)sector.ubJeepsInBattle );
			const std::string report = VRTankPlacesTakeReport();
			Log( "  vehicle places: %s", report.empty() ? "(none noted)" : report.c_str() );
			fDone = TRUE;
			break;
		}

		case VRSTEP_ENEMYUNITS:
		{
			// every enemy tank, jeep and robot on the map: where, facing, life, weapon, what it last aimed at, and the
			// game's path cost to the nearest merc (0: none); then the squad's life, which shows what the shots did
			INT32 iUnits = 0;
			for ( SoldierID id = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; id <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID; ++id )
			{
				SOLDIERTYPE* pUnit = id;
				if ( !pUnit->bActive || !pUnit->bInSector || !( ARMED_VEHICLE( pUnit ) || ENEMYROBOT( pUnit ) ) )
					continue;
				++iUnits;

				SOLDIERTYPE* pNearest = NULL;
				INT32 iNearest = 0;
				for ( SoldierID m = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; m <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++m )
				{
					SOLDIERTYPE* pMerc = m;
					if ( !pMerc->bActive || !pMerc->bInSector || pMerc->stats.bLife <= 0 )
						continue;
					const INT32 iRange = PythSpacesAway( pUnit->sGridNo, pMerc->sGridNo );
					if ( !pNearest || iRange < iNearest )
					{
						pNearest = pMerc;
						iNearest = iRange;
					}
				}
				// the merc stands on the tile, so the path finder is told to ignore him there (without it the cost came back 0)
				const INT32 iPath = pNearest ? FindBestPath( pUnit, pNearest->sGridNo, pUnit->pathing.bLevel, WALKING, NO_COPYROUTE, PATH_IGNORE_PERSON_AT_DEST ) : 0;
				const OBJECTTYPE& hand = pUnit->inv[ HANDPOS ];
				std::string fits;
				if ( ARMED_VEHICLE( pUnit ) )
				{
					// the directions its shape fits in where it stands (it must fit to turn there)
					for ( UINT8 ubDir = 0; ubDir < NUM_WORLD_DIRECTIONS; ++ubDir )
					{
						if ( VRVehicleFitsFacing( pUnit, pUnit->sGridNo, ubDir ) )
						{
							CHAR8 szDir[ 8 ];
							sprintf( szDir, " %d", (INT32)ubDir );
							fits += szDir;
						}
					}
					// the tank's shells: the cannon fires them from the pack (TANK_SHELL), so a shot shows as one fewer
					INT32 iShells = 0;
					for ( UINT32 uiPocket = 0; uiPocket < pUnit->inv.size(); ++uiPocket )
					{
						if ( pUnit->inv[ uiPocket ].exists() && pUnit->inv[ uiPocket ].usItem == TANK_SHELL )
							iShells += pUnit->inv[ uiPocket ].ubNumberOfObjects;
					}
					Log( "ENEMYUNITS   %s id %d at tile %d (column %d, row %d) fits facing:%s; tank shells %d", TANK( pUnit ) ? "tank" : "jeep", (INT32)pUnit->ubID,
						(INT32)pUnit->sGridNo, (INT32)( pUnit->sGridNo % WORLD_COLS ), (INT32)( pUnit->sGridNo / WORLD_COLS ), fits.empty() ? " none" : fits.c_str(),
						iShells );
					if ( TANK( pUnit ) )
					{
						// what 1.13's armed-vehicle AI (TacticalAI/DecideAction.cpp ArmedVehicleDecideActionBlack) sees: it attacks at all only
						// if OKToAttack is TRUE (with the cannon in hand: a shell for it is found, FindLaunchable), and fires the cannon
						// only when its throw planning (CheckIfTossPossible) finds a target worth it
						ATTACKTYPE plan;
						CheckIfTossPossible( pUnit, &plan );
						Log( "ENEMYUNITS   tank id %d: in hand %d; shell for the cannon in slot %d; may attack (OKToAttack, 1 yes) %d; action points %d; cannon plan: "
							"possible %d, target tile %d, value %d, chance %d, weapon slot %d", (INT32)pUnit->ubID, (INT32)pUnit->inv[ HANDPOS ].usItem,
							(INT32)FindLaunchable( pUnit, TANK_CANNON ), (INT32)OKToAttack( pUnit, NOWHERE ), (INT32)pUnit->bActionPoints, (INT32)plan.ubPossible,
							(INT32)plan.sTarget, (INT32)plan.iAttackValue, (INT32)plan.ubChanceToReallyHit, (INT32)plan.bWeaponIn );

					}
				}
				Log( "ENEMYUNITS %s id %d: class %d body %d group %d; tile %d facing %d; life %d/%d; in hand item %d with %d shots; attacking weapon %d, "
					"last target tile %d; visible %d; nearest merc %d tiles away, path cost %d",
					TANK( pUnit ) ? "tank" : ( COMBAT_JEEP( pUnit ) ? "jeep" : "robot" ), (INT32)pUnit->ubID, (INT32)pUnit->ubSoldierClass,
					(INT32)pUnit->ubBodyType, (INT32)pUnit->ubGroupID, (INT32)pUnit->sGridNo, (INT32)pUnit->ubDirection, (INT32)pUnit->stats.bLife,
					(INT32)pUnit->stats.bLifeMax, hand.exists() ? (INT32)hand.usItem : 0, hand.exists() ? (INT32)hand[ 0 ]->data.gun.ubGunShotsLeft : 0,
					(INT32)pUnit->usAttackingWeapon, (INT32)pUnit->sLastTarget, (INT32)pUnit->bVisible, iNearest, iPath );
			}
			std::string squad;
			for ( SoldierID m = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; m <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++m )
			{
				SOLDIERTYPE* pMerc = m;
				if ( !pMerc->bActive || !pMerc->bInSector )
					continue;
				CHAR8 szOne[ 48 ];
				sprintf( szOne, " %d:%d/%d", (INT32)pMerc->ubProfile, (INT32)pMerc->stats.bLife, (INT32)pMerc->stats.bLifeMax );
				squad += szOne;
			}
			const SECTORINFO& here = SectorInfo[ SECTOR( gWorldSectorX, gWorldSectorY ) ];
			Log( "ENEMYUNITS %d on the map; the sector counts tanks %d (in battle %d), jeeps %d (%d), robots %d (%d); squad life:%s", iUnits,
				(INT32)here.ubNumTanks, (INT32)here.ubTanksInBattle, (INT32)here.ubNumJeeps, (INT32)here.ubJeepsInBattle, (INT32)here.ubNumRobots,
				(INT32)here.ubRobotsInBattle, squad.c_str() );
			// who the game counts as hostile on the map (Overhead.cpp NumEnemyInSector: alive, not neutral, not on side 0);
			// going to the loaded sector from the pre-battle panel places the arriving enemies only when it counts none
			std::string hostile;
			for ( INT32 i = 0; i < TOTAL_SOLDIERS; ++i )
			{
				SOLDIERTYPE* pOne = MercPtrs[ i ];
				if ( !pOne || !pOne->bActive || !pOne->bInSector || pOne->stats.bLife <= 0 || pOne->aiData.bNeutral || pOne->bSide == 0 )
					continue;
				CHAR8 szOne[ 64 ];
				sprintf( szOne, " id %d team %d side %d profile %d body %d;", i, (INT32)pOne->bTeam, (INT32)pOne->bSide, (INT32)pOne->ubProfile, (INT32)pOne->ubBodyType );
				hostile += szOne;
			}
			Log( "ENEMYUNITS the game counts %d hostile on the map:%s", (INT32)NumEnemyInSector(), hostile.empty() ? " none" : hostile.c_str() );
			// why enemies of the sector might not be on the map yet: the clock, the waiting queue, the battle group
			GROUP* pAsd = gubVRTestASDGroup ? GetGroup( gubVRTestASDGroup ) : NULL;
			Log( "ENEMYUNITS state: game paused %d, enemies waiting to enter %d, enemy in sector %d, enemies the sector counts %d, battle group %d, "
				"pre-battle panel %d; the asdgroup group %d: %s sector %c%d between sectors %d size %d, in battle troops %d elites %d robots %d jeeps %d tanks %d",
				(INT32)GamePaused(), (INT32)gfPendingNonPlayerTeam[ ENEMY_TEAM ], (INT32)gTacticalStatus.fEnemyInSector,
				(INT32)NumNonPlayerTeamMembersInSector( gWorldSectorX, gWorldSectorY, ENEMY_TEAM ), gpBattleGroup ? (INT32)gpBattleGroup->ubGroupID : -1,
				(INT32)IsPreBattleInterfaceActive(), (INT32)gubVRTestASDGroup, pAsd ? "in" : "gone",
				pAsd ? (char)( 'A' + pAsd->ubSectorY - 1 ) : '-', pAsd ? (INT32)pAsd->ubSectorX : 0, pAsd ? (INT32)pAsd->fBetweenSectors : 0,
				pAsd ? (INT32)pAsd->ubGroupSize : 0, pAsd ? (INT32)pAsd->pEnemyGroup->ubTroopsInBattle : 0, pAsd ? (INT32)pAsd->pEnemyGroup->ubElitesInBattle : 0,
				pAsd ? (INT32)pAsd->pEnemyGroup->ubRobotsInBattle : 0, pAsd ? (INT32)pAsd->pEnemyGroup->ubJeepsInBattle : 0,
				pAsd ? (INT32)pAsd->pEnemyGroup->ubTanksInBattle : 0 );
			// where the enemies on the map stand against the map's saved edge points: an arriving group is put on the
			// points of the side it comes from (Queen Command.cpp, ChooseMapEdgepoints), so right after it has come in
			// its soldiers stand on that side's points (A7's west and east points lay above its cliff until 14 Dec 2026)
			{
				INT32* const pPoints[ 4 ] = { gps1stNorthEdgepointArray, gps1stEastEdgepointArray, gps1stSouthEdgepointArray, gps1stWestEdgepointArray };
				const UINT16 usPoints[ 4 ] = { gus1stNorthEdgepointArraySize, gus1stEastEdgepointArraySize, gus1stSouthEdgepointArraySize, gus1stWestEdgepointArraySize };
				static const char* szSide[ 5 ] = { "north", "east", "south", "west", "none" };
				INT32 iOn[ 5 ] = { 0 };
				std::string where;
				for ( SoldierID id = gTacticalStatus.Team[ ENEMY_TEAM ].bFirstID; id <= gTacticalStatus.Team[ ENEMY_TEAM ].bLastID; ++id )
				{
					SOLDIERTYPE* pOne = id;
					if ( !pOne->bActive || !pOne->bInSector || pOne->stats.bLife <= 0 )
						continue;
					INT32 iSide = 4;
					for ( INT32 iArray = 0; iArray < 4 && iSide == 4; ++iArray )
						for ( UINT16 usPoint = 0; pPoints[ iArray ] && usPoint < usPoints[ iArray ]; ++usPoint )
							if ( pPoints[ iArray ][ usPoint ] == pOne->sGridNo )
							{
								iSide = iArray;
								break;
							}
					++iOn[ iSide ];
					CHAR8 szOne[ 64 ];
					sprintf( szOne, " id %d tile %d (%s);", (INT32)pOne->ubID, (INT32)pOne->sGridNo, szSide[ iSide ] );
					where += szOne;
				}
				Log( "ENEMYUNITS edge points of the map: north %d (entry %d), east %d (entry %d), south %d (entry %d), west %d (entry %d); enemies standing on "
					"a north point %d, east %d, south %d, west %d, on none %d:%s", (INT32)usPoints[ 0 ], (INT32)gMapInformation.sNorthGridNo, (INT32)usPoints[ 1 ],
					(INT32)gMapInformation.sEastGridNo, (INT32)usPoints[ 2 ], (INT32)gMapInformation.sSouthGridNo, (INT32)usPoints[ 3 ],
					(INT32)gMapInformation.sWestGridNo, iOn[ 0 ], iOn[ 1 ], iOn[ 2 ], iOn[ 3 ], iOn[ 4 ], where.empty() ? " none" : where.c_str() );
			}
			fDone = TRUE;
			break;
		}

		case VRSTEP_CONVOY:
			switch ( step.uiKey )
			{
				case 0: VRTestConvoyReport(); break;
				case 1: VRTestConvoySend( step.uiMilliseconds ); break;
				case 2: VRTestConvoyWatch( step.uiMilliseconds ); break;
				case 3: VRTestConvoyLoot(); break;
				case 4: VRTestConvoyKill(); break;
				case 5: VRTestConvoyFloor(); break;
				case 6:
					// for a test: the highest progress, which sets a convoy's size and its vehicles (its loot goes by the current progress)
					gStrategicStatus.ubHighestProgress = (UINT8)step.uiMilliseconds;
					Log( "CONVOY highest progress set to %d", (INT32)step.uiMilliseconds );
					break;
				case 7:
					// for a test: the progress a convoy's loot is chosen by (VRConvoyLootProgress), in place of the current one
					VRConvoySetTestLootProgress( (UINT8)step.uiMilliseconds );
					Log( "CONVOY loot progress set to %d", (INT32)step.uiMilliseconds );
					break;
			}
			fDone = TRUE;
			break;

		case VRSTEP_QUIT:
			Finish( TRUE );
			return;
	}

	if ( fDone )
	{
		++gVRTest.uiCurrent;
		gVRTest.fStepStarted = FALSE;
	}
}
