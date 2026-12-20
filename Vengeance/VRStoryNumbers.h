#ifndef VR_STORY_NUMBERS_H
#define VR_STORY_NUMBERS_H

// Numbers of V:R's own quests, facts, NPC actions and history entries.
//
// V:R only adds numbers. It never gives a number of 1.13's a new meaning, and its
// own numbers sit well above 1.13's so that 1.13 has room to grow:
//
//                    1.13 uses      V:R's own              limit
//   quests           0 to 27        130 to 133, 140 up     254 (one byte in NPC scripts)
//   facts            0 to 430       510 to 609, 610 up     NUM_FACTS - 1
//   NPC actions      0 to 701       800 to 816, 820 up     32767
//                                   (facts from 624 and actions from 833 are V:R's newer own, not copies)
//   history entries  0 to 80        200 to 202             255 (one byte)
//   email records    0 to 269       1233 to 1485           65535 (BINARYDATA\Email.edt)
//   email senders    0 to 52        400 to 402             499 (EmailSenderNameList.xml)
//
// "140 up", "610 up" and "820 up" are for the vanilla behaviours V:R's characters
// used to borrow by sitting in a vanilla character's slot. Each such behaviour is
// rebuilt under numbers of V:R's own (see docs/cast-triage.md).
//
// The names are the old V:R executable's with VR_ in front. Quests moved from 30
// to 33; history entries moved from 80 to 82, where they had come to collide with
// 1.13's; two facts moved from 385 and 386 for the same reason. The data
// conversion renumbers them in the NPC scripts and in History.xml.
//
// The numbers of the Conman affair are in use (VRConman.cpp). The rest are numbers
// only so far: what sets and reads them is ported quest by quest.

#include "Quests.h"
#include "history.h"
#include "interface Dialogue.h"
#include "email.h"

enum VRQuest
{
	VR_QUEST_ESCORT_CONMAN      = 130,	// was 30
	VR_QUEST_RETURN_BUYER_MONEY = 131,	// was 31
	VR_QUEST_SELL_FAKE_SAMPLE   = 132,	// was 32
	VR_QUEST_CALM_DOWN_GORDON   = 133,	// was 33

	// Quests of behaviours rebuilt from 1.13's (VRRoles.h), from 140.
	VR_QUEST_HANKS_NEIGHBOURS   = 140,	// copy of 1.13's quest 10: the dealer wants his neighbours gone
	VR_QUEST_RUNAWAY_BOY        = 141,	// copy of quest 5: Manuel's boy Pacos has run away
	VR_QUEST_FREE_CHILDREN      = 142,	// copy of quest 20: the children in Cockeye's sweatshop

	VR_QUEST_FIRST = VR_QUEST_ESCORT_CONMAN,
	VR_QUEST_FIRST_CLONED = VR_QUEST_HANKS_NEIGHBOURS,
	VR_QUEST_LAST = VR_QUEST_FREE_CHILDREN
};

