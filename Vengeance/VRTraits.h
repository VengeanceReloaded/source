#ifndef VR_TRAITS_H
#define VR_TRAITS_H

// Vengeance: Reloaded skill traits: Driver (minor) and Pilot (major, two levels:
// "flyboy" and "ace"). Their numbers are DRIVER_NT and PILOT_NT in
// Tactical/soldier profile type.h, their names are in gzMercSkillTextNew of every
// language file (i18n/).
//
// Here: what kind of trait each is, their settings, and their help texts. What a
// driver does is in VRDriving.h; what a pilot does comes with the helicopter.

#include "types.h"

// The sections [Driver] and [Pilot] of Skills_Settings.ini.
struct VR_SKILL_VALUES
{
	// Driver
	UINT8	ubDRGroupTimeSpentForTravellingVehicle;	// GROUP_TIME_SPENT_FOR_TRAVELLING_IN_VEHICLE_REDUCTION: per cent less
													// travel time with a driver at the wheel
	UINT8	ubDRFuelSavedWhileTravellingVehicle;	// FUEL_SAVED_WHILE_TRAVELLING_IN_VEHICLE: sixths of the fuel saved per driver
	UINT8	ubDRMaxBonusesToTravelSpeed;			// MAX_STACKABLE_LESS_TRAVEL_TIME_BONUSES: how many drivers count for speed
	UINT8	ubDRMaxSavedFuel;						// MAX_STACKABLE_FUEL_SAVED: how many drivers count for fuel
	UINT8	ubDRStackableDriverAndRanger;			// STACKABLE_DRIVER_AND_RANGER: how a driver's and a survivalist's
													// reductions combine: 0 the better one, 1 added, 2 multiplied

	// Pilot
	UINT8	ubPILFlyboyAvoidSAMChance;				// FLYBOY_CHANCE_TO_AVOID_SAM_ATTACK
	UINT8	ubPILAceAvoidSAMChance;					// ACE_CHANCE_TO_AVOID_SAM_ATTACK
	UINT8	ubPILFlyboyAccidentChance;				// FLYBOY_ACCIDENT_CHANCE
	UINT8	ubPILAceAccidentChance;					// ACE_ACCIDENT_CHANCE
	UINT8	ubPILFlyboyNoticeEnemiesChance;			// FLYBOY_NOTICE_ENEMIES_CHANCE
	UINT8	ubPILAceNoticeEnemiesChance;			// ACE_NOTICE_ENEMIES_CHANCE
};
extern VR_SKILL_VALUES gVRSkillValues;

// Reads the two sections (with V:R's other settings, VRGameOptions.cpp).
void VRLoadSkillSettings( void );

// TRUE for V:R traits that are major traits. 1.13's own test (TwoStagedTrait and
// MajorTrait in Tactical/Soldier Control.cpp) goes by number ranges and cannot know.
BOOLEAN VRIsMajorTrait( UINT8 ubSkillTraitNumber );

// AssignPersonnelSkillTraitHelpText (Laptop/personnel.cpp): writes the help text of
// one of V:R's traits into apStr.
void VRSkillTraitHelpText( UINT8 ubTraitNumber, BOOLEAN fExpertLevel, STR16 apStr );

#endif
