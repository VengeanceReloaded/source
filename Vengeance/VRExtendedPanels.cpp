#include "VRExtendedPanels.h"
#include "INIReader.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Soldier macros.h"
#include "Overhead.h"
#include "Interface.h"
#include "Font Control.h"
#include "Font.h"
#include "Render Dirty.h"
#include "Text.h"
#include "personnel.h"
#include "GameSettings.h"
#include "Assignments.h"
#include "Merc Contract.h"
#include <string>
#include <string.h>
#include <stdio.h>
#include <wchar.h>

INT32 CalcTimeLeftOnMercContract( SOLDIERTYPE *pSoldier );		// Laptop/personnel.cpp
INT8 CalculateMercsAchievementPercentage( INT32 ubProfile );	// the same file

#define SETTINGS_FILE		"Extended_Panels.INI"
#define MAX_PANELS			32
#define MAX_ROWS			32
#define TEXT_LENGTH			64

// what the team panel is made of, in pixels
#define MERC_SLOT_WIDTH		83
#define RADAR_PART_WIDTH	135

// ---------------------------------------------------------------------------------------
// Settings

enum RowKind
{
	ROW_TEXT, ROW_EMPTY, ROW_BREAK,
	ROW_NAME, ROW_BATTLES, ROW_KILLS, ROW_ASSISTS, ROW_SHOTS_FIRED, ROW_SHOTS_HIT, ROW_HIT_PERCENTAGE, ROW_TIMES_WOUNDED,
	ROW_ACHIEVEMENTS, ROW_SKILLS, ROW_DISABILITY, ROW_CHARACTER, ROW_ATTITUDE_OLD, ROW_SQUAD, ROW_TOTAL_COST,
	ROW_TOTAL_SERVICE, ROW_MEDICAL_DEPOSIT, ROW_DAILY_COST, ROW_CURRENT_CONTRACT,
	ROW_AGILITY, ROW_DEXTERITY, ROW_EXP_LVL, ROW_MARKSMANSHIP, ROW_STRENGTH, ROW_EXPLOSIVES, ROW_LEADERSHIP, ROW_WISDOM,
	ROW_MECHANICAL, ROW_MEDICAL
};

static const struct { const CHAR8* szName; RowKind kind; } gRowNames[] =
{
	{ "EXTENDED_PANEL_NAME",				ROW_NAME },
	{ "EXTENDED_PANEL_BATTLES",				ROW_BATTLES },
	{ "EXTENDED_PANEL_KILLS",				ROW_KILLS },
	{ "EXTENDED_PANEL_ASSISTS",				ROW_ASSISTS },
	{ "EXTENDED_PANEL_SHOTS_FIRED",			ROW_SHOTS_FIRED },
	{ "EXTENDED_PANEL_SHOTS_HIT",			ROW_SHOTS_HIT },
	{ "EXTENDED_PANEL_HIT_PERCENTAGE",		ROW_HIT_PERCENTAGE },
	{ "EXTENDED_PANEL_TIMES_WOUNDED",		ROW_TIMES_WOUNDED },
	{ "EXTENDED_PANEL_ACHIEVEMENTS",		ROW_ACHIEVEMENTS },
	{ "EXTENDED_PANEL_SKILLS",				ROW_SKILLS },
	{ "EXTENDED_PANEL_DISABILITY",			ROW_DISABILITY },
	{ "EXTENDED_PANEL_CHARACTER",			ROW_CHARACTER },
	{ "EXTENDED_PANEL_ATTITUDE_OLD",		ROW_ATTITUDE_OLD },
	{ "EXTENDED_PANEL_SQUAD",				ROW_SQUAD },
	{ "EXTENDED_PANEL_TOTAL_COST",			ROW_TOTAL_COST },
	{ "EXTENDED_PANEL_TOTAL_SERVICE",		ROW_TOTAL_SERVICE },
	{ "EXTENDED_PANEL_MEDICAL_DEPOSIT",		ROW_MEDICAL_DEPOSIT },
	{ "EXTENDED_PANEL_DAILY_COST",			ROW_DAILY_COST },
	{ "EXTENDED_PANEL_CURRENT_CONTRACT",	ROW_CURRENT_CONTRACT },
	{ "EXTENDED_PANEL_AGILITY",				ROW_AGILITY },
	{ "EXTENDED_PANEL_DEXTERITY",			ROW_DEXTERITY },
	{ "EXTENDED_PANEL_EXP_LVL",				ROW_EXP_LVL },
	{ "EXTENDED_PANEL_MARKSMANSHIP",		ROW_MARKSMANSHIP },
	{ "EXTENDED_PANEL_STRENGTH",			ROW_STRENGTH },
	{ "EXTENDED_PANEL_EXPLOSIVES",			ROW_EXPLOSIVES },
	{ "EXTENDED_PANEL_LEADERSHIP",			ROW_LEADERSHIP },
	{ "EXTENDED_PANEL_WISDOM",				ROW_WISDOM },
	{ "EXTENDED_PANEL_MECHANICAL",			ROW_MECHANICAL },
	{ "EXTENDED_PANEL_MEDICAL",				ROW_MEDICAL },
	{ "EXTENDED_PANEL_EMPTY",				ROW_EMPTY },
	{ "EXTENDED_PANEL_BREAK",				ROW_BREAK },
};

