#ifndef VR_COMMAND_OFFICE_H
#define VR_COMMAND_OFFICE_H

// The Arulco War Office: 1.13's Rebel Command as the lawful government's, on by default. Mechanics are
// 1.13's. It opens once Agatha's job (the search for Miguel) is taken and a town sector outside Omerta is
// held, or Miguel is found, and then stays open (fact 637).

#include "types.h"

// The bookmark is on the laptop. Does not check that the feature is switched on.
BOOLEAN VRCommandOfficeOpen( void );

// The conditions are met; changes nothing.
BOOLEAN VRCommandOfficeEarned( void );

// Opens the office and tells the player.
void VRCommandOfficeHourly( void );

// Only discovered towns are among the regions.
BOOLEAN VRCommandOfficeShowsTown( INT16 sTown );

// The office's rules cap every town's loyalty from the first day, before it opens. 0: no cap to speak of.
UINT8 VRLoyaltyLimit( INT16 sTown );
void VRLoyaltyChanged( INT16 sTown, UINT8 ubBefore );

// After the language is chosen: V:R's texts replace 1.13's; English where there is no translation.
void VRCommandOfficeTexts( void );

// size of 1.13's enums RebelCommandText and RebelCommandHelpText together
#define VR_WAR_OFFICE_TEXTS			119
#define VR_WAR_OFFICE_HELP_TEXTS	10

#endif
