#include "VRCommandOffice.h"
#include "VRStoryNumbers.h"
#include "Quests.h"
#include "Rebel Command.h"
#include "strategicmap.h"
#include "mapscreen.h"
#include "Strategic Town Loyalty.h"
#include "Overhead.h"
#include "Interface.h"
#include "GameSettings.h"
#include "finances.h"
#include "laptop.h"
#include "Text.h"
#include "VRText.h"
#include "message.h"
#include "Font Control.h"

extern BOOLEAN gfTownUsesLoyalty[ MAX_TOWNS ];

// --- when it opens ----------------------------------------------------------------------------------------------

BOOLEAN VRCommandOfficeOpen( void )
{
	return( gubFact[ VR_FACT_WAR_OFFICE_OPEN ] != 0 );
}

BOOLEAN VRCommandOfficeEarned( void )
{
	// Miguel is found
	if ( gubQuest[ QUEST_FOOD_ROUTE ] == QUESTDONE )
		return( TRUE );

	// Agatha's job is not taken yet
	if ( gubQuest[ QUEST_FOOD_ROUTE ] == QUESTNOTSTARTED )
		return( FALSE );

	for ( INT32 iTown = FIRST_TOWN; iTown < NUM_TOWNS; ++iTown )
	{
		if ( iTown != OMERTA && gfTownUsesLoyalty[ iTown ] && !IsTownUnderCompleteControlByEnemy( (INT8)iTown ) )
			return( TRUE );
	}

	return( FALSE );
}

void VRCommandOfficeHourly( void )
{
	// switched off: nothing is noted down either, so that switching it on later still brings the message
	if ( !gGameExternalOptions.fRebelCommandEnabled || VRCommandOfficeOpen() || !VRCommandOfficeEarned() )
		return;

	// not in the middle of a fight; the next hour will do
	if ( gTacticalStatus.uiFlags & INCOMBAT )
		return;

	SetFactTrue( VR_FACT_WAR_OFFICE_OPEN );
	RebelCommand::ShowWebsiteAvailableMessage();
}

BOOLEAN VRCommandOfficeShowsTown( INT16 sTown )
{
	// 1.13's name is the wrong way round: TRUE is a town the map shows
	return( sTown > BLANK_SECTOR && sTown < NUM_TOWNS && gfHiddenTown[ sTown ] );
}

// --- the limit of loyalty ---------------------------------------------------------------------------------------

UINT8 VRLoyaltyLimit( INT16 sTown )
{
	if ( !gGameExternalOptions.fRebelCommandEnabled || sTown < FIRST_TOWN || sTown >= NUM_TOWNS || !gfTownUsesLoyalty[ sTown ] )
		return( 0 );

	const UINT8 ubLimit = RebelCommand::GetMaxTownLoyalty( (INT8)sTown );
	return( ubLimit < MAX_LOYALTY_VALUE ? ubLimit : 0 );
}

void VRLoyaltyChanged( INT16 sTown, UINT8 ubBefore )
{
	// the limit last spoken of, per town: taxes take a little loyalty every day, and the next win would say it all again
	static UINT8 ubSaid[ MAX_TOWNS ] = { 0 };

	const UINT8 ubLimit = VRLoyaltyLimit( sTown );
	if ( !ubLimit || ubBefore >= ubLimit || gTownLoyalty[ sTown ].ubRating < ubLimit || ubSaid[ sTown ] == ubLimit )
		return;

	ubSaid[ sTown ] = ubLimit;
	ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, VRText( VRCommandOfficeOpen() ? VR_TEXT_LOYALTY_AT_LIMIT : VR_TEXT_LOYALTY_AT_LIMIT_EARLY ),
		pTownNames[ sTown ], (INT32)ubLimit );
}

// --- its texts --------------------------------------------------------------------------------------------------

// Whole copies of 1.13's English tables (i18n/_EnglishText.cpp), so that the pages speak one language. The order is the
// one of the enums in Strategic/Rebel Command.cpp: a text 1.13 adds there has to be added here. Lines marked VR differ.

