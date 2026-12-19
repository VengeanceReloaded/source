#include "VRCommandOfficeTest.h"
#include "VRCommandOffice.h"
#include "Rebel Command.h"
#include "laptop.h"
#include "LaptopSave.h"
#include "DropDown.h"
#include "Button System.h"
#include "GameSettings.h"
#include "Game Clock.h"
#include "Quests.h"
#include "strategicmap.h"
#include "strategic.h"
#include "mapscreen.h"
#include "Strategic Town Loyalty.h"
#include "Town Militia.h"
#include "Campaign Types.h"
#include "Overhead.h"
#include "Assignments.h"
#include "Campaign.h"
#include "Map Information.h"
#include "Text.h"
#include "screenids.h"
#include "jascreens.h"
#include <string>
#include <vector>
#include <sstream>
#include <unordered_map>
#include <stdlib.h>

// 1.13's, which no header names
extern BOOLEAN gfTownUsesLoyalty[ MAX_TOWNS ];
extern void GoToWebPage( INT32 iPageId );
template<> void DropDownTemplate<DROPDOWN_REBEL_COMMAND_DIRECTIVE>::SetRefresh();
namespace RebelCommand
{
	extern std::vector<INT32> btnIds;
	extern INT16 iCurrentRegionId;
	extern std::unordered_map<RebelCommandAgentMissions, UINT32> missionMap;
	INT32 CalcIncomingSuppliesPerDay( RebelCommandDirectives directive );
	INT32 GetMissionCost();
	INT32 GetAdminActionCostForRegion( INT16 regionId );
}
using namespace RebelCommand;

static std::string Narrow( const CHAR16* pText )
{
	std::string out;
	for ( ; pText && *pText; ++pText )
		out += ( *pText < 128 ) ? (char)*pText : '?';
	return( out );
}

static INT32 Number( const std::vector<std::string>& words, size_t i, INT32 iDefault )
{
	return( i < words.size() ? atoi( words[ i ].c_str() ) : iDefault );
}

static BOOLEAN PageShown( void )
{
	return( guiCurrentScreen == LAPTOP_SCREEN && guiCurrentLaptopMode == LAPTOP_MODE_REBEL_COMMAND );
}

static const char* TeamText( RegionAdminStatus status )
{
	return( status == RAS_ACTIVE ? "active" : status == RAS_INACTIVE ? "inactive" : "none" );
}

