#include "VRTraits.h"
#include "VRText.h"
#include "soldier profile type.h"
#include "INIReader.h"
#include <wchar.h>

VR_SKILL_VALUES gVRSkillValues = { 0 };

void VRLoadSkillSettings( void )
{
	CIniReader iniReader( "Skills_Settings.ini" );

	gVRSkillValues.ubDRGroupTimeSpentForTravellingVehicle = (UINT8)iniReader.ReadInteger( "Driver", "GROUP_TIME_SPENT_FOR_TRAVELLING_IN_VEHICLE_REDUCTION", 30, 0, 100 );
	gVRSkillValues.ubDRFuelSavedWhileTravellingVehicle = (UINT8)iniReader.ReadInteger( "Driver", "FUEL_SAVED_WHILE_TRAVELLING_IN_VEHICLE", 2, 0, 6 );
	gVRSkillValues.ubDRMaxBonusesToTravelSpeed = (UINT8)iniReader.ReadInteger( "Driver", "MAX_STACKABLE_LESS_TRAVEL_TIME_BONUSES", 1, 0, 2 );
	gVRSkillValues.ubDRMaxSavedFuel = (UINT8)iniReader.ReadInteger( "Driver", "MAX_STACKABLE_FUEL_SAVED", 1, 0, 6 );
	gVRSkillValues.ubDRStackableDriverAndRanger = (UINT8)iniReader.ReadInteger( "Driver", "STACKABLE_DRIVER_AND_RANGER", 2, 0, 2 );

	gVRSkillValues.ubPILFlyboyAvoidSAMChance = (UINT8)iniReader.ReadInteger( "Pilot", "FLYBOY_CHANCE_TO_AVOID_SAM_ATTACK", 50, 0, 100 );
	gVRSkillValues.ubPILAceAvoidSAMChance = (UINT8)iniReader.ReadInteger( "Pilot", "ACE_CHANCE_TO_AVOID_SAM_ATTACK", 67, 0, 100 );
	gVRSkillValues.ubPILFlyboyAccidentChance = (UINT8)iniReader.ReadInteger( "Pilot", "FLYBOY_ACCIDENT_CHANCE", 10, 0, 100 );
	gVRSkillValues.ubPILAceAccidentChance = (UINT8)iniReader.ReadInteger( "Pilot", "ACE_ACCIDENT_CHANCE", 0, 0, 100 );
	gVRSkillValues.ubPILFlyboyNoticeEnemiesChance = (UINT8)iniReader.ReadInteger( "Pilot", "FLYBOY_NOTICE_ENEMIES_CHANCE", 40, 0, 100 );
	gVRSkillValues.ubPILAceNoticeEnemiesChance = (UINT8)iniReader.ReadInteger( "Pilot", "ACE_NOTICE_ENEMIES_CHANCE", 60, 0, 100 );
}

BOOLEAN VRIsMajorTrait( UINT8 ubSkillTraitNumber )
{
	return( ubSkillTraitNumber == PILOT_NT );
}

// One line of a help text that has a number in it: "+30% ...". Left out when the number is nothing.
static void AddLine( STR16 apStr, VRTextId id, INT32 iValue )
{
	CHAR16 atStr[ 300 ];

	if ( iValue == 0 )
		return;

	swprintf( atStr, 300, VRText( id ), iValue, L"%" );
	wcscat( apStr, atStr );
}

void VRSkillTraitHelpText( UINT8 ubTraitNumber, BOOLEAN fExpertLevel, STR16 apStr )
{
	apStr[0] = 0;

	if ( ubTraitNumber == DRIVER_NT )
	{
		AddLine( apStr, VR_TEXT_TRAIT_DRIVER_SPEED, gVRSkillValues.ubDRGroupTimeSpentForTravellingVehicle );
		AddLine( apStr, VR_TEXT_TRAIT_DRIVER_FUEL, gVRSkillValues.ubDRFuelSavedWhileTravellingVehicle * 100 / 6 );
	}
	else if ( ubTraitNumber == PILOT_NT )
	{
		wcscat( apStr, VRText( fExpertLevel ? VR_TEXT_TRAIT_PILOT_ACE : VR_TEXT_TRAIT_PILOT_FLYBOY ) );
		AddLine( apStr, VR_TEXT_TRAIT_PILOT_SAM, fExpertLevel ? gVRSkillValues.ubPILAceAvoidSAMChance : gVRSkillValues.ubPILFlyboyAvoidSAMChance );
		AddLine( apStr, VR_TEXT_TRAIT_PILOT_ACCIDENT, fExpertLevel ? gVRSkillValues.ubPILAceAccidentChance : gVRSkillValues.ubPILFlyboyAccidentChance );
		AddLine( apStr, VR_TEXT_TRAIT_PILOT_NOTICE, fExpertLevel ? gVRSkillValues.ubPILAceNoticeEnemiesChance : gVRSkillValues.ubPILFlyboyNoticeEnemiesChance );
	}
}