static STR16 gOfficeText[] =	// szRebelCommandText
{
	L"National Overview",
	L"Regional Overview",
	L"Mission Overview",
	L"Select View:",
	L"Regional (2)",
	L"National (1)",
	L"Mission (3)",
	L"Supplies:",
	L"Incoming Supplies",
	L"Intel:",
	L"/day",
	L"Current Directive",
	L"Improve Directive ($%d)",
	L"Improving the selected directive will cost $%d. Confirm expenditure?",
	L"Insufficient funds.",
	L"New directive will take effect at 00:00.",
	L"Militia Overview",
	L"Green:",
	L"Regular:",
	L"Elite:",
	L"Projected Daily Total:",
	L"Volunteer Pool:",
	L"Resources Available:",
	L"Guns:",
	L"Armour:",
	L"Misc:",
	L"Training Cost:",
	L"Upkeep Cost Per Soldier Per Day:",
	L"Training Speed Bonus:",
	L"Combat Bonuses:",
	L"Physical Stats Bonus:",
	L"Marksmanship Bonus:",
	L"Upgrade Stats ($%d)",
	L"Upgrading militia stats will cost $%d. Confirm expenditure?",
	L"Region:",
	L"Next",
	L"Previous",
	L"Administration Team:",
	L"None",
	L"Active",
	L"Inactive",
	L"Loyalty:",
	L"Maximum Loyalty:",
	L"Deploy Administration Team (%d supplies)",
	L"Reactivate Administration Team (%d supplies)",
	L"It is currently not safe to deploy an administration team to this region. You must establish a foothold by controlling at least one town sector first.",
	L"Omerta is the seat of the War Office and needs no regional policies.",	// VR
	L"Administration teams can be deployed to other regions once you capture at least one town sector. Once active, they will be able to expand your influence and power in the region. However, they will need supplies to operate and enact policies.",
	L"Be mindful of where you choose to direct supplies. Enacting regional policies will increase supply costs for other policies in the same region and nationally (to a lesser extent).",
	L"Administrative Actions:",
	L"Establish %s",
	L"Improve %s",
	L"Current Tier: %d",
	L"Taking any administrative action in this region will cost %d supplies.",
	L"Dead drop intel gain: %d",
	L"Smuggler supply gain: %d",
	L"A small group of militia from a nearby safehouse have joined the battle!",
	L"[ARULCO WAR OFFICE ONLINE] You have taken up the search for Miguel and won ground outside Omerta. That is more than anyone has done for the government since the camp fell, and the War Office has decided to work with you. Its command system is now available through your laptop.",	// VR
	L"It is currently not safe to reactivate the administration team here. Recapture a town sector first.",
	L"Raid on mines and oil rigs successful. Seized $%d.",	// VR
	L"Insufficient Intel to create turncoats!",
	L"Change Admin Action",
	L"Cancel",
	L"Confirm",
	L"<",
	L">",
	L"Changing this Admin Action will cost $%d and reset its tier. Confirm expenditure?",
	L"Insufficient supplies! Admin Actions have been DISABLED.",
	L"New missions will be available every %d hours.",
	L"New missions are available from the Arulco War Office.",	// VR
	L"Mission preparations in progress.",
	L"Mission duration: %d days",
	L"Chance of success: %d%s",
	L"[REDACTED]",
	L"Name: %s",
	L"Location: %s",
	L"Assignment: %s",
	L"Contract: %d days",
	L"Contract: %d hours",
	L"Contract: ---",
	L"Agent bonus:",
	L"Chance of success +%d%s (%s)",
	L"Deployment range +%d (%s)",
	L"ASD Income -%2.0f%s (%s)",
	L"Steal fuel; send to %s (%s)",
	L"Destroy reserve units (%s)",
	L"Time +%2.0f%s (%s)",
	L"Vision -%2.0f%s (%s)",
	L"Gear quality -%d (%s)",
	L"Overall stats -%d (%s)",
	L"Max trainers: %d (%s)",
	L"Payout +%2.0f%s (%s)",
	L"Payout limit increased to $%d (%s)",
	L"Bonus for officers (%s)",
	L"Bonus for vehicles (%s)",
	L"Duration +%d hours (%s)",
	L"Agent not in town",
	L"Town loyalty too low",
	L"Agent unavailable",
	L"Agent contract expiring",
	L"Can't use government agent",	// VR
	L"Battle in progress",
	L"Prepare Mission (%d supplies)",
	L"View active mission effects",
	L"View available mission list",
	L"You are able to prepare one of the two missions presented. Once an agent is dispatched, they will be unavailable for approximately %d hours before becoming available again. A popup will notify you when preparations are complete. If preparations succeed, the mission's effects become active.",
	L"A government agent can be sent to prepare a mission, but your mercenaries will be far more effective. Their experience level and skills can provide additional bonuses to missions.",	// VR
	L"The cost of preparing a mission increases based on the number other missions either active or being prepared.",
	L"New missions will be available on Day %d at 00:00.",
	L"Active missions:",
	L"%s - Preparing - Ready on Day %d, %02d:%02d",
	L"%s - Active - Expires on Day %d, %02d:%02d",
	L"[%s (%d supplies)]",
	L"%s Send a government agent to prepare this mission?",	// VR
	L"%s Send %s to prepare this mission? He will return in approximately %d hours.",
	L"%s Send %s to prepare this mission? She will return in approximately %d hours.",
	L"Mission \"%s\" is now in effect.",
	L"Preparations for mission \"%s\" failed.",
	L"Mission \"%s\" has expired and is no longer in effect.",
};

