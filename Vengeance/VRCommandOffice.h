#ifndef VR_COMMAND_OFFICE_H
#define VR_COMMAND_OFFICE_H

// The Arulco War Office: 1.13's "Arulco Rebel Command" (Strategic/Rebel Command.cpp), a site on the laptop from which
// the player sets the war effort's directive, the policies of the towns he holds, and sends agents on missions. On by
// default in V:R, off in 1.13 (REBEL_COMMAND_ENABLED in Ja2_Options.INI; Andrzej, 19 December 2026).
//
// In V:R the player serves Arulco's lawful government, so the office is the government's and every text says so. The
// mechanics and numbers are 1.13's (RebelCommand_Settings.ini). What is V:R's own, with hooks marked "// VR:":
//
//   When it opens. 1.13 opens it with the end of the food delivery: Miguel gives the job, a priest in Drassen, outside
//   Omerta, carries it out. V:R has that quest's number but not the delivery: it is the search for Miguel, given by
//   Agatha and over only when he is found in Malino, deep in the south. So V:R asks for what 1.13's player had done by
//   then: Agatha's job is taken, and a first town sector outside Omerta is the player's. Finding Miguel by himself
//   does too. Looked at once an hour; once open it stays open (fact 637), whatever is lost later.
//
//   Its texts (below), and that a town nobody has discovered yet (Palacio Island) is not among the regions.
//
// Every text and the reasons: docs/war-office.md.

#include "types.h"

// The office is open: the bookmark is on the laptop and its messages are written. Says nothing about the feature being
// switched on.
BOOLEAN VRCommandOfficeOpen( void );

// The player has done what the office asks for (see above); looks at the game, changes nothing.
BOOLEAN VRCommandOfficeEarned( void );

// Once an hour: opens the office and tells the player.
void VRCommandOfficeHourly( void );

// The town can be shown among the regions: it is discovered.
BOOLEAN VRCommandOfficeShowsTown( INT16 sTown );

// The office's rules hold every town's loyalty under a limit from the first day, long before the office opens. The map's
// box of a town says the limit (0: there is none to speak of), and the message log says when a town has reached it.
UINT8 VRLoyaltyLimit( INT16 sTown );
void VRLoyaltyChanged( INT16 sTown, UINT8 ubBefore );

// After the language is chosen: puts V:R's texts in place of 1.13's. A language without a translation gets English, as
// in VRText.h.
void VRCommandOfficeTexts( void );

// how many texts the pages and their help have: 1.13's enums RebelCommandText and RebelCommandHelpText
#define VR_WAR_OFFICE_TEXTS			119
#define VR_WAR_OFFICE_HELP_TEXTS	10

#endif