enum VRFact
{
	VR_FACT_IVAN_SPEAKING_OR_NEARBY            = 510,
	VR_FACT_BUDDY_SPEAKING                     = 511,
	VR_FACT_BUDDY_SPEAKING_OR_NEARBY           = 512,
	VR_FACT_FIRST_BUDDY_SPEAKING_OR_NEARBY     = 513,
	VR_FACT_SECOND_BUDDY_SPEAKING_OR_NEARBY    = 514,
	VR_FACT_IGGY_SPEAKING_OR_NEARBY            = 515,
	VR_FACT_NURSE_ASKED_PLAYER_TO_CALM_GORDON  = 516,
	VR_FACT_GORDON_DEAD                        = 517,
	VR_FACT_GORDON_RECRUITED                   = 518,
	VR_FACT_ENRICO_TELLS_PLAYER_TO_KILL_DOUBLE = 541,	// set by Enrico's script; read by the quest marker on Deidranna (Scripts\strategicmap.lua)
	VR_FACT_PLAYER_SPOKE_TO_CONMAN             = 570,
	VR_FACT_CONMAN_ESCORTED                    = 571,
	VR_FACT_CONMAN_ESCORTED_TO_BUYER           = 572,
	VR_FACT_CONMAN_SAMPLE_SOLD_TO_BUYER        = 573,	// the old executable never set it, so the refund story never started
	VR_FACT_CONMAN_NOTICED                     = 574,
	VR_FACT_CONMAN_DEAD                        = 575,	// the old executable never set it
	VR_FACT_BUYER_WANTS_MONEY_BACK             = 576,
	VR_FACT_CONMAN_GAVE_MONEY_BACK             = 577,
	VR_FACT_BUYER_GIVEN_MONEY_BACK             = 578,
	VR_FACT_BUYER_GAVE_FAKE_SAMPLE             = 579,	// the old executable never set it
	VR_FACT_CIA_WANTS_FAKE_SAMPLE              = 580,
	VR_FACT_TRACONA_WANTS_FAKE_SAMPLE          = 581,
	VR_FACT_FAKE_SAMPLE_SOLD_TO_CIA            = 582,	// the old executable never set it; Stanley's script sets 588 by mistake
	VR_FACT_FAKE_SAMPLE_SOLD_TO_TRACONA        = 583,	// the old executable never set it
	VR_FACT_CIA_DISCOVERED_SAMPLE_IS_FAKE      = 584,
	VR_FACT_MENDAX_SPARED                      = 590,
	VR_FACT_WEEKLY_LEAKS_1_SENT                = 591,
	VR_FACT_WEEKLY_LEAKS_2_SENT                = 592,
	VR_FACT_WEEKLY_LEAKS_3_SENT                = 593,
	VR_FACT_WEEKLY_LEAKS_4_SENT                = 594,
	VR_FACT_WEEKLY_LEAKS_5_SENT                = 595,
	VR_FACT_WEEKLY_LEAKS_6_SENT                = 596,
	VR_FACT_WEEKLY_LEAKS_7_SENT                = 597,
	VR_FACT_WEEKLY_LEAKS_8_SENT                = 598,
	VR_FACT_WEEKLY_LEAKS_9_SENT                = 599,
	VR_FACT_WEEKLY_LEAKS_10_SENT               = 600,
	VR_FACT_MLRS_UNLOCKED                      = 601,
	VR_FACT_SCUD_UNLOCKED                      = 602,
	VR_FACT_SPARKY_WAS_RECRUITED               = 603,
	VR_FACT_CONMAN_SPOTTED_1_SENT              = 604,
	VR_FACT_CONMAN_SPOTTED_2_SENT              = 605,
	VR_FACT_CONMAN_SPOTTED_3_SENT              = 606,
	VR_FACT_EXEC_CHANGED                       = 607,

	// The old executable used the bare numbers 385 and 386 for these two. 1.13 has
	// since named both (a global offensive and a bloodcat raid).
	VR_FACT_MENDAX_RECOGNISED				= 608,	// was 385: he has been told he is found out
	VR_FACT_MENDAX_AGREED_TO_HELP			= 609,	// was 386: he was spared and takes donations

	// Facts of behaviours rebuilt from 1.13's (VRRoles.h), from 610.
	VR_FACT_HANK_NEIGHBOURS_KILLED			= 610,	// copy of 273: Babyface and Dick are dead
	VR_FACT_HANK_OUT_OF_BUSINESS			= 611,	// copy of 274
	VR_FACT_OK_USE_COBRAS_JEEP				= 612,	// copy of 307: mercs may get into the Jeep
	VR_FACT_PACOS_ESCORTED					= 613,	// copy of 108; worked out when asked
	VR_FACT_PACOS_IN_C5						= 614,	// copy of 109; worked out when asked
	VR_FACT_PACOS_NEAR_MANUEL				= 615,	// copy of 110; worked out when asked
	VR_FACT_PACOS_DEAD						= 616,	// copy of 111; worked out when asked
	VR_FACT_PACOS_ALIVE						= 617,	// copy of 340; worked out when asked
	VR_FACT_24_HOURS_SINCE_PACOS_RESCUED	= 618,	// copy of 305; set a day after action 829
	VR_FACT_DOC_HEARD_ABOUT_PACOS_RESCUE	= 619,	// copy of 271; set by Manuel's script when the boy is back
	VR_FACT_COCKEYE_HAD_CHANGE_OF_HEART		= 620,	// copy of 63
	VR_FACT_COCKEYE_ALIVE					= 621,	// copy of 294; worked out when asked
	VR_FACT_DOC_GIVES_DISCOUNT				= 622,	// copy of 272; set by Doc's script
	VR_FACT_ILYA_AVAILABLE_TO_ARMY			= 623,	// copy of 283: 1 he may turn up in the enemy army, 2 he has

