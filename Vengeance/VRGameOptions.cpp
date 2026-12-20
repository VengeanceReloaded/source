#include "VRGameOptions.h"
#include "VRText.h"
#include "VRTraits.h"
#include "VRExtendedPanels.h"
#include "VRConvoys.h"
#include "BufferMan.h"
#include "GameSettings.h"
#include "email.h"
#include "message.h"
#include "Font Control.h"
#include "Bullets.h"
#include "Game Clock.h"
#include "structure.h"
#include <string.h>
#include "INIReader.h"
#include "Soldier Profile.h"
#include "Text.h"

VR_GAME_OPTIONS gVRGameOptions;

static_assert( sizeof( VR_GAME_OPTIONS ) == 32, "the saved block of V:R game options changed size; that needs a V:R save version" );

void VRResetGameOptions( void )
{
	memset( &gVRGameOptions, 0, sizeof( gVRGameOptions ) );
}

BOOLEAN VRSaveGameOptions( HWFILE hFile )
{
	UINT32 uiNumBytesWritten = 0;

	if ( !FileWrite( hFile, &gVRGameOptions, sizeof( gVRGameOptions ), &uiNumBytesWritten ) )
		return( FALSE );

	return( uiNumBytesWritten == sizeof( gVRGameOptions ) );
}

BOOLEAN VRLoadGameOptions( CHAR8** ppBuffer )
{
	return( LoadDataFromBuffer( &gVRGameOptions, *ppBuffer, sizeof( gVRGameOptions ), "V:R game options" ) );
}

INT32 VRStartingCash( INT32 iStartingCashOfDifficulty )
{
	if ( gVRGameOptions.fDieHardMode )
		return( gGameExternalOptions.iIMPProfileCost );

	return( iStartingCashOfDifficulty );
}

BOOLEAN VRBookmarkAIMAtStart( void )
{
	return( !gVRGameOptions.fDieHardMode );
}

BOOLEAN VRBlocksEmail( INT32 iMessageOffset )
{
	return( gVRGameOptions.fDieHardMode && iMessageOffset == MERC_INTRO );
}

void VRDisplayGameSettings( void )
{
	if ( gVRGameOptions.fDieHardMode )
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, L"%s", VRText( VR_TEXT_DIE_HARD_TITLE ) );

	if ( gVRGameOptions.ubMaxIMPCharacters != 0 )
		ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, L"%s: %d", gzGIOScreenText[ GIO_IMP_NUMBER_TITLE_TEXT ], (INT32)gVRGameOptions.ubMaxIMPCharacters );

	ScreenMsg( FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, L"%s: %s", VRText( VR_TEXT_IMP_PRICE_TITLE ),
		VRText( gVRGameOptions.fIncrementalIMPPrice ? VR_TEXT_IMP_PRICE_INCREMENTAL : VR_TEXT_IMP_PRICE_CONSTANT ) );
}

BOOLEAN VRBattlePanelHidesUninvolved( void )
{
	return( gVRExternalOptions.fDisableUninvolvedSectionInBattlePanel );
}

BOOLEAN VRLightVegetationLetsThrough( UINT16 usBulletFlags, UINT8 ubArmour, BOOLEAN fHEAmmo )
{
	if ( ubArmour != MATERIAL_LIGHT_VEGETATION )
		return( FALSE );

	if ( fHEAmmo )
		return( !gVRExternalOptions.fLightVegetationStopsHEAmmo );

	// white smoke, which old V:R did not have, is stopped as in 1.13
	if ( usBulletFlags & BULLET_FLAG_WHITESMOKE )
		return( FALSE );

	if ( usBulletFlags & BULLET_FLAG_KNIFE )
		return( !gVRExternalOptions.fLightVegetationStopsKnives );
	if ( usBulletFlags & BULLET_FLAG_MISSILE )
		return( !gVRExternalOptions.fLightVegetationStopsMissiles );
	if ( usBulletFlags & BULLET_FLAG_TANK_CANNON )
		return( !gVRExternalOptions.fLightVegetationStopsTankCannon );
	if ( usBulletFlags & BULLET_FLAG_FLAME )
		return( !gVRExternalOptions.fLightVegetationStopsFlames );

	return( FALSE );
}