// The fonts a settings file may name. The game's fonts are created after the settings are read, so a
// row keeps the place in this list and the font itself is asked for when it is drawn.
enum PanelFont
{
	PF_LARGEFONT1, PF_SMALLFONT1, PF_TINYFONT1, PF_CLOCKFONT, PF_COMPFONT, PF_SMALLCOMPFONT, PF_FONT10ROMAN, PF_FONT12ROMAN,
	PF_FONT14SANSERIF, PF_MILITARYFONT1, PF_BLOCKFONT, PF_FONT10ARIAL, PF_FONT14ARIAL, PF_FONT12ARIAL, PF_FONT10ARIALBOLD,
	PF_BLOCKFONT2, PF_BLOCKFONT3, PF_FONT12ARIALFIXEDWIDTH, PF_FONT16ARIAL, PF_BLOCKFONTNARROW, PF_FONT14HUMANIST,
	PF_COUNT
};

static const CHAR8* gFontNames[ PF_COUNT ] =
{
	"LARGEFONT1", "SMALLFONT1", "TINYFONT1", "CLOCKFONT", "COMPFONT", "SMALLCOMPFONT", "FONT10ROMAN", "FONT12ROMAN",
	"FONT14SANSERIF", "MILITARYFONT1", "BLOCKFONT", "FONT10ARIAL", "FONT14ARIAL", "FONT12ARIAL", "FONT10ARIALBOLD",
	"BLOCKFONT2", "BLOCKFONT3", "FONT12ARIALFIXEDWIDTH", "FONT16ARIAL", "BLOCKFONTNARROW", "FONT14HUMANIST",
};

static INT32 FontHandle( UINT8 ubFont )
{
	switch ( ubFont )
	{
		case PF_LARGEFONT1:				return( LARGEFONT1 );
		case PF_SMALLFONT1:				return( SMALLFONT1 );
		case PF_TINYFONT1:				return( TINYFONT1 );
		case PF_CLOCKFONT:				return( CLOCKFONT );
		case PF_COMPFONT:				return( COMPFONT );
		case PF_SMALLCOMPFONT:			return( SMALLCOMPFONT );
		case PF_FONT10ROMAN:			return( FONT10ROMAN );
		case PF_FONT12ROMAN:			return( FONT12ROMAN );
		case PF_FONT14SANSERIF:			return( FONT14SANSERIF );
		case PF_MILITARYFONT1:			return( MILITARYFONT1 );
		case PF_BLOCKFONT:				return( BLOCKFONT );
		case PF_FONT14ARIAL:			return( FONT14ARIAL );
		case PF_FONT12ARIAL:			return( FONT12ARIAL );
		case PF_FONT10ARIALBOLD:		return( FONT10ARIALBOLD );
		case PF_BLOCKFONT2:				return( BLOCKFONT2 );
		case PF_BLOCKFONT3:				return( BLOCKFONT3 );
		case PF_FONT12ARIALFIXEDWIDTH:	return( FONT12ARIALFIXEDWIDTH );
		case PF_FONT16ARIAL:			return( FONT16ARIAL );
		case PF_BLOCKFONTNARROW:		return( BLOCKFONTNARROW );
		case PF_FONT14HUMANIST:			return( FONT14HUMANIST );
	}
	return( FONT10ARIAL );
}

enum RowShows { SHOW_BOTH, SHOW_LABEL, SHOW_VALUE };

// a value's standing, which decides its colour
enum Standing { ST_DESCRIPTION, ST_AWESOME, ST_GREAT, ST_NORMAL, ST_POOR, ST_AWFUL, ST_COUNT };

struct Thresholds
{
	INT32 iAwesome, iGreat, iPoor, iAwful;
};

struct PanelRow
{
	UINT8	ubKind;
	UINT8	ubShows;
	UINT8	ubLabelColor;		// 0: by the value's standing
	UINT8	ubValueColor;
	UINT8	ubLabelFont;
	UINT8	ubValueFont;
	CHAR16	sText[ TEXT_LENGTH ];	// a row of the file's own text
};

static struct
{
	BOOLEAN		fOn;
	CHAR8		szLayoutFile[ 260 ];
	INT32		iMaxPanels, iMaxRows, iMinWidth, iLeftMargin, iRightMargin, iTopMargin, iRowDistance, iColumnDistance;
	UINT8		ubColor[ ST_COUNT ];
	Thresholds	kills, assists, battles, achievements, stats, level, hitPercentage;
	INT32		iRows[ MAX_PANELS ];
	PanelRow	row[ MAX_PANELS ][ MAX_ROWS ];
} gPanels;

static UINT8 FontByName( const CHAR8* szName, UINT8 ubDefault )
{
	for ( UINT8 ubFont = 0; ubFont < PF_COUNT; ++ubFont )
	{
		if ( strcmp( szName, gFontNames[ ubFont ] ) == 0 )
			return( ubFont );
	}
	return( ubDefault );
}

static void ReadThresholds( CIniReader& ini, const CHAR8* szSection, const CHAR8* szWhat, Thresholds* pThresholds, INT32 iAwesome, INT32 iGreat, INT32 iPoor, INT32 iAwful )
{
	CHAR8 szKey[ 64 ];

	sprintf( szKey, "AWESOME_%s", szWhat );
	pThresholds->iAwesome = ini.ReadInteger( szSection, szKey, iAwesome, 0, 65535 );
	sprintf( szKey, "GREAT_%s", szWhat );
	pThresholds->iGreat = ini.ReadInteger( szSection, szKey, iGreat, 0, 65535 );
	sprintf( szKey, "POOR_%s", szWhat );
	pThresholds->iPoor = ini.ReadInteger( szSection, szKey, iPoor, 0, 65535 );
	sprintf( szKey, "AWFUL_%s", szWhat );
	pThresholds->iAwful = ini.ReadInteger( szSection, szKey, iAwful, 0, 65535 );
}

