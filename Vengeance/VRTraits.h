#ifndef VR_TRAITS_H
#define VR_TRAITS_H

// V:R's traits Driver (minor) and Pilot (major: "flyboy", "ace"): settings and help texts.
// Numbers DRIVER_NT and PILOT_NT; names in gzMercSkillTextNew. Driving: VRDriving.h.

#include "types.h"

// [Driver] and [Pilot] of Skills_Settings.ini.
struct VR_SKILL_VALUES
{
	// Driver
	UINT8	ubDRGroupTimeSpentForTravellingVehicle;	// GROUP_TIME_SPENT_FOR_TRAVELLING_IN_VEHICLE_REDUCTION, per cent
	UINT8	ubDRFuelSavedWhileTravellingVehicle;	// FUEL_SAVED_WHILE_TRAVELLING_IN_VEHICLE, sixths per driver
	UINT8	ubDRMaxBonusesToTravelSpeed;			// MAX_STACKABLE_LESS_TRAVEL_TIME_BONUSES, drivers
	UINT8	ubDRMaxSavedFuel;						// MAX_STACKABLE_FUEL_SAVED, drivers
	UINT8	ubDRStackableDriverAndRanger;			// STACKABLE_DRIVER_AND_RANGER: 0 the better one, 1 added, 2 multiplied

	// Pilot
	UINT8	ubPILFlyboyAvoidSAMChance;				// FLYBOY_CHANCE_TO_AVOID_SAM_ATTACK
	UINT8	ubPILAceAvoidSAMChance;					// ACE_CHANCE_TO_AVOID_SAM_ATTACK
	UINT8	ubPILFlyboyAccidentChance;				// FLYBOY_ACCIDENT_CHANCE
	UINT8	ubPILAceAccidentChance;					// ACE_ACCIDENT_CHANCE
	UINT8	ubPILFlyboyNoticeEnemiesChance;			// FLYBOY_NOTICE_ENEMIES_CHANCE
	UINT8	ubPILAceNoticeEnemiesChance;			// ACE_NOTICE_ENEMIES_CHANCE
};
extern VR_SKILL_VALUES gVRSkillValues;

void VRLoadSkillSettings( void );

// 1.13's TwoStagedTrait and MajorTrait go by number ranges and do not know V:R's.
BOOLEAN VRIsMajorTrait( UINT8 ubSkillTraitNumber );

// For AssignPersonnelSkillTraitHelpText (Laptop/personnel.cpp).
void VRSkillTraitHelpText( UINT8 ubTraitNumber, BOOLEAN fExpertLevel, STR16 apStr );

#endif
