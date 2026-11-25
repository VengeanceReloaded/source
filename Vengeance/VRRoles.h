#ifndef VR_ROLES_H
#define VR_ROLES_H

// Roles that V:R's characters used to borrow from 1.13 characters: the C++ part.
//
// In the old V:R executable a character often worked because he sat in the slot of a
// 1.13 character whose behaviour is tied to that slot: TNT was a travelling dealer
// because he sat in Devin's slot. V:R's characters have numbers of their own now
// (VRProfiles.h), and what 1.13 does for the old slots belongs to 1.13's characters
// again. So each such behaviour is rebuilt for V:R's character as a copy of 1.13's,
// working on V:R's profile and, where it keeps state, on facts, quests and actions of
// V:R's own (VRStoryNumbers.h, from 610, 140 and 820). A copy and not a shared
// routine, so that V:R can change a character later without touching 1.13's.
//
// 1.13 keeps part of this behaviour in its story scripts (Scripts\*.lua) and part in
// C++. The copy follows that split: what 1.13 has in a script is in V:R's copy of
// that script, in V:R's data; what 1.13 has in C++ is here.
//
//   Travelling dealer (TNT; 1.13: Devin). In the scripts: he turns up in a different
//     town sector every morning until the player first talks to him. Here: when
//     hired he is taken for a civilian by the enemy and walks out if he comes to
//     hate a team mate, as 1.13's hired locals; the history line when he is met.
//
//   Wanderer with a vehicle (Cobra and the Jeep; 1.13: Hamous and the ice cream
//     truck). In the scripts: the two move to another sector together every
//     morning. Here: mercs may only get into the Jeep once his script has said so
//     (fact 612).
//
//   Dealer who depends on his neighbours (Hank; 1.13: Keith and the Hicks family).
//     He tells the player about his neighbours (quest 140) and starts a countdown
//     of six mornings (action 821); if they are still alive then, he is out of
//     business (fact 611) and closes his shop when approached. Winning a fight in
//     their sector with both of them dead settles it (fact 610): he is back in
//     business and buys guns from then on. He also closes the shop while his town's
//     loyalty is low. V:R's neighbours are Babyface and Dick in F10. In the scripts:
//     the loyalty his town gains when he hears of it.
//
// Also here, because 1.13 names them by slot in two lists: which of V:R's
// characters are taken for civilians or soldiers by the enemy when hired, and which
// walk out over a hated team mate. Fish, Gordon and Ilya are on those lists as well.

#include "types.h"

// Early every morning, before 1.13's script runs (HandleEarlyMorningEvents,
// Strategic/Strategic Event Handler.cpp).
void VRRolesEarlyMorning( void );

// An NPC action code 1.13 does not know. TRUE if it belongs to one of these roles.
BOOLEAN VRRolesDoAction( ProfileID ubTargetNPC, UINT16 usActionCode );

// The player has won a fight in this sector (HandleVictoryInNPCSector, TacticalAI/NPC.cpp).
void VRRolesVictoryInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ );

// HandleShopKeepHasBeenShutDown (TacticalAI/NPC.cpp): the player wants to trade with
// this character. TRUE if he has closed his shop and has said so.
BOOLEAN VRRolesShopKeepHasBeenShutDown( ProfileID ubCharNum );

// CalcValueOfItemToDealer (Tactical/Arms Dealer Init.cpp).
// TRUE if the shop is run by one of V:R's characters; 1.13's rule for the 1.13
// character who had the shop then does not apply.
BOOLEAN VRRunsDealer( UINT8 ubArmsDealer );
// TRUE if the V:R character who runs the shop will not buy this item now.
BOOLEAN VRDealerWontBuy( UINT8 ubArmsDealer, UINT16 usItemIndex );

// OKUseVehicle (Tactical/Vehicles.cpp): FALSE if this is a vehicle of V:R's that
// mercs may not get into yet.
BOOLEAN VRMayUseVehicle( ProfileID ubVehicleProfile );

// RecruitRPC (Tactical/Soldier Profile.cpp), new trait system: people hired in the
// country are known to the enemy as civilians, or as soldiers.
BOOLEAN VRRecruitIsCovertCivilian( ProfileID profile );
BOOLEAN VRRecruitIsCovertSoldier( ProfileID profile );

// Strategic/Strategic Merc Handler.cpp: a hired local who leaves the team when he
// has learned to hate a team mate, as hired mercs do.
BOOLEAN VRRecruitQuitsOverHate( ProfileID profile );

#endif