static STR16 gOfficeHelpText[] =	// szRebelCommandHelpText
{
	L"|S|u|p|p|l|i|e|s\n \nFood, water, medical supplies, weapons, and anything else that\nthe government needs to fight this war. The War Office obtains\nsupplies automatically.",	// VR
	L"|I|n|c|o|m|i|n|g |S|u|p|p|l|i|e|s\n \nEach day, the War Office will gather supplies on its own. As you\ntake over more towns, the amount of supplies it will be\nable to find per day will increase.\n \n+%d (Base income)",	// VR
	L"|C|u|r|r|e|n|t |D|i|r|e|c|t|i|v|e\n \nYou can choose what the War Office puts first in its strategic\nobjectives. New directives will become available as you make\nprogress.",	// VR
	L"|A|d|m|i|n|i|s|t|r|a|t|i|o|n |T|e|a|m\n \nOnce deployed, an admin team restores the government's authority\nand handles the day-to-day affairs of the region. This includes\nsupporting locals, informing the public, establishing regional\npolicies, and more.",	// VR
	L"|L|o|y|a|l|t|y\n \nThe effectiveness of many Administrative Actions depends on\nthe region's loyalty to your cause. It is in your best interest\nto raise loyalty as high as possible.",
	L"|M|a|x|i|m|u|m |L|o|y|a|l|t|y\n \nYou will need to convince the locals to fully trust you. This\ncan be done by creating a supply line to them, showing that\nyou intend to improve their quality of life.",
	L"This Admin Action applies its bonus to town sectors only.",
	L"This Admin Action applies its bonus to town sectors, and\nsectors immediately adjacent to them.",
	L"This Admin Action applies its bonus to town sectors, one\nsector away at Tier 1, and up to two sectors away at Tier 2.",
	L"This Admin Action applies its bonus to town sectors, up to\ntwo sectors away at Tier 1, and up to three sectors away at Tier 2.",
};

static STR16 gOfficePoliciesText[] =	// szRebelCommandAdminActionsText
{
	L"Supply Line",
	L"Distribute much-needed supplies amongst the local population. Increases maximum regional loyalty.",
	L"Radio Arulco",	// VR
	L"Put the government's public radio back on the air in the region. The town gains loyalty daily.",	// VR
	L"Safehouses",
	L"Set up militia safehouses in the countryside, far from prying eyes. Bonus militia may join you in combat when operating in this region.",	// VR
	L"Supply Disruption",
	L"Government agents go after the enemy's supplies in the area. Enemies fighting in this region are weaker.",	// VR
	L"Scout Patrols",
	L"Start regular scout patrols to monitor hostile activity in the area. Enemy groups will be spotted further from town.",
	L"Dead Drops",
	L"Set up dead drops for our scouts and informers to deliver their intel. Provides daily intel.",	// VR
	L"Smugglers",
	L"Look the other way while smugglers bring in supplies for the War Office. Provides an unreliable daily supply boost.",	// VR
	L"Militia Warehouses",
	L"Construct depots in remote areas and stockpile weapons there for the militia. Provides daily militia resources.",	// VR
	L"Regional Taxes",
	L"Collect the taxes the government is owed. Increases daily income, but regional loyalty falls daily.",	// VR
	L"Civilian Aid",
	L"Assign government staff to assist and support civilians in the area. Increases daily volunteer pool growth.",	// VR
	L"Merc Support",
	L"Set up facilities to directly support your mercs assigned in the town. Increases the effectiveness of merc assignments (doctoring, repairing, militia training, etc).",
	L"Mining Policy",
	L"Import better equipment and work with the town's miners and drillers on better shift schedules. Increases the income of the town's mine or oil rig.",	// VR
	L"Pathfinders",
	L"The locals guide your teams through shortcuts in the area. Reduces on-foot travel time in the region.",
	L"Harriers",
	L"Small militia parties harass nearby enemy groups, significantly increasing their travel time in the region.",	// VR
	L"Fortifications",
	L"Set up killzones and defensive positions. Friendly forces are more effective when fighting in this town. Autoresolve only.",
};