static void Report( VROfficeLog Log )
{
	Log( "OFFICE day %d %02d:%02d: switched on %d, earned %d, open %d, bookmark %d; quest 1 is %d; progress %d", (INT32)GetWorldDay(), (INT32)GetWorldHour(),
		(INT32)guiMin, (INT32)gGameExternalOptions.fRebelCommandEnabled, (INT32)VRCommandOfficeEarned(), (INT32)VRCommandOfficeOpen(),
		(INT32)IsBookMarkSet( REBELCOMMAND_BOOKMARK ), (INT32)gubQuest[ QUEST_FOOD_ROUTE ], (INT32)CurrentPlayerProgressPercentage() );
	Log( "OFFICE names: bookmark \"%s\", page \"%s\"", Narrow( pBookMarkStrings[ REBELCOMMAND_BOOKMARK ] ).c_str(),
		Narrow( pWebPagesTitles[ LAPTOP_MODE_REBEL_COMMAND - LAPTOP_MODE_WWW - 1 ] ).c_str() );
	if ( !gGameExternalOptions.fRebelCommandEnabled )
		return;

	const INT32 iActive = rebelCommandSaveInfo.iActiveDirective, iSelected = rebelCommandSaveInfo.iSelectedDirective;
	Log( "OFFICE supplies %d, per day %d; money %d; directive in force %d \"%s\" level %d, chosen %d \"%s\"", (INT32)rebelCommandSaveInfo.iSupplies,
		(INT32)CalcIncomingSuppliesPerDay( (RebelCommandDirectives)iSelected ), (INT32)LaptopSaveInfo.iCurrentBalance, iActive,
		iActive >= 0 && iActive < RCD_NUM_DIRECTIVES ? Narrow( szRebelCommandDirectivesText[ iActive * 4 ] ).c_str() : "?",
		iActive >= 0 && iActive < RCD_NUM_DIRECTIVES ? (INT32)rebelCommandSaveInfo.directives[ iActive ].iLevel : -1, iSelected,
		iSelected >= 0 && iSelected < RCD_NUM_DIRECTIVES ? Narrow( szRebelCommandDirectivesText[ iSelected * 4 ] ).c_str() : "?" );
	Log( "OFFICE militia: training costs x %.2f, training speed +%d, upkeep x %.2f", GetMilitiaTrainingCostModifier(), (INT32)GetMilitiaTrainingSpeedBonus(),
		GetMilitiaUpkeepCostModifier() );

	for ( INT32 iTown = FIRST_TOWN; iTown < NUM_TOWNS; ++iTown )
	{
		if ( !gfTownUsesLoyalty[ iTown ] )
			continue;
		RegionSaveInfo& region = rebelCommandSaveInfo.regions[ iTown ];
		std::string policies;
		for ( INT32 i = 0; i < REBEL_COMMAND_MAX_ACTIONS_PER_REGION; ++i )
		{
			std::ostringstream out;
			const INT32 iAction = region.actions[ i ];
			out << ( i ? ", " : "" ) << ( iAction >= 0 && iAction < RCAA_NUM_ACTIONS ? Narrow( szRebelCommandAdminActionsText[ iAction * 2 ] ) : std::string( "?" ) )
				<< " " << (INT32)region.GetLevel( i ) << ( region.IsActive( i ) ? "" : " (off)" );
			policies += out.str();
		}
		Log( "OFFICE region %d \"%s\": on the page %d, all the enemy's %d, team %s, loyalty %d of %d, next policy costs %d; %s", iTown, Narrow( pTownNames[ iTown ] ).c_str(),
			(INT32)VRCommandOfficeShowsTown( (INT16)iTown ), (INT32)IsTownUnderCompleteControlByEnemy( (INT8)iTown ), TeamText( region.adminStatus ),
			(INT32)gTownLoyalty[ iTown ].ubRating, (INT32)region.ubMaxLoyalty, (INT32)GetAdminActionCostForRegion( (INT16)iTown ), policies.c_str() );
	}

	for ( INT32 i = 0; i < NUM_ARC_AGENT_SLOTS; ++i )
	{
		const INT32 iMission = rebelCommandSaveInfo.availableMissions[ i ];
		Log( "OFFICE mission on offer %d: %d \"%s\"", i + 1, iMission, iMission >= 0 && iMission < RCAM_NUM_MISSIONS ? Narrow( szRebelCommandAgentMissionsText[ iMission * 2 ] ).c_str() : "none" );
	}
	Log( "OFFICE the next mission costs %d supplies", (INT32)GetMissionCost() );
	for ( std::unordered_map<RebelCommandAgentMissions, UINT32>::const_iterator it = missionMap.begin(); it != missionMap.end(); ++it )
		Log( "OFFICE mission under way: %d \"%s\", %s", (INT32)it->first, Narrow( szRebelCommandAgentMissionsText[ it->first * 2 ] ).c_str(),
			( it->second & 0x80000000 ) ? "in effect" : "being prepared" );
	Log( "OFFICE effects of missions: deployment +%d north and south, +%d east and west; the enemy decides x %.2f slower; his gear %d, its state 80 becomes %d; shops +%d; targets shown %d; militia anywhere %d; his vehicles %s, their money x %.2f",
		(INT32)GetAdditionalDeployRange( INSERTION_CODE_NORTH ), (INT32)GetAdditionalDeployRange( INSERTION_CODE_EAST ), GetStrategicDecisionSpeedModifier(),
		(INT32)GetEnemyEquipmentCoolnessModifier(), (INT32)GetEnemyEquipmentStatusModifier( 80 ), (INT32)GetMerchantCoolnessBonus(), (INT32)ShowEnemyMovementTargets(),
		(INT32)CanTrainMilitiaAnywhere(), GetASDCanDeployUnits() ? "are sent" : "are held back", GetASDIncomeModifier() );

	for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( pSoldier && pSoldier->bActive && !( pSoldier->flags.uiStatusFlags & SOLDIER_VEHICLE ) )
			Log( "OFFICE merc %d \"%s\" in %c%d level %d: %s", (INT32)pSoldier->ubProfile, Narrow( pSoldier->GetName() ).c_str(), 'A' + pSoldier->sSectorY - 1,
				(INT32)pSoldier->sSectorX, (INT32)pSoldier->bSectorZ, pSoldier->bAssignment == ASSIGNMENT_REBELCOMMAND ? "away on a mission" : "with the team" );
	}
}