BOOLEAN VRColdNight( BOOLEAN fDesert )
{
	if ( !( fDesert ? gVRExternalOptions.fHeatIntolerantColdDesertNights : gVRExternalOptions.fHeatIntolerantColdTropicalNights ) )
		return( FALSE );

	return( NightTime() );
}

BOOLEAN VRIncrementalIMPPrice( void )
{
	return( gVRGameOptions.fIncrementalIMPPrice != FALSE );
}

INT32 VRFreeIMPSlots( INT32 iEmptySlots, INT32 iFilledSlots )
{
	if ( gVRGameOptions.ubMaxIMPCharacters == 0 )
		return( iEmptySlots );

	// a filled slot is any that 1.13 does not count as free: a dead character still holds his
	const INT32 iLeft = (INT32)gVRGameOptions.ubMaxIMPCharacters - iFilledSlots;
	if ( iLeft <= 0 )
		return( 0 );

	return( ( iLeft < iEmptySlots ) ? iLeft : iEmptySlots );
}

INT32 VRCountIMPSlots( void )
{
	// gMercProfiles gets its types only when a game starts or is loaded; the start screen comes before that
	INT32 iCount = 0;
	for ( INT32 i = 0; i < NUM_PROFILES; ++i )
	{
		if ( tempProfiles[ i ].Type == PROFILETYPE_IMP )
			++iCount;
	}
	return( iCount );
}

VR_EXTERNAL_OPTIONS gVRExternalOptions = { 0 };

