#ifndef VR_ROLES_H
#define VR_ROLES_H

// Behaviour V:R's characters once got from sitting in a 1.13 character's slot, rebuilt for their own
// numbers: copies of 1.13's code with V:R's facts (610 up), quests (140 up) and actions (820 up,
// VRStoryNumbers.h). Only the C++ part; what 1.13 has in Scripts\*.lua is in V:R's scripts.
//
// TNT (1.13: Devin)               travelling dealer
// Cobra and the Jeep (Hamous)     no entry until his script allows it (fact 612)
// Hank (Keith)                    quest 140: closes after six mornings unless Babyface and Dick are dead
//                                 (facts 610, 611, action 821); also shut at low town loyalty
// Calu (Walter)                   bribes add up in his balance (actions 830 to 832)
// Cockeye (Doreen)                quest 142: talked round (fact 620) or killed, the children go free
// Dick, Babyface (Daryl, Darrel)  shotgun wedding (actions 825, 826)
// Doc (Steve Willis)              treats for money; once free after the boy's return (facts 619, 622)
// Pacos, Manuel (Joey, Martha)    quest 141: hides, moves on after three days (facts 613 to 618,
//                                 actions 827 to 829); Manuel dies if he sees him killed
// Ilya (hireable Iggy)            leaves unpaid: may turn up once among the army's elites (fact 623)
// The Pickup (Hummer)             sold and filled up by 1.13's Dave (1.13's fact 224)

#include "types.h"

class SOLDIERTYPE;

// Before 1.13's early morning script.
void VRRolesEarlyMorning( void );

// An action code 1.13 does not know. TRUE if handled.
BOOLEAN VRRolesDoAction( ProfileID ubTargetNPC, UINT16 usActionCode );

// HandleVictoryInNPCSector.
void VRRolesVictoryInSector( INT16 sSectorX, INT16 sSectorY, INT16 sSectorZ );

// The player wants to trade. TRUE if he has closed his shop and said so.
BOOLEAN VRRolesShopKeepHasBeenShutDown( ProfileID ubCharNum );

void VRRolesUpdateComputedFact( UINT16 usFact );

// His profile is already marked dead.
void VRRolesCivilianDied( SOLDIERTYPE* pSoldier );

// TRUE if handled.
BOOLEAN VRRolesNPCSystemEvent( UINT32 uiEvent );

// NPCConsiderReceivingItemFromMerc: for characters who answer by the sum or the debt.
// *pubQuoteNum: the record that answers. FALSE for anyone else.
BOOLEAN VRRolesConsiderMoney( ProfileID ubNPC, UINT32 uiMoneyAmount, INT16 sRecordAction, UINT8 ubRecordFound, UINT8* pubQuoteNum );
// HandleNPCBeingGivenMoneyByPlayer: takes the money, names the answering record. FALSE for anyone else.
BOOLEAN VRRolesGivenMoney( ProfileID ubNPC, UINT32 uiMoneyAmount, UINT8* pQuoteValue );

// Turn grumpy, not hostile, when robbed: Calu and Natsuko count as one of 1.13's on that list; others unchanged.
ProfileID VRGrumpyListProfile( ProfileID profile );

BOOLEAN VRIsSweatshopBoss( ProfileID profile );
BOOLEAN VRSweatshopChildrenAreFree( void );
// Freed children are no longer placed there.
BOOLEAN VRIsSweatshopSector( void );

// His death is the family's massacre in the campaign history.
BOOLEAN VRIsHeadOfTheFamily( ProfileID profile );

// The doctor's price: 1.13's two facts about its runaway boy become V:R's for V:R's doctor.
UINT16 VRDoctorFact( UINT16 usFact, ProfileID ubDoctor );
// V:R's doctor answers the offer himself.
BOOLEAN VRIsHospitalDoctor( ProfileID profile );

BOOLEAN VRIsRunawayBoy( ProfileID profile );

// 1.13 numbers whose 1.13 part someone else plays in V:R, so 1.13's rule is skipped: 90 Joey (runaway
// boy), 73 Darrel (wedding), 114 Pacos (cue after the first battle), 68 Iggy (arrival at 70% progress).
BOOLEAN VRPlaysAnotherPart( ProfileID ub113Profile );

// The dealer whose pricing rules a shop follows: Hank's (38) Keith's, TNT's (39) Devin's, others their own.
UINT8 VRDealerTradesLike( UINT8 ubArmsDealer );
BOOLEAN VRDealerWontBuy( UINT8 ubArmsDealer, UINT16 usItemIndex );

// FALSE: a V:R vehicle not to be entered yet.
BOOLEAN VRMayUseVehicle( ProfileID ubVehicleProfile );
// What Dave would fill up: the Pickup, or the Jeep if the Pickup is not on the team or full; else NULL.
SOLDIERTYPE* VRVehicleToRefuel( void );

void VRRolesPlayerLeavesTeam( SOLDIERTYPE* pSoldier );
// An elite is being created: TRUE if a V:R character (*pProfile) takes his place.
BOOLEAN VRProfiledEnemyJoinsArmy( ProfileID* pProfile );
// MIKE while he is the army's, so he counts as the elite he replaced; others unchanged.
ProfileID VRArmyListProfile( ProfileID profile );
void VRRolesSeesPlayer( SOLDIERTYPE* pViewer );

// RecruitRPC, new traits: known to the enemy as civilians, or as soldiers.
BOOLEAN VRRecruitIsCovertCivilian( ProfileID profile );
BOOLEAN VRRecruitIsCovertSoldier( ProfileID profile );

// Leaves when he has learned to hate a team mate, as hired mercs do.
BOOLEAN VRRecruitQuitsOverHate( ProfileID profile );

// MercAvailability.xml entry with usMoneyPaid or usDay -1 (read as 65535): offered by M.E.R.C. only
// after he has left the team alive (Sparky, Sandman). To 1.13 it is a sum or day never reached.
BOOLEAN VRMercEntryWaitsForLeaving( UINT32 uiEntry );
BOOLEAN VRMercEntryUnlockedByLeaving( UINT32 uiEntry );

#endif