void VRLoadExtendedPanels( void )
{
	CHAR8 szValue[ 260 ];

	memset( &gPanels, 0, sizeof( gPanels ) );

	{
		CIniReader general( SETTINGS_FILE );
		gPanels.fOn = general.ReadBoolean( "General Settings", "EXTENDED_PANELS_ON", TRUE );
		general.ReadString( "General Settings", "PRESET_FILE", "default", szValue, sizeof( szValue ) );
	}
	strcpy( gPanels.szLayoutFile, ( strcmp( szValue, "default" ) != 0 && szValue[ 0 ] != 0 ) ? szValue : SETTINGS_FILE );

	CIniReader ini( gPanels.szLayoutFile );

	gPanels.ubColor[ ST_DESCRIPTION ] = (UINT8)ini.ReadInteger( "Fonts", "DESCRIPTION_COLOR", 136, 0, 255 );
	gPanels.ubColor[ ST_AWESOME ] = (UINT8)ini.ReadInteger( "Fonts", "AWESOME_COLOR", 208, 0, 255 );
	gPanels.ubColor[ ST_GREAT ] = (UINT8)ini.ReadInteger( "Fonts", "GREAT_COLOR", 134, 0, 255 );
	gPanels.ubColor[ ST_NORMAL ] = (UINT8)ini.ReadInteger( "Fonts", "NORMAL_COLOR", 136, 0, 255 );
	gPanels.ubColor[ ST_POOR ] = (UINT8)ini.ReadInteger( "Fonts", "POOR_COLOR", 138, 0, 255 );
	gPanels.ubColor[ ST_AWFUL ] = (UINT8)ini.ReadInteger( "Fonts", "AWFUL_COLOR", 162, 0, 255 );

	ini.ReadString( "Fonts", "FONT", "FONT10ARIAL", szValue, sizeof( szValue ) );
	const UINT8 ubDefaultFont = FontByName( szValue, PF_FONT10ARIAL );

	gPanels.iMaxPanels = ini.ReadInteger( "Dimensions", "MAX_NUMBER_OF_PANELS", 3, 0, MAX_PANELS );
	gPanels.iMaxRows = ini.ReadInteger( "Dimensions", "MAX_NUMBER_OF_ROWS", 8, 0, MAX_ROWS );
	gPanels.iMinWidth = ini.ReadInteger( "Dimensions", "MIN_COLUMN_WIDTH", 96, 0, 65535 );
	gPanels.iLeftMargin = ini.ReadInteger( "Dimensions", "SHIFT_FROM_LEFT_BORDER", 14, 0, 65535 );
	gPanels.iRightMargin = ini.ReadInteger( "Dimensions", "SHIFT_FROM_RIGHT_BORDER", 10, 0, 65535 );
	gPanels.iTopMargin = ini.ReadInteger( "Dimensions", "SHIFT_FROM_TOP_BORDER", 20, 0, 65535 );
	gPanels.iRowDistance = ini.ReadInteger( "Dimensions", "DISTANCE_BETWEEN_ROWS", 10, 0, 65535 );
	gPanels.iColumnDistance = ini.ReadInteger( "Dimensions", "DISTANCE_BETWEEN_COLUMNS", 8, 0, 65535 );

	// the defaults are the values the old executable ended up with
	ReadThresholds( ini, "Kills Tresholds", "KILLS", &gPanels.kills, 1000, 100, 10, 0 );
	ReadThresholds( ini, "Assists Tresholds", "ASSISTS", &gPanels.assists, 1000, 100, 10, 0 );
	ReadThresholds( ini, "Battles Tresholds", "BATTLES", &gPanels.battles, 100, 25, 5, 0 );
	ReadThresholds( ini, "Achievements Tresholds", "ACHIEVEMENTS", &gPanels.achievements, 50, 25, 5, 0 );
	ReadThresholds( ini, "Stats Tresholds", "STATS", &gPanels.stats, 90, 75, 20, 0 );
	ReadThresholds( ini, "Level Tresholds", "LEVEL", &gPanels.level, 8, 5, 3, 1 );
	ReadThresholds( ini, "Hit Percentage Tresholds", "HIT_PERCENTAGE", &gPanels.hitPercentage, 90, 75, 20, 0 );

	for ( INT32 iPanel = 0; iPanel < gPanels.iMaxPanels; ++iPanel )
	{
		CHAR8 szSection[ 32 ];
		CHAR8 szKey[ 32 ];

		sprintf( szSection, "Panel %d", iPanel );
		gPanels.iRows[ iPanel ] = __min( ini.ReadInteger( szSection, "ROWS", 0, 0, MAX_ROWS ), gPanels.iMaxRows );

		for ( INT32 iRow = 0; iRow < gPanels.iRows[ iPanel ]; ++iRow )
		{
			PanelRow& row = gPanels.row[ iPanel ][ iRow ];

			sprintf( szKey, "ROW_%d", iRow );
			ini.ReadString( szSection, szKey, "EXTENDED_PANEL_EMPTY", szValue, sizeof( szValue ) );

			row.ubKind = ROW_TEXT;
			for ( size_t i = 0; i < sizeof( gRowNames ) / sizeof( gRowNames[ 0 ] ); ++i )
			{
				if ( strcmp( szValue, gRowNames[ i ].szName ) == 0 )
				{
					row.ubKind = (UINT8)gRowNames[ i ].kind;
					break;
				}
			}
			if ( row.ubKind == ROW_TEXT )
				swprintf( row.sText, TEXT_LENGTH, L"%hs", szValue );

			sprintf( szKey, "TYPE_%d", iRow );
			ini.ReadString( szSection, szKey, "BOTH", szValue, sizeof( szValue ) );
			row.ubShows = ( strcmp( szValue, "LABEL" ) == 0 ) ? SHOW_LABEL : ( ( strcmp( szValue, "VALUE" ) == 0 ) ? SHOW_VALUE : SHOW_BOTH );

			sprintf( szKey, "LABEL_COLOR_%d", iRow );
			row.ubLabelColor = (UINT8)ini.ReadInteger( szSection, szKey, 0, 0, 255 );
			sprintf( szKey, "VALUE_COLOR_%d", iRow );
			row.ubValueColor = (UINT8)ini.ReadInteger( szSection, szKey, 0, 0, 255 );

			sprintf( szKey, "LABEL_FONT_%d", iRow );
			ini.ReadString( szSection, szKey, "", szValue, sizeof( szValue ) );
			row.ubLabelFont = FontByName( szValue, ubDefaultFont );
			sprintf( szKey, "VALUE_FONT_%d", iRow );
			ini.ReadString( szSection, szKey, "", szValue, sizeof( szValue ) );
			row.ubValueFont = FontByName( szValue, ubDefaultFont );
		}
	}
}

