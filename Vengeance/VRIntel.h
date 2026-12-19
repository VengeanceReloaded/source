#ifndef VR_INTEL_H
#define VR_INTEL_H

// The camera and intel photos, and what intel buys, as far as V:R needs code for them.
//
// 1.13's feature (Flugente's intel) is data for the most part: the photo targets, their
// texts and their pay are in Scripts\Overhead.lua (AddPhotoData, GetPhotoData,
// VerifyPhotoState), the cameras are items with <Camera>. What needs code is where 1.13
// names its own characters by number.
//
// The wanted men's hideouts. The R.I.S. website sells the hideout of a wanted man for
// intel, and the map screen marks the hideouts the player has bought. Both go through
// 1.13's six wanted men by place (Slay, Annie, Chris, Tiffany, T-Rex, the Druggist),
// each place with a fact of its own (FACT_TERRORIST_LOCATION_KNOWN_SLAY + place). V:R's
// wanted men are four (VRSpecialEnemies.h): Slay, Mendax, the Dentist and Morris, and
// 1.13's other five are nowhere in V:R's world, so only Slay's hideout could ever be
// bought. Andrzej, 29 November 2026, asked whether Mendax's, the Dentist's and Morris's
// should be: "Yes on all counts."

#include "types.h"

// Assignments.cpp (the R.I.S. offers) and Map Screen Interface Map.cpp (the map's marks),
// in their loops over 1.13's six places: the wanted man of V:R at this place. Place 0 is
// Slay, as in 1.13; places 1 to 3 are V:R's other wanted men in the order of V:R's list;
// any place after them keeps 1.13's profile, who has no sector in V:R and is never offered.
ProfileID VRWantedManForIntel( INT32 iPlace, ProfileID usProfile113 );

// For tests (VRTest.h: the steps intel, upload, buyintel and ris), with the test's log.
typedef void ( *VRIntelLog )( const char* format, ... );

// Write to the log: the intel pool, whether the R.I.S. bookmark is set, every photo fact that is
// not 0, the laptop's lists of taken and verified photos with their texts (as the R.I.S. page reads
// them from the script), every piece of information R.I.S. could offer now with its price (the site
// shows two of them at a time, changing every eight hours), and which wanted men's hideouts are known.
void VRIntelTestWrite( const char* pLabel, VRIntelLog pLog );

// What the R.I.S. page's Upload button does for a taken photo: the fact becomes "uploaded" and its
// verification is due in two to four hours (let the clock run with "warp").
void VRIntelTestUpload( INT16 sFact, VRIntelLog pLog );

// What a click on an offer of the R.I.S. page does, for any of the pieces "intel" lists by number
// (not only the two the page shows): bought if the pool holds its price. -1: every one of them.
void VRIntelTestBuy( INT32 iOffer, VRIntelLog pLog );

// The step "ris": the laptop's email and R.I.S. pages and the shop of the black market's dealer, worked
// through the callbacks of their own buttons and links. The words are explained in VRTest.h.
void VRIntelTestScreen( const char* szLine, VRIntelLog pLog );

#endif