static void Buttons( VROfficeLog Log )
{
	if ( !PageShown() )
	{
		Log( "OFFICE buttons: FAULT, the laptop does not show the War Office" );
		return;
	}
	Log( "OFFICE the region on the page is %d \"%s\"", (INT32)iCurrentRegionId, Narrow( pTownNames[ iCurrentRegionId ] ).c_str() );
	for ( size_t i = 0; i < btnIds.size(); ++i )
	{
		const GUI_BUTTON* pButton = ButtonList[ btnIds[ i ] ];
		Log( "OFFICE button %d: \"%s\"", (INT32)i, pButton && pButton->string ? Narrow( pButton->string ).c_str() : "(no text)" );
	}
}

// a press as the mouse gives it: down, then up, to the button's own function
static void Press( INT32 iWhich, const std::string& text, VROfficeLog Log )
{
	if ( !PageShown() )
	{
		Log( "OFFICE press: FAULT, the laptop does not show the War Office" );
		return;
	}
	for ( INT32 iPass = 0; iPass < 2; ++iPass )		// the whole text first, then its beginning
	{
		INT32 iFound = 0;
		for ( size_t i = 0; i < btnIds.size(); ++i )
		{
			GUI_BUTTON* pButton = ButtonList[ btnIds[ i ] ];
			if ( !pButton || !pButton->string || !pButton->ClickCallback )
				continue;
			const std::string label = Narrow( pButton->string );
			if ( iPass ? label.compare( 0, text.size(), text ) != 0 : label != text )
				continue;
			if ( ++iFound < iWhich )
				continue;

			Log( "OFFICE press \"%s\"", label.c_str() );
			const GUI_CALLBACK callback = pButton->ClickCallback;
			callback( pButton, MSYS_CALLBACK_REASON_LBUTTON_DWN );
			callback( pButton, MSYS_CALLBACK_REASON_LBUTTON_UP );	// the page draws itself anew and the button is gone
			return;
		}
	}
	Log( "OFFICE press: FAULT, the page has no button \"%s\" number %d", text.c_str(), iWhich );
}

static void ChooseDirective( INT32 iDirective, VROfficeLog Log )
{
	if ( !PageShown() )
	{
		Log( "OFFICE directive: FAULT, the laptop does not show the War Office" );
		return;
	}
	DropDownBase& list = DropDownTemplate<DROPDOWN_REBEL_COMMAND_DIRECTIVE>::getInstance();
	const INT16 sBefore = list.GetSelectedEntryKey();
	list.SetSelectedEntryKey( (INT16)iDirective );
	if ( list.GetSelectedEntryKey() != iDirective )
	{
		list.SetSelectedEntryKey( sBefore );
		Log( "OFFICE directive: FAULT, %d is not in the page's list", iDirective );
		return;
	}
	list.SetRefresh();
	Log( "OFFICE directive %d \"%s\" chosen", iDirective, Narrow( szRebelCommandDirectivesText[ iDirective * 4 ] ).c_str() );
}