// ---------------------------------------------------------------------------------------
// What a row says

struct RowText
{
	CHAR16	sLabel[ TEXT_LENGTH ];
	CHAR16	sValue[ TEXT_LENGTH ];
	UINT8	ubLabelStanding;
	UINT8	ubValueStanding;
};

static void Put( CHAR16* pTo, const CHAR16* pFrom )
{
	if ( pFrom == NULL )
		pFrom = L"";
	wcsncpy( pTo, pFrom, TEXT_LENGTH - 1 );
	pTo[ TEXT_LENGTH - 1 ] = 0;
}

static void PutNumber( CHAR16* pTo, INT32 iNumber, const CHAR16* pAfter )
{
	swprintf( pTo, TEXT_LENGTH, L"%d%s", iNumber, pAfter ? pAfter : L"" );
}

static void PutMoney( CHAR16* pTo, INT32 iAmount )
{
	Put( pTo, FormatMoney( iAmount ).c_str() );
}

// A label out of a text of the personnel file that goes on with a number ("Shots fired: %d"): the
// text up to the number's place.
static void PutLabelBeforeNumber( CHAR16* pTo, const CHAR16* pFrom )
{
	Put( pTo, pFrom );

	CHAR16* pPercent = wcschr( pTo, L'%' );
	if ( pPercent )
		*pPercent = 0;
	for ( size_t uiLength = wcslen( pTo ); uiLength > 0 && pTo[ uiLength - 1 ] == L' '; --uiLength )
		pTo[ uiLength - 1 ] = 0;
}

static UINT8 StandingOf( INT32 iValue, const Thresholds& thresholds )
{
	if ( iValue >= thresholds.iAwesome )
		return( ST_AWESOME );
	if ( iValue >= thresholds.iGreat )
		return( ST_GREAT );
	if ( iValue <= thresholds.iAwful )
		return( ST_AWFUL );
	if ( iValue <= thresholds.iPoor )
		return( ST_POOR );
	return( ST_NORMAL );
}

static void Stat( RowText* pText, SOLDIERTYPE* pSoldier, INT32 iLabel, INT32 iValue, const Thresholds& thresholds )
{
	Put( pText->sLabel, pPersonnelScreenStrings[ iLabel ] );

	if ( AM_A_ROBOT( pSoldier ) )
	{
		Put( pText->sValue, gpStrategicString[ STR_PB_NOTAPPLICABLE_ABBREVIATION ] );
		return;
	}

	PutNumber( pText->sValue, iValue, NULL );
	pText->ubValueStanding = StandingOf( iValue, thresholds );
}