static STR16 gOfficeDirectivesText[] =	// szRebelCommandDirectivesText
{
	L"Gather Supplies",
	L"Gain an additional %.0f supplies per day.",
	L"Increase daily supply income by amassing supplies from\nloyal locals, and seeking aid from international aid groups.",	// VR
	L"Improving this directive will increase the amount of supplies that the War Office can gather daily.",	// VR
	L"Support Militia",
	L"Reduce militia daily upkeep costs. Militia daily upkeep cost modifier: %.2f.",
	L"The War Office takes over the logistics of the militia\nyou've trained, reducing the strain on your wallet.",	// VR
	L"Improving this directive will reduce the daily upkeep costs of your militia.",
	L"Train Militia",
	L"Reduce militia training costs and increase militia training speed. Militia training cost modifier: %.2f. Militia training speed modifier: %.2f.",
	L"Government instructors will assist when you are training militia,\nincreasing the efficiency at which you can train them.",	// VR
	L"Improving this directive will further reduce training cost and increase training speed.",
	L"Information Campaign",	// VR
	L"Town loyalty rises faster. Loyalty gain modifier: %.2f.",
	L"The War Office makes sure that news of your victories reaches\nthe locals, with a little embellishment.",	// VR
	L"Improving this directive will increase how quickly town loyalty rises.",
	L"Deploy Elites",
	L"%.0f elite militia appear in Omerta each day.",
	L"The government releases a small number of its highly-trained forces to your command.",	// VR
	L"Improving this directive will increase the number of militia that appear each day.",
	L"High Value Target Strikes",
	L"Enemy groups are less likely to have specialised soldiers.",
	L"Surgical strikes will be conducted against enemy groups. Officers,\nmedics, radio operators, and other specialists are targetted.",
	L"Improving this directive will make strikes more successful and effective.",
	L"Spotter Teams",
	L"When in combat, approximate enemy locations are revealed in the overhead map (press INSERT button in tactical).",
	L"A small team will be attached to each of your squads, providing\napproximate locations of enemies when in combat.",
	L"Improving this directive will make the locations of unspotted enemies more precise.",
	L"Raid Mines",
	L"Steal some income from mines and oil rigs not under your control. This directive becomes less useful as you claim them.",	// VR
	L"Conduct smash-and-grab raids on mines and oil rigs in enemy\nhands. While not always successful, the raids that do succeed\nshould provide a small income bump.",	// VR
	L"Improving this directive will increase the maximum value of stolen income.",
	L"Create Turncoats",
	L"Create %.0f turncoats in a random enemy group per day. Consumes %.1f Intel per day.",
	L"Convince enemy soldiers to betray their army and work for you\nthrough a combination of bribery, threats, and blackmail.",
	L"Improving this directive will increase the number of soldiers turned daily.",
	L"Conscription",	// VR
	L"Gain %.0f volunteers each day. All towns lose some loyalty each day.",
	L"Call up civilians for the militia. The general population\nprobably won't be too happy about it, though. Effectiveness\nincreases as you capture more towns.",	// VR
	L"Improving this directive will increase the number of volunteers gained per day.",
};

