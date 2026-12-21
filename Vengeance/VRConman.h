#ifndef VR_CONMAN_H
#define VR_CONMAN_H

// The Conman affair, V:R's own quest.
// First act: escort Dwight and his "sample" from Doran (H1) to Rajeev's farm (G7), or sell it to the CIA's
// Stanley or Tracona's Dragon. Their operatives turn hostile if they see Dwight with the squad.
// Second act: the sample is a fake and Rajeev wants his 20,000 back, at once and in full. Dwight, in
// Drassen, Doran or Burton, pays back all but 425 of it if threatened and beaten.
// Third act: the fake Rajeev returns can be sold again.
//
// Missing, as old V:R has no script records for it: what follows Stanley's email, and anything Tracona
// does after buying a fake. A dead Dwight just ends the escort: quests have no failed state.
//
// Called from VRStory.cpp; VRStory.h says where each hook sits in 1.13.

#include "types.h"

class SOLDIERTYPE;
class OBJECTTYPE;

void VRConmanUpdateComputedFact( UINT16 usFact );
BOOLEAN VRConmanConsiderMoney( ProfileID ubNPC, UINT32 uiMoneyAmount, UINT8 ubRecordFound, UINT8* pubQuoteNum );	// TRUE if the sum picks the answering record
BOOLEAN VRConmanDoAction( ProfileID ubTargetNPC, UINT16 usActionCode );
BOOLEAN VRConmanHandsOverItem( ProfileID ubNPC, OBJECTTYPE* pObject );	// TRUE if the item has reached the player
void VRConmanBeforeEscortStarts( ProfileID ubProfile );
void VRConmanNowEscorted( ProfileID ubProfile );
void VRConmanSeenBy( SOLDIERTYPE* pViewer, SOLDIERTYPE* pSeen );
void VRConmanTeamTurnBegins( UINT8 ubTeam );
BOOLEAN VRConmanCannotMoveStrategically( const SOLDIERTYPE* pSoldier );
BOOLEAN VRConmanBuyerTakesItemsWhileHostile( ProfileID ubNPC );
void VRConmanSoldierDied( const SOLDIERTYPE* pSoldier );
BOOLEAN VRConmanHourlyUpdate( void );	// TRUE if Rajeev's email went out this hour; Weekly Leaks then waits

#endif
