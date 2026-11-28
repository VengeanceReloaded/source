#ifndef VR_PROFILES_H
#define VR_PROFILES_H

// Profile numbers of V:R's own characters.
//
// The old V:R executable put its characters into slots of the 1.13 cast: TNT sat
// in Devin's slot, Natsuko in Father Walker's, and so on, and its wholly new
// characters sat in 202 to 219, which 1.13 keeps for I.M.P. characters. A slot's
// hard-coded 1.13 behaviour then applied to whoever sat in it.
//
// Here every V:R character has a number of its own: the old slot plus 500. The
// 1.13 slot belongs to the 1.13 character again, and a map maker decides whether
// to place that character. docs/cast-triage.md lists, per character, what the old
// slot gave it and what has to be rebuilt for it.
//
// Several of these are, by the plot, people 1.13 also has (Pacos, Gordon, Darrel,
// Joey; Sparky, Doc and Manuel among 1.13's added mercs). V:R's version is a
// profile of its own all the same, because its stats, script and role differ.
// V:R's campaign does not use the 1.13 profile of the same person.
//
// Iggy and Bubba are the exceptions since 28 November 2026 (Andrzej: "I think
// it's fine for these two to be merged, and use 1.13/vanilla id.", and "Same with
// Bubba."). V:R's Iggy, who sat in the hitman Jim's slot 140 and then had number
// 640, is 1.13's profile 68 with V:R's values; Ilya, who sat in 68, stays 568 and
// keeps the part 1.13's Iggy plays. V:R's Bubba, who sat in Fatima's slot 101 and
// then had 601, is 1.13's profile 50 with V:R's values: the prison boss, not a
// merc for hire (the M.E.R.C. roster must not list 50). Conrad always was 1.13's
// profile 70.
//
// New V:R characters take numbers from VR_FIRST_FREE_PROFILE up.
//
// V:R's maps were made with the old numbers. They are converted while a map is
// read: every map older than format 8.0 is taken to use the old numbering, and
// the map editor of this code base writes 8.0 with the new one. The profile
// table, the NPC scripts, speech and every other file that names a profile are
// converted by the data conversion instead.

#include "types.h"

#define VR_PROFILE_SHIFT	500

// The slots V:R's Iggy and Bubba had in the old executable and in V:R's maps.
#define VR_IGGY_OLD_SLOT	140
#define VR_BUBBA_OLD_SLOT	101

enum VRProfile
{
	// in slots of the 1.13 cast			   old slot, and whose it is in 1.13
	VR_SANDMAN		= 558,	//  58 Carlos
	VR_SPARKY		= 559,	//  59 Ira
	VR_FRAZZLER		= 560,	//  60 Dimitri
	VR_TNT			= 561,	//  61 Devin
	VR_COBRA		= 563,	//  63 Hamous
	VR_EAGLE		= 565,	//  65 unused in 1.13
	VR_ILYA			= 568,	//  68 Iggy
	VR_FISH			= 569,	//  69 Vince
	VR_JOEY			= 571,	//  71 a vehicle slot (1.13's Joey is 90)
	VR_GORDON		= 572,	//  72 Maddog (1.13's Gordon is 103)
	VR_BABYFACE		= 573,	//  73 Darrel
	VR_DOC			= 580,	//  80 Dr. Steven Willis
	VR_DARREL		= 584,	//  84 Bob (1.13's Darrel is 73)
	VR_PACOS		= 590,	//  90 Joey (1.13's Pacos is 114)
	VR_NATSUKO		= 600,	// 100 Father Walker
	VR_BUBBA		= 50,	// 101 Fatima; merged with 1.13's Bubba, whose number this is (see above)
	VR_BULLET		= 603,	// 103 Gordon
	VR_MANUEL		= 609,	// 109 Martha
	VR_DENTIST		= 611,	// 111 T-Rex
	VR_MENDAX		= 612,	// 112 Druggist
	VR_AGATHA		= 614,	// 114 Pacos
	VR_JAIME		= 623,	// 123 Lora
	VR_CALU			= 631,	// 131 Walter
	VR_LARISSA		= 632,	// 132 Jenny
	VR_TYRA			= 634,	// 134 Brewster
	VR_COCKEYE		= 639,	// 139 Doreen
	VR_IGGY			= 68,	// 140 Jim; merged with 1.13's Iggy, whose number this is (see above)
	VR_MORRIS		= 641,	// 141 Jack
	VR_AYALA		= 643,	// 143 Ray
	VR_HANK			= 647,	// 147 Keith
	VR_DICK			= 650,	// 150 Daryl

	// wholly new characters, in 1.13's I.M.P. slots (215 is 1.13's Buns)
	VR_DWIGHT		= 702,	// the conman
	VR_RAJEEV		= 703,	// his buyer
	VR_STANLEY		= 704,	// the CIA's man
	VR_DRAGON		= 705,	// Tracona's man
	VR_WILDCAT		= 706,
	VR_GRANDEE		= 707,
	VR_ARSENAL		= 708,
	VR_ASH			= 709,
	VR_EXEC			= 710,
	VR_EXEC_DRUNK	= 711,
	VR_COWBOY		= 712,
	VR_JACK_CYGAN	= 713,
	VR_SIOUX		= 714,
	VR_JERRY		= 715,
	VR_CALAVERA		= 716,
	VR_DISCO		= 717,
	VR_ESKIMO		= 718,
	VR_HUSTLER		= 719,

	// V:R's two vehicles of its own. A vehicle type is a profile number (Vehicles.xml).
	VR_PICKUP		= 660,	// 160, 1.13's Hummer
	VR_JEEP			= 662,	// 162, 1.13's ice cream truck

	// V:R's four extra I.M.P. slots (female voice sets 4 to 7). Never placed on a map.
	VR_IMP_LADY_4	= 550,	//  50, 1.13's Bubba
	VR_IMP_LADY_5	= 663,	// 163, 1.13's helicopter (PROF_HELICOPTER in 1.13's code)
	VR_IMP_LADY_6	= 664,	// 164, 1.13's tank
	VR_IMP_LADY_7	= 678,	// 178, 1.13's Spooky

	VR_FIRST_FREE_PROFILE = 720
};

// TRUE if this is the number of a V:R character, vehicle or I.M.P. slot from the list above.
BOOLEAN VRIsVRProfile( ProfileID profile );

// Profile number of a soldier placement read from a map: maps older than format 8.0
// name V:R's characters and vehicles by their old slot. The I.M.P. slots are left
// out: no map places an I.M.P. character, and an old map that names 163 or 164
// means 1.13's helicopter or tank.
ProfileID VRProfileFromOldMap( ProfileID profile, FLOAT dMajorMapVersion );

#endif