static void Sure( VROfficeLog Log )
{
	gRebelCommandSettings.iDeepDeploymentSuccessChance = 100;
	gRebelCommandSettings.iDisruptAsdSuccessChance = 100;
	gRebelCommandSettings.iForgeTransportOrdersSuccessChance = 100;
	gRebelCommandSettings.iGetEnemyMovementTargetsSuccessChance = 100;
	gRebelCommandSettings.iImproveLocalShopsSuccessChance = 100;
	gRebelCommandSettings.iReduceStrategicDecisionSpeedSuccessChance = 100;
	gRebelCommandSettings.iReduceUnalertedEnemyVisionSuccessChance = 100;
	gRebelCommandSettings.iSabotageInfantryEquipmentSuccessChance = 100;
	gRebelCommandSettings.iSabotageMechanicalUnitsSuccessChance = 100;
	gRebelCommandSettings.iSendSuppliesToTownSuccessChance = 100;
	gRebelCommandSettings.iSoldierBountiesKingpinSuccessChance = 100;
	gRebelCommandSettings.iTrainMilitiaAnywhereSuccessChance = 100;
	Log( "OFFICE forced: every mission succeeds" );
}

void VRCommandOfficeTest( const char* szLine, VROfficeLog Log )
{
	std::vector<std::string> words;
	{
		std::istringstream in( szLine ? szLine : "" );
		std::string word;
		while ( in >> word )
			words.push_back( word );
	}
	const std::string what = words.empty() ? "" : words[ 0 ];

	if ( what == "report" )
		Report( Log );
	else if ( what == "page" )
	{
		if ( guiCurrentScreen != LAPTOP_SCREEN || !IsBookMarkSet( REBELCOMMAND_BOOKMARK ) )
		{
			Log( "OFFICE page: FAULT, the laptop is not open or has no bookmark for the War Office" );
			return;
		}
		GoToWebPage( REBELCOMMAND_BOOKMARK );
		Log( "OFFICE page: the laptop goes there" );
	}
	else if ( what == "buttons" )
		Buttons( Log );
	else if ( what == "press" && words.size() >= 3 )
	{
		std::string text = words[ 2 ];
		for ( size_t i = 3; i < words.size(); ++i )
			text += " " + words[ i ];
		Press( Number( words, 1, 1 ), text, Log );
	}
	else if ( what == "directive" && words.size() == 2 )
		ChooseDirective( Number( words, 1, -1 ), Log );
	else if ( what == "supplies" && words.size() == 2 )
	{
		rebelCommandSaveInfo.iSupplies = Number( words, 1, 0 );
		Log( "OFFICE forced: supplies %d", (INT32)rebelCommandSaveInfo.iSupplies );
	}
	else if ( what == "loyalty" && words.size() == 3 )
	{
		const INT32 iTown = Number( words, 1, 0 ), iLoyalty = Number( words, 2, 0 );
		if ( iTown < FIRST_TOWN || iTown >= NUM_TOWNS || !gfTownUsesLoyalty[ iTown ] || iLoyalty < 0 || iLoyalty > 100 )
		{
			Log( "OFFICE loyalty: FAULT, needs a town with loyalty and 0 to 100" );
			return;
		}
		gTownLoyalty[ iTown ].fStarted = TRUE;
		gTownLoyalty[ iTown ].ubRating = (UINT8)iLoyalty;
		Log( "OFFICE forced: loyalty of \"%s\" %d", Narrow( pTownNames[ iTown ] ).c_str(), iLoyalty );
	}
	else if ( what == "offer" && words.size() == 3 )
	{
		for ( INT32 i = 0; i < NUM_ARC_AGENT_SLOTS; ++i )
		{
			const INT32 iMission = Number( words, i + 1, -1 );
			if ( iMission < 0 || iMission >= RCAM_NUM_MISSIONS )
			{
				Log( "OFFICE offer: FAULT, there is no mission %d", iMission );
				return;
			}
			rebelCommandSaveInfo.availableMissions[ i ] = (INT8)iMission;
		}
		Log( "OFFICE forced: missions %d and %d are on offer", Number( words, 1, -1 ), Number( words, 2, -1 ) );
	}
	else if ( what == "sure" )
		Sure( Log );
	else
		Log( "OFFICE: FAULT, unknown step \"%s\"", szLine ? szLine : "" );
}
