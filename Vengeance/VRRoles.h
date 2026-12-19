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
//   Bribable door guard (Guard Calu; 1.13: Walter). Money handed to him adds up
//     in his profile's balance; his script answers by the sum (actions 830, 831):
//     below the bribe he wants more, at the bribe he opens the door and the history
//     gets a line (832, line 206). Robbed, he turns grumpy instead of hostile.
//
//   Sweatshop boss (Cockeye; 1.13: Doreen). Quest 142, to free the children: by
//     talking him round (fact 620, set by his script) or by killing him. His death
//     ends the quest, frees the children if they are not free yet, and changes his
//     town's loyalty as Doreen's does Drassen's. The children speak as freed once
//     he is dead or has given in; the merc who kills him has a line for it. In the
//     scripts: the loyalty for sparing him, the quest's reward points.
//
//   Shotgun wedding (Dick and Babyface; 1.13: Daryl and Darrel). Dick's script asks
//     a merc to marry into the family (action 825: yes or no). After a "yes" the
//     merc is married off (826): a history line, the team's morale, Babyface walks
//     over to fetch the merc, who leaves the team. Dick gets the key he hands over.
//     Killing Babyface counts as the family's massacre in the campaign's history.
//
//   Hospital doctor (Doc; 1.13: Steve Willis). He treats wounded mercs for money:
//     what he is handed counts towards the bill, and his script answers by whether
//     it covers it. Once he has heard that the runaway boy is back (fact 619, set
//     by Manuel's script) he treats for free once, and at cost from then on (fact
//     622). In the scripts: his pockets are emptied every morning.
//
//   Runaway boy (Pacos, and Manuel who wants him back; 1.13: Joey and Martha).
//     Quest 141. Manuel's script sends the boy into hiding (action 827); three days
//     later he moves on to where the player can find him. Facts about him are
//     worked out when asked (613 to 617). If he is killed where Manuel can see it,
//     Manuel dies of it (his record 17, action 828), and the town takes it badly
//     either way. A day after the rescue Manuel has more to say (action 829, fact
//     618). The first merc to see the boy says so. In the scripts: the boy stops
//     when he reaches Manuel, the town's loyalty for the rescue, the quest's
//     reward points.
//
//   Hired local who changes sides (Ilya; 1.13's hireable Iggy). When the player's
//     progress first reaches the level the options have for 1.13's Iggy
//     (GAME_PROGRESS_IGGY_AVAILABLE), his profile is put in the sector the settings
//     name ([San Mona] ADD_IGGY_SECTOR_...), unless the army has him. If he leaves
//     the team while the player owes him money, the army may take him on (fact
//     623): he then replaces one elite soldier in a later fight, once, and has a
//     line for the squad when he sees it (his record 9).
//
//   The car for sale (the Pickup; 1.13: the Hummer). Dave, who is 1.13's own
//     character with 1.13's own script in V:R, sells it: until his sale has gone
//     through (1.13's fact 224) mercs cannot get in. Dave fills up the Pickup, or
//     Cobra's Jeep, as he does the Hummer and the ice cream truck.
//
// Also here, because 1.13 names them by slot in two lists: which of V:R's
// characters are taken for civilians or soldiers by the enemy when hired, and which
// walk out over a hated team mate. Fish, Gordon and Ilya are on those lists as well.

#include "types.h"

class SOLDIERTYPE;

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

// CheckFact (through VRStory.h): facts of these roles that are worked out when asked.
void VRRolesUpdateComputedFact( UINT16 usFact );

// A civilian has died (through VRStory.h), at the place where 1.13 has the cases
// of its own characters: his profile is already marked dead.
void VRRolesCivilianDied( SOLDIERTYPE* pSoldier );

// An event the NPC system set earlier has come due (through VRStory.h). TRUE if it
// belongs to one of these roles.
BOOLEAN VRRolesNPCSystemEvent( UINT32 uiEvent );

// NPCConsiderReceivingItemFromMerc (TacticalAI/NPC.cpp): a merc hands money to a
// character, and a record of his script takes money (ubRecordFound, whose action is
// sRecordAction). TRUE for a character of V:R's whose answer depends on the sum or
// on what he is owed, as that of 1.13's Walter and doctors does; *pubQuoteNum is
// then the record that answers. FALSE for anyone else.
BOOLEAN VRRolesConsiderMoney( ProfileID ubNPC, UINT32 uiMoneyAmount, INT16 sRecordAction, UINT8 ubRecordFound, UINT8* pubQuoteNum );
// HandleNPCBeingGivenMoneyByPlayer (TacticalAI/NPC.cpp): takes the money for such a
// character and names the record of his script that answers. FALSE for anyone else.
BOOLEAN VRRolesGivenMoney( ProfileID ubNPC, UINT32 uiMoneyAmount, UINT8* pQuoteValue );

// MakeNPCGrumpyForMinorOffense (Tactical/Handle Items.cpp): 1.13 has a list of
// characters who turn grumpy when the player steals from them, where others turn
// hostile. A V:R character on that list counts as one of 1.13's there; any other
// profile comes back unchanged. On it: Calu, and Natsuko (her old slot was).
ProfileID VRGrumpyListProfile( ProfileID profile );