	// Iggy's meeting (VRIggy.h, VRFacts.h), from 624.
	VR_FACT_IGOR_OR_ILYA_SPEAKING_OR_NEARBY	= 624,	// as 510, for Ivan's nephew Igor or his brother Ilya; worked out when asked
	VR_FACT_A_DOLVICH_SPEAKING_OR_NEARBY	= 625,	// 510 or 624: Ivan, Igor or Ilya; worked out when asked
	VR_FACT_IGGY_WANTS_TO_TALK				= 626,	// set by the hitmen's rule in Overhead.lua when he has walked up
	VR_FACT_IGGY_MEETING					= 627,	// where the meeting stands, 0 to 4 (VRIggy.cpp)

	// Morris and the execution in I10 (VRMorris.h), from 628.
	VR_FACT_MORRIS_EXECUTION				= 628,	// 0 not begun, 3 the firing squad waits, 4 noticed (the squad has one turn), 1 running, 2 over
	VR_FACT_MORRIS_GREETED_SQUAD			= 629,	// he has said his greeting, the first time he saw a merc
	VR_FACT_ILYA_SPOKE_TO_MORRIS			= 630,	// Ilya, on the team, has had his word with him

	// Bubba in Tixa (VRBubba.h, VRFacts.h), from 631.
	VR_FACT_BULL_SPEAKING_OR_NEARBY			= 631,	// as 510, for Bull, Bubba's buddy; worked out when asked
	VR_FACT_BULL_OR_BUZZ_SPEAKING_OR_NEARBY	= 632,	// as 510, for Bull or Buzz; worked out when asked
	VR_FACT_BUBBA_STOOD_DOWN				= 633,	// set by his script when he stands down and makes his offer
	VR_FACT_BUBBA_MEETING					= 634,	// where the one talk stands, 0 to 4 (VRBubba.cpp)
	VR_FACT_BUBBA_BACK_WITH_MERC			= 635,	// 0 still the jailer, 1 hired in Tixa, 2 let go; either way M.E.R.C.'s again
	VR_FACT_SPECK_TOLD_OF_BUBBA_AMENDS		= 636,	// Speck has said that Bubba is back and making amends

	VR_FACT_WAR_OFFICE_OPEN					= 637,	// the Arulco War Office is on the laptop (VRCommandOffice.h)

	VR_FACT_TOLD_ABOUT_WORKERS				= 638,	// The Agency's email about mine workers has been sent (VRNewRules.h)
	VR_FACT_TOLD_ABOUT_VOLUNTEERS			= 639,	//        ... about militia volunteers
	VR_FACT_TOLD_ABOUT_FACTORIES			= 640,	//        ... about factories

	VR_FACT_FIRST = VR_FACT_IVAN_SPEAKING_OR_NEARBY,
	VR_FACT_LAST = VR_FACT_TOLD_ABOUT_FACTORIES,
	VR_FACT_FIRST_CLONED = VR_FACT_HANK_NEIGHBOURS_KILLED
};

enum VRNPCAction
{
	VR_NPC_ACTION_HISTORY_ENRICO                             = 800,
	VR_NPC_ACTION_HISTORY_TRACONA_ACCESS                     = 801,
	VR_NPC_ACTION_HISTORY_CONMAN                             = 802,
	VR_NPC_ACTION_PLAY_QUOTE_47                              = 803,
	VR_NPC_ACTION_PLAY_QUOTE_48                              = 804,
	VR_NPC_ACTION_TRIGGER_BUYER_BY_CONMAN_PROXIMITY          = 805,
	VR_NPC_ACTION_NURSE_GIVES_PLAYER_KEY                     = 806,
	VR_NPC_ACTION_MENDAX_REQUESTOR                           = 807,
	VR_NPC_ACTION_MENDAX_LEAVES_FOR_GOOD                     = 808,
	VR_NPC_ACTION_DWIGHT_GIVES_SAMPLE_TO_RAJIV               = 809,
	VR_NPC_ACTION_RAJIV_GIVES_MONEY_TO_DWIGHT                = 810,
	VR_NPC_ACTION_RAJIV_GIVES_20000_TO_DWIGHT                = 811,
	VR_NPC_ACTION_DWIGHT_GIVES_FIRST_HALF_TO_PLAYER          = 812,
	VR_NPC_ACTION_DWIGHT_GIVES_MOST_OF_SECOND_HALF_TO_PLAYER = 813,
	VR_NPC_ACTION_DWIGHT_GIVES_BACK_REST_OF_MONEY            = 814,
	VR_NPC_ACTION_CIA_BUYER_TO_PLAYER                        = 815,
	VR_NPC_ACTION_TRACONIAN_BUYER_TO_PLAYER                  = 816,