static STR16 gOfficeMissionsText[] =	// szRebelCommandAgentMissionsText
{
	L"Deep Deployment",
	L"Coordinate efforts to find ways to sneak up on the enemy, but be careful: it's equally possible to put yourself in a disadvantaged deployment area. When attacking enemy forces, the deployment area is much larger.",
	L"Disrupt ASD",
	L"Wreak havoc on the day-to-day operations of the Arulco Special Division. Temporarily prevent the ASD from deploying additional mechanised units, and drastically reduce their daily income.",
	L"Forge Transport Orders",
	L"Create a bogus supply request. An enemy transport group will be ordered to rendezvous at this agent's location.",
	L"Strategic Intel",
	L"Intercept plans and discover where enemies intend to strike. When viewing teams on the strategic map, sectors prioritised by the enemy will be marked in red.",
	L"Improve Local Shops",
	L"Set up ways for merchants across the country to acquire better goods more easily. Shopkeepers will have better than usual inventories.",
	L"Slow Strategic Decisions",
	L"Sow confusion and misdirection at the highest levels of enemy command. The enemy takes longer to make decisions at a strategic level.",
	L"Lower Readiness",
	L"Trick enemy soldiers into letting their guard down. Enemy soldiers have reduced vision range until they are alerted to your mercs' presence.",
	L"Sabotage Equipment",
	L"Disrupt enemy supply chains and prevent the enemy from maintaining their gear properly. Enemy soldiers use equipment that is worse than normal.",
	L"Sabotage Vehicles",
	L"Sabotage vehicle maintenance hubs to reduce their combat effectiveness and readiness. Enemy vehicles encountered have reduced stats.",
	L"Send Supplies",
	L"Temporarily increase direct support to this town. Town loyalty passively increases for the duration of the mission.",
	L"Soldier Bounties (Kingpin)",
	L"Get a payout for enemy kills. Negotiate with Kingpin, who feels he can use your presence here to indirectly weaken the Queen's power. Bounties are deposited into your account at midnight and are limited to $%d per day.",
	L"Train Militia Anywhere",
	L"Create training areas in the wilderness that can be quickly set up and torn down. Militia can be trained in uncontested sectors outside of town.",
};

// as many texts as 1.13's enums have; the first two enums are in Strategic/Rebel Command.cpp, which checks them too
#define VR_TEXTS( table ) ( sizeof( table ) / sizeof( table[ 0 ] ) )
static_assert( VR_TEXTS( gOfficeText ) == VR_WAR_OFFICE_TEXTS, "a text of the War Office is missing" );
static_assert( VR_TEXTS( gOfficeHelpText ) == VR_WAR_OFFICE_HELP_TEXTS, "a help text of the War Office is missing" );
static_assert( VR_TEXTS( gOfficePoliciesText ) == RebelCommand::RCAA_NUM_ACTIONS * 2, "a policy of the War Office has no text" );
static_assert( VR_TEXTS( gOfficeDirectivesText ) == RebelCommand::RCD_NUM_DIRECTIVES * 4, "a directive of the War Office has no text" );
static_assert( VR_TEXTS( gOfficeMissionsText ) == RebelCommand::RCAM_NUM_MISSIONS * 2, "a mission of the War Office has no text" );

static STR16 gOfficeName = L"Arulco War Office";

void VRCommandOfficeTexts( void )
{
	szRebelCommandText = gOfficeText;
	szRebelCommandHelpText = gOfficeHelpText;
	szRebelCommandAdminActionsText = gOfficePoliciesText;
	szRebelCommandDirectivesText = gOfficeDirectivesText;
	szRebelCommandAgentMissionsText = gOfficeMissionsText;

	// the single lines about it in 1.13's other tables
	pBookMarkStrings[ REBELCOMMAND_BOOKMARK ] = L"War Office";
	pWebPagesTitles[ LAPTOP_MODE_REBEL_COMMAND - LAPTOP_MODE_WWW - 1 ] = gOfficeName;
	gzLaptopHelpText[ BOOKMARK_TEXT_ARULCO_REBEL_COMMAND ] = gOfficeName;
	pTransactionText[ REBEL_COMMAND ] = L"Funds transferred from War Office";
	pTransactionText[ REBEL_COMMAND_SPENDING ] = L"Funds transferred to War Office";
	z113FeaturesToggleText[ FF_REBEL_COMMAND ] = gOfficeName;
	z113FeaturesHelpText[ FF_REBEL_COMMAND ] = L"|W|a|r |O|f|f|i|c|e\nOverrides [Rebel Command Settings] REBEL_COMMAND_ENABLED\n \nRun the government's war effort at the strategic level, and upgrade captured towns.\n \nFor tweakable values, see RebelCommand_Settings.ini.";
	z113FeaturesPanelText[ FF_REBEL_COMMAND ] = L"Once you have taken up the search for Miguel and won a first town sector outside Omerta, the government grants you access to its command website, the Arulco War Office. You can set the country-wide directive there, and capturing towns allows you to enact policies in that region that provide powerful bonuses. This comes at a price - town loyalty will rise slower, so you will need to work harder to have the locals trust you.";
}