// One row that is not a row of traits.
static void RowContents( const PanelRow& row, SOLDIERTYPE* pSoldier, RowText* pText )
{
	MERCPROFILESTRUCT& profile = gMercProfiles[ pSoldier->ubProfile ];
	const auto& records = profile.records;

	pText->sLabel[ 0 ] = 0;
	pText->sValue[ 0 ] = 0;
	pText->ubLabelStanding = ST_DESCRIPTION;
	pText->ubValueStanding = ST_NORMAL;

	switch ( row.ubKind )
	{
		case ROW_TEXT:
			// the same text on both sides; the layout says which of the two is shown
			Put( pText->sLabel, row.sText );
			Put( pText->sValue, row.sText );
			break;

		case ROW_NAME:
			Put( pText->sLabel, profile.zName );
			break;

		case ROW_KILLS:
		{
			const INT32 iKills = records.usKillsElites + records.usKillsRegulars + records.usKillsAdmins + records.usKillsHostiles +
								 records.usKillsCreatures + records.usKillsZombies + records.usKillsTanks + records.usKillsOthers;
			Put( pText->sLabel, pPersonnelScreenStrings[ PRSNL_TXT_KILLS ] );
			PutNumber( pText->sValue, iKills, NULL );
			pText->ubValueStanding = StandingOf( iKills, gPanels.kills );
			break;
		}

		case ROW_ASSISTS:
		{
			const INT32 iAssists = records.usAssistsMercs + records.usAssistsMilitia + records.usAssistsOthers;
			Put( pText->sLabel, pPersonnelScreenStrings[ PRSNL_TXT_ASSISTS ] );
			PutNumber( pText->sValue, iAssists, NULL );
			pText->ubValueStanding = StandingOf( iAssists, gPanels.assists );
			break;
		}

		case ROW_BATTLES:
		{
			const INT32 iBattles = records.usBattlesTactical + records.usBattlesAutoresolve;
			Put( pText->sLabel, pPersonnelScreenStrings[ PRSNL_TXT_BATTLES ] );
			PutNumber( pText->sValue, iBattles, NULL );
			pText->ubValueStanding = StandingOf( iBattles, gPanels.battles );
			break;
		}

		case ROW_SHOTS_FIRED:
			PutLabelBeforeNumber( pText->sLabel, pPersonnelRecordsHelpTexts[ 10 ] );
			PutNumber( pText->sValue, records.usShotsFired, NULL );
			break;

		case ROW_SHOTS_HIT:
			PutLabelBeforeNumber( pText->sLabel, pPersonnelRecordsHelpTexts[ 16 ] );
			PutNumber( pText->sValue, records.usShotsHit, NULL );
			break;

		case ROW_HIT_PERCENTAGE:
		{
			const UINT32 uiAttacks = records.usShotsFired + records.usMissilesLaunched + records.usGrenadesThrown + records.usKnivesThrown +
									 records.usBladeAttacks + records.usHtHAttacks;
			const INT32 iHits = ( uiAttacks > 0 ) ? (INT32)__min( 100, records.usShotsHit * 100 / uiAttacks ) : 0;
			Put( pText->sLabel, pPersonnelScreenStrings[ PRSNL_TXT_HIT_PERCENTAGE ] );
			PutNumber( pText->sValue, iHits, L" %" );
			pText->ubValueStanding = StandingOf( iHits, gPanels.hitPercentage );
			break;
		}

		case ROW_TIMES_WOUNDED:
			Put( pText->sLabel, pPersonnelScreenStrings[ PRSNL_TXT_TIMES_WOUNDED ] );
			PutNumber( pText->sValue, records.usTimesWoundedShot + records.usTimesWoundedStabbed + records.usTimesWoundedPunched / 2 +
									  records.usTimesWoundedBlasted, NULL );
			break;

		case ROW_ACHIEVEMENTS:
		{
			const INT32 iAchievements = CalculateMercsAchievementPercentage( pSoldier->ubProfile );
			Put( pText->sLabel, pPersonnelScreenStrings[ PRSNL_TXT_ACHIEVEMNTS ] );
			PutNumber( pText->sValue, iAchievements, L" %" );
			pText->ubValueStanding = StandingOf( iAchievements, gPanels.achievements );
			break;
		}

		case ROW_DISABILITY:
			Put( pText->sLabel, pPersonnelRecordsHelpTexts[ 44 ] );
			Put( pText->sValue, gzIMPDisabilityTraitText[ profile.bDisability ] );
			pText->ubValueStanding = ( profile.bDisability == 0 ) ? ST_NORMAL : ST_AWFUL;
			break;

		case ROW_CHARACTER:
			// the character with the new traits, the attitude with the old ones; as the old code had it, both
			// are named from the list of characters
			Put( pText->sLabel, pPersonnelRecordsHelpTexts[ gGameOptions.fNewTraitSystem ? 43 : 45 ] );
			Put( pText->sValue, gzIMPCharacterTraitText[ gGameOptions.fNewTraitSystem ? profile.bCharacterTrait : profile.bAttitude ] );
			break;

		case ROW_ATTITUDE_OLD:
			if ( gGameOptions.fNewTraitSystem )
			{
				Put( pText->sLabel, pPersonnelRecordsHelpTexts[ 45 ] );
				Put( pText->sValue, gzIMPCharacterTraitText[ profile.bAttitude ] );
			}
			break;

		case ROW_SQUAD:
			Put( pText->sLabel, pUpperLeftMapScreenStrings[ 0 ] );
			Put( pText->sValue, pAssignmentStrings[ pSoldier->bAssignment ] );
			break;

		case ROW_TOTAL_COST:
			Put( pText->sLabel, pPersonnelScreenStrings[ PRSNL_TXT_TOTAL_COST ] );
			PutMoney( pText->sValue, (INT32)profile.uiTotalCostToDate );
			break;

		case ROW_TOTAL_SERVICE:
			Put( pText->sLabel, pPersonnelScreenStrings[ PRSNL_TXT_TOTAL_SERVICE ] );
			swprintf( pText->sValue, TEXT_LENGTH, L"%d %s", (INT32)profile.usTotalDaysServed, gpStrategicString[ STR_PB_DAYS_ABBREVIATION ] );
			break;

		case ROW_MEDICAL_DEPOSIT:
			// for a M.E.R.C. merc: what is owed for him
			if ( pSoldier->ubWhatKindOfMercAmI == MERC_TYPE__MERC )
			{
				Put( pText->sLabel, pPersonnelScreenStrings[ PRSNL_TXT_UNPAID_AMOUNT ] );
				PutMoney( pText->sValue, profile.sSalary * profile.iMercMercContractLength );
			}
			else
			{
				Put( pText->sLabel, pPersonnelScreenStrings[ PRSNL_TXT_MED_DEPOSIT ] );
				PutMoney( pText->sValue, profile.sMedicalDepositAmount );
			}
			break;

		case ROW_DAILY_COST:
		{
			INT32 iDaily = profile.sSalary;
			if ( pSoldier->ubWhatKindOfMercAmI == MERC_TYPE__AIM_MERC )
			{
				if ( pSoldier->bTypeOfLastContract == CONTRACT_EXTEND_2_WEEK )
					iDaily = (INT32)( profile.uiBiWeeklySalary / 14 );
				else if ( pSoldier->bTypeOfLastContract == CONTRACT_EXTEND_1_WEEK )
					iDaily = (INT32)( profile.uiWeeklySalary / 7 );
			}
			Put( pText->sLabel, pPersonnelScreenStrings[ PRSNL_TXT_DAILY_COST ] );
			PutMoney( pText->sValue, iDaily );
			break;
		}

		case ROW_CURRENT_CONTRACT:
			Put( pText->sLabel, pPersonnelScreenStrings[ PRSNL_TXT_CURRENT_CONTRACT ] );
			if ( pSoldier->ubWhatKindOfMercAmI == MERC_TYPE__AIM_MERC || pSoldier->ubProfile == SLAY )
			{
				const INT32 iMinutesInDay = 24 * 60;
				const INT32 iLeft = CalcTimeLeftOnMercContract( pSoldier );

				if ( iLeft / iMinutesInDay )
				{
					swprintf( pText->sValue, TEXT_LENGTH, L"%d%s %d%s / %d%s", iLeft / iMinutesInDay, gpStrategicString[ STR_PB_DAYS_ABBREVIATION ],
						( iLeft % iMinutesInDay ) / 60, gpStrategicString[ STR_PB_HOURS_ABBREVIATION ], pSoldier->iTotalContractLength,
						gpStrategicString[ STR_PB_DAYS_ABBREVIATION ] );
				}
				else
				{
					// under a day left
					swprintf( pText->sValue, TEXT_LENGTH, L"%d%s / %d%s", ( iLeft % iMinutesInDay ) / 60, gpStrategicString[ STR_PB_HOURS_ABBREVIATION ],
						pSoldier->iTotalContractLength, gpStrategicString[ STR_PB_DAYS_ABBREVIATION ] );
					pText->ubValueStanding = ST_AWFUL;
				}
			}
			else
			{
				Put( pText->sValue, gpStrategicString[ STR_PB_NOTAPPLICABLE_ABBREVIATION ] );
			}
			break;

		case ROW_AGILITY:		Stat( pText, pSoldier, PRSNL_TXT_AGILITY, profile.bAgility, gPanels.stats );				break;
		case ROW_DEXTERITY:		Stat( pText, pSoldier, PRSNL_TXT_DEXTERITY, profile.bDexterity, gPanels.stats );			break;
		case ROW_STRENGTH:		Stat( pText, pSoldier, PRSNL_TXT_STRENGTH, profile.bStrength, gPanels.stats );				break;
		case ROW_LEADERSHIP:	Stat( pText, pSoldier, PRSNL_TXT_LEADERSHIP, profile.bLeadership, gPanels.stats );			break;
		case ROW_WISDOM:		Stat( pText, pSoldier, PRSNL_TXT_WISDOM, profile.bWisdom, gPanels.stats );					break;
		case ROW_MARKSMANSHIP:	Stat( pText, pSoldier, PRSNL_TXT_MARKSMANSHIP, profile.bMarksmanship, gPanels.stats );		break;
		case ROW_MECHANICAL:	Stat( pText, pSoldier, PRSNL_TXT_MECHANICAL, profile.bMechanical, gPanels.stats );			break;
		case ROW_EXPLOSIVES:	Stat( pText, pSoldier, PRSNL_TXT_EXPLOSIVES, profile.bExplosive, gPanels.stats );			break;
		case ROW_MEDICAL:		Stat( pText, pSoldier, PRSNL_TXT_MEDICAL, profile.bMedical, gPanels.stats );				break;
		case ROW_EXP_LVL:		Stat( pText, pSoldier, PRSNL_TXT_EXP_LVL, profile.bExpLevel, gPanels.level );				break;
	}
}

