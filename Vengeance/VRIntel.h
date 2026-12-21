#ifndef VR_INTEL_H
#define VR_INTEL_H

// Intel and photos: what V:R needs code for. The rest is data (Scripts\Overhead.lua, <Camera> items).
// R.I.S. sells the hideouts of 1.13's six wanted men by place, each with its own fact; V:R's four take
// the first places.

#include "types.h"

// Place 0 is Slay, 1 to 3 V:R's others in the order of VRSpecialEnemies; later places keep 1.13's
// profile, who has no sector in V:R and is never offered.
ProfileID VRWantedManForIntel( INT32 iPlace, ProfileID usProfile113 );

// For tests (steps intel, upload, buyintel, ris).
typedef void ( *VRIntelLog )( const char* format, ... );

// Logs the intel pool, photo facts, all R.I.S. offers and known hideouts.
void VRIntelTestWrite( const char* pLabel, VRIntelLog pLog );

// As the Upload button: verification is due in two to four hours.
void VRIntelTestUpload( INT16 sFact, VRIntelLog pLog );

// As a click on an offer, by its number in "intel", also those the page does not show now; -1: all.
void VRIntelTestBuy( INT32 iOffer, VRIntelLog pLog );

// Step "ris": works the laptop pages and the dealer's shop through their own callbacks.
void VRIntelTestScreen( const char* szLine, VRIntelLog pLog );

#endif
