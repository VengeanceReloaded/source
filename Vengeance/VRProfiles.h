#ifndef VR_PROFILES_H
#define VR_PROFILES_H

// Profile numbers of V:R's characters: old V:R's slot plus 500, so 1.13's characters get their slots back.
// Nine are merged with 1.13's and use its number: Iggy, Bubba, Joey, Gordon, Darrel, Pacos, Sparky, Doc,
// Manuel. Where
// 1.13's code gives that number another part, VRPlaysAnotherPart (VRRoles.h) switches it off.
// New characters go from VR_FIRST_FREE_PROFILE up.
// Maps older than format 8.0 use the old slots and are converted on reading; other files are already converted.

#include "types.h"

#define VR_PROFILE_SHIFT	500


enum VRProfile
{
	// old slot (data tools read it: keep), and whose it is in 1.13
	VR_SANDMAN		= 558,	//  58 Carlos
	VR_SPARKY		= 224,	//  59 Ira; merged with 1.13's Sparky
	VR_FRAZZLER		= 560,	//  60 Dimitri
	VR_TNT			= 561,	//  61 Devin
	VR_COBRA		= 563,	//  63 Hamous
	VR_EAGLE		= 565,	//  65 unused in 1.13
	VR_ILYA			= 568,	//  68 Iggy
	VR_FISH			= 569,	//  69 Vince
	VR_JOEY			= 90,	// 71 a vehicle slot; merged with 1.13's Joey
	VR_GORDON		= 103,	//  72 Maddog; merged with 1.13's Gordon
	VR_BABYFACE		= 573,	//  73 Darrel
	VR_DOC			= 228,	//  80 Dr. Steven Willis; merged with 1.13's Doc
	VR_DARREL		= 73,	//  84 Bob; merged with 1.13's Darrel
	VR_PACOS		= 114,	//  90 Joey; merged with 1.13's Pacos
	VR_NATSUKO		= 600,	// 100 Father Walker
	VR_BUBBA		= 50,	// 101 Fatima; merged with 1.13's Bubba
	VR_BULLET		= 603,	// 103 Gordon
	VR_MANUEL		= 229,	// 109 Martha; merged with 1.13's Manuel
	VR_DENTIST		= 611,	// 111 T-Rex
	VR_MENDAX		= 612,	// 112 Druggist
	VR_AGATHA		= 614,	// 114 Pacos
	VR_JAIME		= 623,	// 123 Lora
	VR_CALU			= 631,	// 131 Walter
	VR_LARISSA		= 632,	// 132 Jenny
	VR_TYRA			= 634,	// 134 Brewster
	VR_COCKEYE		= 639,	// 139 Doreen
	VR_IGGY			= 68,	// 140 Jim; merged with 1.13's Iggy
	VR_MORRIS		= 641,	// 141 Jack
	VR_AYALA		= 643,	// 143 Ray
	VR_HANK			= 647,	// 147 Keith
	VR_DICK			= 650,	// 150 Daryl

	// new characters, in 1.13's I.M.P. slots (215 is 1.13's Buns)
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

	// V:R's vehicles; a vehicle type is a profile number (Vehicles.xml)
	VR_PICKUP		= 660,	// 160, 1.13's Hummer
	VR_JEEP			= 662,	// 162, 1.13's ice cream truck

	// extra I.M.P. slots (female voice sets 4 to 7); never placed on a map
	VR_IMP_LADY_4	= 550,	//  50, 1.13's Bubba
	VR_IMP_LADY_5	= 663,	// 163, 1.13's helicopter
	VR_IMP_LADY_6	= 664,	// 164, 1.13's tank
	VR_IMP_LADY_7	= 678,	// 178, 1.13's Spooky

	VR_FIRST_FREE_PROFILE = 720
};

BOOLEAN VRIsVRProfile( ProfileID profile );

// Converts a placement's profile from maps older than 8.0. I.M.P. slots stay out: 163 and 164 there
// are 1.13's helicopter and tank.
ProfileID VRProfileFromOldMap( ProfileID profile, FLOAT dMajorMapVersion );

// LoadWorld: old slots 140, 141, 143 are Iggy, Morris, Ayala in their home maps (O3, I10, A9),
// elsewhere 1.13's Jim, Jack, Ray.
void VRMapBeingLoaded( const char* szFileName );

// Slot in old V:R, for art numbered by it; other numbers unchanged.
ProfileID VROldSlot( ProfileID profile );

#endif