// The merc's traits over iRows rows of a panel that follow one another. The first row carries the label
// "Skills"; with more traits than rows, the last row says "More...".
static void TraitRows( SOLDIERTYPE* pSoldier, RowText* pTexts, INT32 iRows )
{
	for ( INT32 iRow = 0; iRow < iRows; ++iRow )
	{
		pTexts[ iRow ].sLabel[ 0 ] = 0;
		pTexts[ iRow ].sValue[ 0 ] = 0;
		pTexts[ iRow ].ubLabelStanding = ST_NORMAL;
		pTexts[ iRow ].ubValueStanding = ST_NORMAL;
	}
	if ( iRows <= 0 )
		return;

	Put( pTexts[ 0 ].sLabel, pPersonnelScreenStrings[ PRSNL_TXT_SKILLS ] );

	if ( AM_A_ROBOT( pSoldier ) )
	{
		Put( pTexts[ 0 ].sValue, gpStrategicString[ STR_PB_NOTAPPLICABLE_ABBREVIATION ] );
		return;
	}

	if ( !gGameOptions.fNewTraitSystem )
	{
		const INT8 bSkill1 = gMercProfiles[ pSoldier->ubProfile ].bSkillTraits[ 0 ];
		const INT8 bSkill2 = gMercProfiles[ pSoldier->ubProfile ].bSkillTraits[ 1 ];
		INT32 iRow = 0;

		if ( bSkill1 == 0 && bSkill2 == 0 )
		{
			Put( pTexts[ 0 ].sValue, pPersonnelScreenStrings[ PRSNL_TXT_NOSKILLS ] );
			pTexts[ 0 ].ubValueStanding = ST_AWFUL;
		}
		else if ( bSkill1 == bSkill2 )
		{
			// the same one twice: an expert
			swprintf( pTexts[ 0 ].sValue, TEXT_LENGTH, L"%s %s", gzMercSkillText[ bSkill1 ], gzMercSkillText[ EXPERT ] );
			pTexts[ 0 ].ubValueStanding = ST_GREAT;
		}
		else
		{
			if ( bSkill1 != 0 )
				Put( pTexts[ iRow++ ].sValue, gzMercSkillText[ bSkill1 ] );
			if ( bSkill2 != 0 && iRow < iRows )
				Put( pTexts[ iRow++ ].sValue, gzMercSkillText[ bSkill2 ] );
		}
		return;
	}

	// the new traits, in their own order, as the personnel file lists them
	INT32 iShown = 0;
	INT32 iTraits = 0;
	for ( UINT8 ubTrait = 1; ubTrait < NUM_SKILLTRAITS_NT; ++ubTrait )
	{
		if ( ProfileHasSkillTrait( pSoldier->ubProfile, ubTrait ) > 0 )
			++iTraits;
	}

	if ( iTraits == 0 )
	{
		Put( pTexts[ 0 ].sValue, pPersonnelScreenStrings[ PRSNL_TXT_NOSKILLS ] );
		pTexts[ 0 ].ubValueStanding = ST_AWFUL;
		return;
	}

	for ( UINT8 ubTrait = 1; ubTrait < NUM_SKILLTRAITS_NT && iShown < iRows; ++ubTrait )
	{
		const INT8 bLevel = ProfileHasSkillTrait( pSoldier->ubProfile, ubTrait );
		if ( bLevel <= 0 )
			continue;

		if ( iShown == iRows - 1 && iTraits > iRows )
		{
			// no row left for the rest
			Put( pTexts[ iShown ].sValue, gzMercSkillTextNew[ 2 * NEWTRAIT_MERCSKILL_EXPERTOFFSET + 1 ] );
			++iShown;
			break;
		}

		if ( bLevel >= 2 )
		{
			Put( pTexts[ iShown ].sValue, gzMercSkillTextNew[ ubTrait + NEWTRAIT_MERCSKILL_EXPERTOFFSET ] );
			pTexts[ iShown ].ubValueStanding = ST_AWESOME;
		}
		else
		{
			Put( pTexts[ iShown ].sValue, gzMercSkillTextNew[ ubTrait ] );
			pTexts[ iShown ].ubValueStanding = MajorTrait( ubTrait ) ? ST_GREAT : ST_NORMAL;
		}
		++iShown;
	}
}