	// Actions of behaviours rebuilt from 1.13's (VRRoles.h), from 820.
	VR_NPC_ACTION_HISTORY_TNT                                = 820,	// copy of 269
	VR_NPC_ACTION_START_TIMER_ON_HANK_GOING_OUT_OF_BUSINESS  = 821,	// copy of 234
	VR_NPC_ACTION_HANK_GOING_BACK_IN_BUSINESS                = 822,	// copy of 235
	VR_NPC_ACTION_HISTORY_HANK_OUT_OF_BUSINESS               = 823,	// copy of 276
	VR_NPC_ACTION_HISTORY_HANK                               = 824,	// copy of 278
	VR_NPC_ACTION_TRIGGER_MARRY_DICK_PROMPT                  = 825,	// copy of 226
	VR_NPC_ACTION_HAVE_MARRIED_NPC_LEAVE_TEAM                = 826,	// copy of 227
	VR_NPC_ACTION_ADD_PACOS_TO_WORLD                         = 827,	// copy of 136
	VR_NPC_ACTION_MANUEL_DIES                                = 828,	// copy of 140
	VR_NPC_ACTION_24_HOURS_SINCE_PACOS_RESCUED               = 829,	// copy of 257
	VR_NPC_ACTION_CALU_GIVEN_MONEY_INITIALLY                 = 830,	// copy of 195
	VR_NPC_ACTION_CALU_GIVEN_MONEY                           = 831,	// copy of 196
	VR_NPC_ACTION_HISTORY_CALU                               = 832,	// copy of 288

	// Iggy's meeting (VRIggy.h).
	VR_NPC_ACTION_IGGY_JOINS                                 = 833,	// hired for free; Miguel and Carlos speak their mind
	VR_NPC_ACTION_IGGY_ATTACKS                               = 834,	// the talk is over: he turns hostile, the fight starts

	// Bubba in Tixa (VRBubba.h).
	VR_NPC_ACTION_BUBBA_OFFER                                = 835,	// he has stood down: the choice, hire him, let him go, fight him or not now
	VR_NPC_ACTION_BUBBA_JOINS                                = 836,	// hired at his price, a M.E.R.C. merc again
	VR_NPC_ACTION_BUBBA_WALKS_AWAY                           = 837,	// let go: he leaves Tixa and goes back to M.E.R.C.
	VR_NPC_ACTION_BUBBA_ATTACKS                              = 838,	// the talk is over: he turns hostile, the fight starts

	VR_NPC_ACTION_FIRST_CLONED = VR_NPC_ACTION_HISTORY_TNT
};

enum VRHistory
{
	VR_HISTORY_ENRICO			= 200,	// was 80
	VR_HISTORY_TRACONA_ACCESS	= 201,	// was 81; the text now speaks of artillery support, not of access
	VR_HISTORY_SCUD_ACCESS		= 202,	// was 82

	// History lines of behaviours rebuilt from 1.13's (VRRoles.h).
	VR_HISTORY_TNT						= 203,	// copy of 1.13's "met the explosives dealer"
	VR_HISTORY_HANK						= 204,	// copy of 1.13's "met the general store's owner"
	VR_HISTORY_HANK_OUT_OF_BUSINESS		= 205,	// copy of 1.13's "he is out of business"
	VR_HISTORY_CALU						= 206,	// copy of 1.13's line for the guard who took a bribe

	VR_HISTORY_FIRST = VR_HISTORY_ENRICO,
	VR_HISTORY_LAST = VR_HISTORY_CALU
};

// Emails. An email is a run of records in BINARYDATA\Email.edt: the subject, then the
// text. The old V:R executable kept its own emails right after vanilla's, from record
// 233; 1.13 has since put emails of its own at 233 to 269. V:R's records therefore
// sit 1000 higher than they did in V:R's old file.
//
// The numbers below are where the emails really are in that file. The old executable
// had four of the five wrong (one record early for the first two, and the three tips
// inside the email before them); nobody saw it because none of them was ever sent.
enum VREmail
{
	VR_EMAIL_SHIFT							= 1000,