// Tactical/Soldier Ani.cpp: the killer's line for killing the factory manager.
BOOLEAN VRIsSweatshopBoss( ProfileID profile );
// Tactical/Civ Quotes.cpp: what the factory children say.
BOOLEAN VRSweatshopChildrenAreFree( void );
// Tactical/Soldier Init List.cpp: freed children are no longer placed in the sector
// of the sweatshop.
BOOLEAN VRIsSweatshopSector( void );

// Laptop/CampaignStats.cpp: his death is the family's massacre.
BOOLEAN VRIsHeadOfTheFamily( ProfileID profile );

// Tactical/Interface Dialogue.cpp, the doctor's price (NPC_ACTION_TRIGGER_VINCE_BY_LOYALTY):
// 1.13 reads two facts about its runaway boy there. For V:R's doctor they are V:R's
// facts about V:R's boy; for anyone else the fact comes back unchanged.
UINT16 VRDoctorFact( UINT16 usFact, ProfileID ubDoctor );
// Tactical/Interface Dialogue.cpp, the answer to the doctor's offer: TRUE for V:R's
// doctor, who then answers for himself where 1.13 names its own.
BOOLEAN VRIsHospitalDoctor( ProfileID profile );

// Tactical/opplist.cpp: the first merc to see the runaway boy says so.
BOOLEAN VRIsRunawayBoy( ProfileID profile );

// One of 1.13's numbers whose character plays another part in V:R than 1.13's code
// gives the number (VRProfiles.h): 90 Joey (1.13's runaway boy; V:R's is Pacos),
// 73 Darrel (1.13's wedding; V:R's is Babyface's), 114 Pacos (1.13's cue after the
// first battle), 68 Iggy (1.13 brings him in at 70% progress; in V:R that is Ilya).
// 1.13's rule for the number then stays out.
BOOLEAN VRPlaysAnotherPart( ProfileID ub113Profile );

// CalcValueOfItemToDealer (Tactical/Arms Dealer Init.cpp).
// The dealer whose rules a shop follows where 1.13 goes by the dealer's number. Hank
// and TNT have shops of their own in V:R's Merchants.xml, 38 and 39, with their stock
// in AdditionalDealer_19_Inventory.xml and AdditionalDealer_20_Inventory.xml, so that
// Keith's and Devin's (2 and 5) are free for Keith and Devin. Hank's still trades like
// Keith's (he buys nearly anything, cheap things at full price), TNT's like Devin's (no
// "let's see" before he values an item). Any other shop follows its own number.
UINT8 VRDealerTradesLike( UINT8 ubArmsDealer );
// TRUE if the V:R character who runs the shop will not buy this item now.
BOOLEAN VRDealerWontBuy( UINT8 ubArmsDealer, UINT16 usItemIndex );

// OKUseVehicle (Tactical/Vehicles.cpp): FALSE if this is a vehicle of V:R's that
// mercs may not get into yet.
BOOLEAN VRMayUseVehicle( ProfileID ubVehicleProfile );
// FACT_VEHICLE_PRESENT (Strategic/Quests.cpp) and NPC_ACTION_FILL_UP_CAR
// (Tactical/Interface Dialogue.cpp): the vehicle of V:R's that Dave would fill up
// now, or NULL. The Pickup; the Jeep if the Pickup is not on the team or is full.
SOLDIERTYPE* VRVehicleToRefuel( void );

// HandleUniqueEventWhenPlayerLeavesTeam (Strategic/Merc Contract.cpp).
void VRRolesPlayerLeavesTeam( SOLDIERTYPE* pSoldier );
// OkayToUpgradeEliteToSpecialProfiledEnemy (Tactical/Soldier Create.cpp): an elite
// soldier is being created for a fight. TRUE if a character of V:R's takes his
// place; *pProfile is then that character.
BOOLEAN VRProfiledEnemyJoinsArmy( ProfileID* pProfile );
// Strategic/Queen Command.cpp: such a character counts as one of the elites he
// replaced, as 1.13's Mike does. Comes back as MIKE for him while he is the
// army's, unchanged for anyone else.
ProfileID VRArmyListProfile( ProfileID profile );
// A soldier catches sight of the player's side (through VRStory.h).
void VRRolesSeesPlayer( SOLDIERTYPE* pViewer );

// RecruitRPC (Tactical/Soldier Profile.cpp), new trait system: people hired in the
// country are known to the enemy as civilians, or as soldiers.
BOOLEAN VRRecruitIsCovertCivilian( ProfileID profile );
BOOLEAN VRRecruitIsCovertSoldier( ProfileID profile );

// Strategic/Strategic Merc Handler.cpp: a hired local who leaves the team when he
// has learned to hate a team mate, as hired mercs do.
BOOLEAN VRRecruitQuitsOverHate( ProfileID profile );

// M.E.R.C. entries that come up only after the character has left the team: an entry
// of MercAvailability.xml whose usMoneyPaid or usDay is -1 (read as 65535), as old
// V:R had them (6f4c944): Sparky and Sandman, hired in the country, can be hired again
// at M.E.R.C. once they have left (fired, or gone for another reason; not dead).
// 1.13 reads -1 as a sum and a day never reached. uiEntry is the entry's index.
// CanMercBeAvailableDuringInit (Laptop/mercs.cpp): TRUE if the entry waits for that.
BOOLEAN VRMercEntryWaitsForLeaving( UINT32 uiEntry );
// CanMercBeAvailableYet: such an entry is available now.
BOOLEAN VRMercEntryUnlockedByLeaving( UINT32 uiEntry );

#endif