// ---------------------------------------------------------------------------------------
// Layout

// How many panels fit beside the squad's slots, and how wide each is.
static INT32 PanelsThatFit( INT32* piWidth )
{
	const INT32 iFree = INTERFACE_WIDTH - RADAR_PART_WIDTH - gGameOptions.ubSquadSize * MERC_SLOT_WIDTH;
	INT32 iPanels = 0;

	*piWidth = 0;

	while ( iPanels < gPanels.iMaxPanels &&
			iFree > gPanels.iLeftMargin + ( iPanels + 1 ) * gPanels.iMinWidth + iPanels * gPanels.iColumnDistance + gPanels.iRightMargin )
	{
		++iPanels;
	}

	if ( iPanels > 0 )
		*piWidth = ( iFree - gPanels.iLeftMargin - ( iPanels - 1 ) * gPanels.iColumnDistance - gPanels.iRightMargin ) / iPanels;

	return( iPanels );
}

static INT32 PanelLeft( INT32 iPanel, INT32 iWidth )
{
	return( INTERFACE_START_X + gGameOptions.ubSquadSize * MERC_SLOT_WIDTH + gPanels.iLeftMargin + iPanel * ( iWidth + gPanels.iColumnDistance ) );
}

static INT32 RowTop( INT32 iRow )
{
	return( INTERFACE_START_Y + gPanels.iTopMargin + iRow * gPanels.iRowDistance );
}

// What a row of the layout makes of what there is to say: which side is shown, in which colours.
static void Arrange( const PanelRow& row, RowText* pText, UINT8* pubLabelColor, UINT8* pubValueColor )
{
	if ( row.ubShows == SHOW_LABEL )
		pText->sValue[ 0 ] = 0;
	else if ( row.ubShows == SHOW_VALUE )
		pText->sLabel[ 0 ] = 0;

	*pubLabelColor = row.ubLabelColor ? row.ubLabelColor : gPanels.ubColor[ pText->ubLabelStanding ];
	*pubValueColor = row.ubValueColor ? row.ubValueColor : gPanels.ubColor[ pText->ubValueStanding ];
}

// Calls pfnRow for every row there is to show, in order. The rows of traits that follow one another are
// filled together.
template <typename Visitor>
static void ForEachRow( SOLDIERTYPE* pSoldier, INT32 iPanels, Visitor visit )
{
	for ( INT32 iPanel = 0; iPanel < iPanels; ++iPanel )
	{
		for ( INT32 iRow = 0; iRow < gPanels.iRows[ iPanel ]; )
		{
			const PanelRow& row = gPanels.row[ iPanel ][ iRow ];

			if ( row.ubKind == ROW_BREAK )
				break;

			if ( row.ubKind == ROW_SKILLS )
			{
				RowText traits[ MAX_ROWS ];
				INT32 iTraitRows = 0;

				while ( iRow + iTraitRows < gPanels.iRows[ iPanel ] && gPanels.row[ iPanel ][ iRow + iTraitRows ].ubKind == ROW_SKILLS )
					++iTraitRows;

				TraitRows( pSoldier, traits, iTraitRows );
				for ( INT32 i = 0; i < iTraitRows; ++i )
					visit( iPanel, iRow + i, gPanels.row[ iPanel ][ iRow + i ], traits[ i ] );

				iRow += iTraitRows;
				continue;
			}

			RowText text;
			RowContents( row, pSoldier, &text );
			visit( iPanel, iRow, row, text );
			++iRow;
		}
	}
}

// ---------------------------------------------------------------------------------------
// Drawing