	VR_EMAIL_WEEKLY_LEAKS_1					= 1250,	// the ten issues of Weekly Leaks, one after the other
	VR_EMAIL_WEEKLY_LEAKS_LENGTH			= 20,	// (record 1450 after them is an end marker; the old numbers of the
													//  emails below were one too low because of it)
	VR_EMAIL_FARMER_CHEATED					= 1451,	// Rajeev wants his money back
	VR_EMAIL_FARMER_CHEATED_LENGTH			= 6,
	VR_EMAIL_CIA_CHEATED					= 1461,	// Stanley has found out that the sample is a fake
	VR_EMAIL_CIA_CHEATED_LENGTH				= 8,
	VR_EMAIL_CONMAN_SPOTTED_1				= 1471,	// Weekly Leaks: Dwight was seen in Drassen
	VR_EMAIL_CONMAN_SPOTTED_2				= 1476,	//               ... in Doran
	VR_EMAIL_CONMAN_SPOTTED_3				= 1481,	//               ... in Burton
	VR_EMAIL_CONMAN_SPOTTED_LENGTH			= 5,
	VR_EMAIL_MINE_WORKERS					= 1491,	// The Agency explains that mines need workers (VRNewRules.h)
	VR_EMAIL_MINE_WORKERS_LENGTH			= 5,
	VR_EMAIL_VOLUNTEERS						= 1501,	//        ... that militia need volunteers
	VR_EMAIL_VOLUNTEERS_LENGTH				= 5,
	VR_EMAIL_FACTORIES						= 1511,	//        ... what the laptop's page "Factories" is for
	VR_EMAIL_FACTORIES_LENGTH				= 5,
	VR_EMAIL_MERC_MISSING					= 1233,	// A.I.M.: a merc has gone missing in action (VRMissing.h)
	VR_EMAIL_MERC_MISSING_FOUND_ALIVE		= 1238,	//        ... was found alive
	VR_EMAIL_MERC_MISSING_FOUND_DEAD		= 1243,	//        ... was found dead
	VR_EMAIL_MERC_MISSING_LENGTH			= 5
};

// Who an email is from: an index into Email\EmailSenderNameList.xml.
enum VREmailSender
{
	VR_SENDER_WEEKLY_LEAKS					= 400,	// was 61
	VR_SENDER_FARMER_BUYER					= 401,	// was 62
	VR_SENDER_CIA_BUYER						= 402	// was 63
};

// Items of V:R's quests, by their number in Items.xml.
enum VRQuestItem
{
	VR_ITEM_MORRIS_HEAD						= 3012,	// what a corpse of Morris gives
	VR_ITEM_SAMPLE							= 3028,	// what Dwight sells
	VR_ITEM_MENDAX_HEAD						= 3029,	// what a corpse of Mendax gives
	VR_ITEM_MISSION_BRIEFING				= 3030,	// what the first merc hired carries; Joey's script ends quest 0 for it
	VR_ITEM_MLRS_AUTHORISATION				= 3038,	// what Tyra hands over (her script, with action 801)
	VR_ITEM_SCUD_AUTHORISATION				= 3039	// what merging items 3037 and 3041 gives
};

// 1.13 growing into V:R's numbers stops the build here instead of mixing two meanings.
static_assert( VR_FACT_LAST < NUM_FACTS, "NUM_FACTS is too small for V:R's facts" );
static_assert( VR_FACT_FIRST_CLONED < NUM_FACTS, "NUM_FACTS leaves no room for the facts of rebuilt behaviours" );
static_assert( VR_QUEST_LAST < MAX_QUESTS, "MAX_QUESTS is too small for V:R's quests" );
static_assert( TEXT_NUM_HISTORY <= VR_HISTORY_ENRICO, "1.13's history entries have reached V:R's" );
static_assert( FACT_CONVO_MANUEL < VR_FACT_FIRST, "1.13's facts have reached V:R's" );
static_assert( INSUR_CHEAT_FRAUD + INSUR_CHEAT_FRAUD_LENGTH <= VR_EMAIL_SHIFT, "1.13's email records have reached V:R's" );
static_assert( ANGEL_DASILVA < VR_SENDER_WEEKLY_LEAKS, "1.13's email senders have reached V:R's" );
static_assert( QUEST_HELD_IN_TIXA < VR_QUEST_FIRST, "1.13's quests have reached V:R's" );
static_assert( NPC_ACTION_UNRECRUIT_EPC < VR_NPC_ACTION_HISTORY_ENRICO, "1.13's NPC actions have reached V:R's" );

#endif
