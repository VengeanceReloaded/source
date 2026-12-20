#ifndef VR_CONMAN_H
#define VR_CONMAN_H

// The Conman affair, V:R's own quest.
//
// Dwight McGraw (VR_DWIGHT) is in Doran (H1) with a "sample" he wants to sell to a
// farmer near Salinas, Rajeev (VR_RAJEEV, in G7). The CIA's man Stanley (VR_STANLEY)
// and Tracona's man Dragon (VR_DRAGON) are in H1 too, each with a group of
// operatives, and each wants the sample for himself.
//
// First act (quest VR_QUEST_ESCORT_CONMAN):
//   - Dwight asks for an escort to the farmer. If Stanley, Dragon or their operatives
//     see him with the squad, both groups of operatives turn hostile, to the player
//     and to each other (VRCivSides).
//   - At the farm Dwight hands over the sample, Rajeev pays him, and Dwight pays the
//     player 10,000.
//   - Or the player gives the sample to Stanley (9,300) or to Dragon (10,000). That
//     group and its leader then turn friendly.
//
// Second act. The sample is a fake.
//   - The morning after the sale Rajeev sends an email and wants his 20,000 back
//     (VR_QUEST_RETURN_BUYER_MONEY). Dwight has left for Drassen, Doran or Burton.
//   - The player talks to Rajeev (the quest starts), finds Dwight and gets the money
//     out of him: 9,000 for a good threat, the rest when he is attacked and then
//     spoken to. He has spent 425, so the player adds that, or pays it all himself.
//   - Rajeev takes 20,000 in one hand-over and nothing less, and gives the fake sample
//     back (VR_QUEST_SELL_FAKE_SAMPLE).
//
// Third act. The fake can be sold once more, to the CIA or to Tracona.
//   - If the CIA bought it, Stanley finds out a day later and sends an email.
//
// What is fixed here against the old V:R executable, where the second act could never
// start:
//   - "the sample was sold" (VR_FACT_CONMAN_SAMPLE_SOLD_TO_BUYER) was read but never
//     set. It is set when Rajeev pays.
//   - "Dwight is dead" was read but never set. It is worked out from his profile.
//   - "the fake sample was sold to the CIA / to Tracona" were never set. They are set
//     when the buyer pays, and the fake-sample quest ends there.
//   - The three "Dwight was spotted" tips pointed at the wrong email records, and the
//     third could never be sent (it compared the wrong coordinate).
//   - Stanley's email did not depend on the CIA at all but on a different character
//     having been spared; it now only needs the sale.
//   - Two actions used a soldier pointer without checking it.
//
//   - If Dwight died on the way, the escort quest stayed open for the rest of the
//     game. It now ends, without the "transaction completed" line in the history.
//     (A stopgap: there is no failed state for a quest, and nothing reacts to his
//     death yet.)
//
//   - Rajeev never took the money: his two answers ("I want all of it", "here is your
//     sample back") waited for a trigger that neither the scripts nor the code had.
//     He now takes money (703.npc record 12), and the sum picks the answer.
//   - Dwight never gave any back: in his script the excuse stood before the two lines
//     for a good threat, and the line for any enemy before the one for being beaten,
//     and the first that fits is said. The actions with the sums (813, 814) existed,
//     but no record named them.
//   - After the sale he shouted "You idiot!" and stayed instead of walking off.
//   - He refused Rajeev's 20,000 as a gift, kept the sample he had handed over, and in
//     his hideout would have stood on the tile where he had stood in the farm.
//   - Money and the sample reach the squad however close together it stands: they go
//     straight into a merc's pockets instead of being carried over.
//   - Stanley's loudhailer calls go on round by round. Called from the first team to
//     start a turn only, they stopped after the first in a sector without the army,
//     where the civilians' turn is reached by skipping the army's.
//   - The second act also ends if Rajeev dies, the third if both buyers are dead.
//
// Still missing, because the old executable has no script records for it: what
// Stanley does after his email (his lines exist), and anything Tracona does after
// buying a fake.
//
// The functions below are called from VRStory.cpp; see VRStory.h for where each hook
// sits in 1.13's code.

#include "types.h"

class SOLDIERTYPE;
class OBJECTTYPE;

void VRConmanUpdateComputedFact( UINT16 usFact );
BOOLEAN VRConmanConsiderMoney( ProfileID ubNPC, UINT32 uiMoneyAmount, UINT8 ubRecordFound, UINT8* pubQuoteNum );	// TRUE if the sum picks the record that answers
BOOLEAN VRConmanDoAction( ProfileID ubTargetNPC, UINT16 usActionCode );
BOOLEAN VRConmanHandsOverItem( ProfileID ubNPC, OBJECTTYPE* pObject );	// TRUE if the item a script gives away has reached the player
void VRConmanBeforeEscortStarts( ProfileID ubProfile );
void VRConmanNowEscorted( ProfileID ubProfile );
void VRConmanSeenBy( SOLDIERTYPE* pViewer, SOLDIERTYPE* pSeen );
void VRConmanTeamTurnBegins( UINT8 ubTeam );
BOOLEAN VRConmanCannotMoveStrategically( const SOLDIERTYPE* pSoldier );
BOOLEAN VRConmanBuyerTakesItemsWhileHostile( ProfileID ubNPC );
void VRConmanSoldierDied( const SOLDIERTYPE* pSoldier );
BOOLEAN VRConmanHourlyUpdate( void );	// TRUE if Rajeev's email went out this hour; Weekly Leaks then waits (VRStory.cpp)

#endif