void VRDrawExtendedPanels( SOLDIERTYPE* pSoldier )
{
	if ( !gPanels.fOn || pSoldier == NULL || pSoldier->ubProfile == NO_PROFILE )
		return;
	if ( gusSelectedSoldier != pSoldier->ubID || gTacticalStatus.ubCurrentTeam != OUR_TEAM || !OK_INTERRUPT_MERC( pSoldier ) )
		return;

	INT32 iWidth = 0;
	const INT32 iPanels = PanelsThatFit( &iWidth );
	const INT32 iBottom = INTERFACE_START_Y + INTERFACE_HEIGHT;

	ForEachRow( pSoldier, iPanels, [ & ]( INT32 iPanel, INT32 iRow, const PanelRow& row, RowText& text )
	{
		UINT8 ubLabelColor = 0, ubValueColor = 0;
		Arrange( row, &text, &ubLabelColor, &ubValueColor );

		const INT32 iLabelFont = FontHandle( row.ubLabelFont );
		const INT32 iValueFont = FontHandle( row.ubValueFont );
		const INT16 sX = (INT16)PanelLeft( iPanel, iWidth );
		const INT16 sY = (INT16)RowTop( iRow );

		// a row that would run out of the team panel is left out
		if ( sY + (INT32)__max( GetFontHeight( iLabelFont ), GetFontHeight( iValueFont ) ) > iBottom )
			return;

		if ( text.sLabel[ 0 ] != 0 )
		{
			SetFont( iLabelFont );
			SetFontBackground( FONT_MCOLOR_BLACK );
			SetFontForeground( ubLabelColor );
			mprintf( sX, sY, L"%s", text.sLabel );
			gprintfRestore( sX, sY, L"%s", text.sLabel );
		}

		if ( text.sValue[ 0 ] != 0 )
		{
			INT16 sValueX = 0, sUnused = 0;

			SetFont( iValueFont );
			SetFontBackground( FONT_MCOLOR_BLACK );
			SetFontForeground( ubValueColor );
			FindFontRightCoordinates( sX, 0, (INT16)iWidth, 0, text.sValue, iValueFont, &sValueX, &sUnused );
			mprintf( sValueX, sY, L"%s", text.sValue );
			gprintfRestore( sValueX, sY, L"%s", text.sValue );
		}
	} );
}

// ---------------------------------------------------------------------------------------
// For a test

static std::string Plain( const CHAR16* pText )
{
	std::string plain;
	for ( size_t i = 0; pText[ i ] != 0; ++i )
		plain += ( pText[ i ] >= 32 && pText[ i ] < 127 ) ? (char)pText[ i ] : '?';
	return( plain );
}

void VRDescribeExtendedPanels( SOLDIERTYPE* pSoldier, void (*pfnLine)( const char* szLine ) )
{
	char szLine[ 400 ];
	INT32 iWidth = 0;
	const INT32 iPanels = PanelsThatFit( &iWidth );

	sprintf( szLine, "on %d, layout from \"%s\": at most %d panels of at most %d rows, column at least %d wide, margins %d left %d right %d top, rows %d apart, columns %d apart",
		(INT32)gPanels.fOn, gPanels.szLayoutFile, gPanels.iMaxPanels, gPanels.iMaxRows, gPanels.iMinWidth, gPanels.iLeftMargin, gPanels.iRightMargin,
		gPanels.iTopMargin, gPanels.iRowDistance, gPanels.iColumnDistance );
	pfnLine( szLine );

	sprintf( szLine, "thresholds awesome/great/poor/awful: kills %d/%d/%d/%d, assists %d/%d/%d/%d, battles %d/%d/%d/%d, achievements %d/%d/%d/%d, stats %d/%d/%d/%d, level %d/%d/%d/%d, hit percentage %d/%d/%d/%d",
		gPanels.kills.iAwesome, gPanels.kills.iGreat, gPanels.kills.iPoor, gPanels.kills.iAwful,
		gPanels.assists.iAwesome, gPanels.assists.iGreat, gPanels.assists.iPoor, gPanels.assists.iAwful,
		gPanels.battles.iAwesome, gPanels.battles.iGreat, gPanels.battles.iPoor, gPanels.battles.iAwful,
		gPanels.achievements.iAwesome, gPanels.achievements.iGreat, gPanels.achievements.iPoor, gPanels.achievements.iAwful,
		gPanels.stats.iAwesome, gPanels.stats.iGreat, gPanels.stats.iPoor, gPanels.stats.iAwful,
		gPanels.level.iAwesome, gPanels.level.iGreat, gPanels.level.iPoor, gPanels.level.iAwful,
		gPanels.hitPercentage.iAwesome, gPanels.hitPercentage.iGreat, gPanels.hitPercentage.iPoor, gPanels.hitPercentage.iAwful );
	pfnLine( szLine );

	sprintf( szLine, "interface %d wide from x %d, squad of %d: %d free pixels, %d panels fit, each %d wide; the team panel ends at y %d",
		(INT32)INTERFACE_WIDTH, (INT32)INTERFACE_START_X, (INT32)gGameOptions.ubSquadSize,
		(INT32)( INTERFACE_WIDTH - RADAR_PART_WIDTH - gGameOptions.ubSquadSize * MERC_SLOT_WIDTH ), iPanels, iWidth,
		(INT32)( INTERFACE_START_Y + INTERFACE_HEIGHT ) );
	pfnLine( szLine );

	if ( pSoldier == NULL || pSoldier->ubProfile == NO_PROFILE )
		return;

	// every panel of the layout, also those that do not fit now
	ForEachRow( pSoldier, gPanels.iMaxPanels, [ & ]( INT32 iPanel, INT32 iRow, const PanelRow& row, RowText& text )
	{
		UINT8 ubLabelColor = 0, ubValueColor = 0;
		Arrange( row, &text, &ubLabelColor, &ubValueColor );

		sprintf( szLine, "panel %d row %d (kind %d) at x %d y %d: \"%s\" in colour %d font %s | \"%s\" in colour %d font %s%s",
			iPanel, iRow, (INT32)row.ubKind, PanelLeft( iPanel, iWidth ), RowTop( iRow ), Plain( text.sLabel ).c_str(), (INT32)ubLabelColor,
			gFontNames[ row.ubLabelFont ], Plain( text.sValue ).c_str(), (INT32)ubValueColor, gFontNames[ row.ubValueFont ],
			( iPanel >= iPanels ) ? " (this panel does not fit)" : "" );
		pfnLine( szLine );
	} );
}