void VRLoadExternalOptions( void )
{
	CIniReader iniReader( "Ja2_Options.ini" );

	gVRExternalOptions.ubWeeklyLeaksCheckHour = (UINT8)iniReader.ReadInteger( "Strategic Progress Settings", "WEEKLY_LEAKS_CHECK_HOUR", 0, 0, 23 );
	gVRExternalOptions.ubWeeklyLeaksFrequency = (UINT8)iniReader.ReadInteger( "Strategic Progress Settings", "WEEKLY_LEAKS_FREQUENCY", 3, 0, 100 );
	gVRExternalOptions.ubWeeklyLeaksMaximumProgress = (UINT8)iniReader.ReadInteger( "Strategic Progress Settings", "WEEKLY_LEAKS_MAXIMUM_PROGRESS", 85, 0, 100 );
	gVRExternalOptions.ubMineNoForemanPenalty = (UINT8)iniReader.ReadInteger( "Financial Settings", "MINE_NO_FOREMAN_PENALTY", 50, 0, 100 );
	gVRExternalOptions.fSandbagFillingNeedsShovel = iniReader.ReadBoolean( "Tactical Fortification Settings", "SANDBAG_FILLING_NEEDS_SHOVEL", TRUE );
	gVRExternalOptions.fASDBuysJeepsBesideTanks = iniReader.ReadBoolean( "Strategic Additional Enemy AI Settings", "ASD_BUYS_JEEPS_BESIDE_TANKS", TRUE );

	// missing in action (VRMissing.h); old V:R's keys and defaults, except that being lost for ever is off (old default 5;
	// Andrzej, 13 December 2026: "Yes, let's turn off lost for ever and deaths.")
	gVRExternalOptions.fMercsGetMIAOnAssignment = iniReader.ReadBoolean( "Recruitment Settings", "MERCS_CAN_GET_MIA_ON_ASSIGNMENT", TRUE );
	gVRExternalOptions.usBaseChanceMercGetsMIAOnAssignment = (UINT16)iniReader.ReadInteger( "Recruitment Settings", "BASE_CHANCE_MERC_GETS_MIA_ON_ASSIGNMENT", 10, 0, 1000 );
	gVRExternalOptions.ubChanceMIAIsAlive = (UINT8)iniReader.ReadInteger( "Recruitment Settings", "CHANCE_MIA_IS_ALIVE", 70, 0, 100 );
	gVRExternalOptions.ubChanceAliveMIAIsFoundPerDay = (UINT8)iniReader.ReadInteger( "Recruitment Settings", "CHANCE_ALIVE_MIA_IS_FOUND_PER_DAY", 10, 0, 100 );
	gVRExternalOptions.ubChanceAliveMIADiesPerDay = (UINT8)iniReader.ReadInteger( "Recruitment Settings", "CHANCE_ALIVE_MIA_DIES_PER_DAY", 10, 0, 100 );
	gVRExternalOptions.ubChanceAliveMIAIsMIAForeverPerDay = (UINT8)iniReader.ReadInteger( "Recruitment Settings", "CHANCE_ALIVE_MIA_IS_MIA_FOREVER_PER_DAY", 0, 0, 100 );
	gVRExternalOptions.ubChanceDeadMIAIsFoundPerDay = (UINT8)iniReader.ReadInteger( "Recruitment Settings", "CHANCE_DEAD_MIA_IS_FOUND_PER_DAY", 10, 0, 100 );
	gVRExternalOptions.ubChanceDeadMIAIsMIAForeverPerDay = (UINT8)iniReader.ReadInteger( "Recruitment Settings", "CHANCE_DEAD_MIA_IS_MIA_FOREVER_PER_DAY", 10, 0, 100 );
	gVRExternalOptions.fRandomizedDeathAndMIAEmails = iniReader.ReadBoolean( "Recruitment Settings", "RANDOMIZED_DEATH_AND_MIA_EMAILS", TRUE );

	// old V:R's settings, with V:R's values as defaults (completeness check L26, L44, L45)
	gVRExternalOptions.fDisableUninvolvedSectionInBattlePanel = iniReader.ReadBoolean( "Strategic Interface Settings", "DISABLE_UNINVOLVED_SECTION_IN_BATTLE_PANEL", TRUE );
	gVRExternalOptions.fLightVegetationStopsMissiles = iniReader.ReadBoolean( "Tactical Gameplay Settings", "LIGHT_VEGETATION_STOPS_MISSILES", FALSE );
	gVRExternalOptions.fLightVegetationStopsTankCannon = iniReader.ReadBoolean( "Tactical Gameplay Settings", "LIGHT_VEGETATION_STOPS_TANK_CANNON", FALSE );
	gVRExternalOptions.fLightVegetationStopsKnives = iniReader.ReadBoolean( "Tactical Gameplay Settings", "LIGHT_VEGETATION_STOPS_KNIVES", TRUE );
	gVRExternalOptions.fLightVegetationStopsFlames = iniReader.ReadBoolean( "Tactical Gameplay Settings", "LIGHT_VEGETATION_STOPS_FLAMES", TRUE );
	gVRExternalOptions.fLightVegetationStopsHEAmmo = iniReader.ReadBoolean( "Tactical Gameplay Settings", "LIGHT_VEGETATION_STOPS_HE_AMMO", FALSE );
	gVRExternalOptions.fHeatIntolerantColdDesertNights = iniReader.ReadBoolean( "Strategic Gameplay Settings", "HEAT_INTOLERANT_COLD_DESERT_NIGHTS", TRUE );
	gVRExternalOptions.fHeatIntolerantColdTropicalNights = iniReader.ReadBoolean( "Strategic Gameplay Settings", "HEAT_INTOLERANT_COLD_TROPICAL_NIGHTS", FALSE );
	// old V:R's key, V:R's value as default (Andrzej, 20 December 2026: "All as recommended", gun pictures brought back)
	gVRExternalOptions.fExtendedItemImages = iniReader.ReadBoolean( "Extended Options", "EXTENDED_ITEM_IMAGES", TRUE );

	// the enemy's supply convoys: their bases (VRConvoys.h)
	VRLoadConvoyBases();

	// the sections of V:R's traits in Skills_Settings.ini
	VRLoadSkillSettings();

	// Extended_Panels.INI
	VRLoadExtendedPanels();
}
