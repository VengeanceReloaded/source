#include "VRProfiles.h"
#include "Soldier Profile.h"
#include "VRStoryNumbers.h"	// compiled here so that its checks against 1.13's numbers run

static const ProfileID gVRProfiles[] =
{
	VR_SANDMAN, VR_SPARKY, VR_FRAZZLER, VR_TNT, VR_COBRA, VR_EAGLE, VR_ILYA, VR_FISH,
	VR_BABYFACE, VR_DOC, VR_NATSUKO, VR_BULLET, VR_MANUEL, VR_DENTIST, VR_MENDAX,
	VR_AGATHA, VR_JAIME, VR_CALU, VR_LARISSA, VR_TYRA, VR_COCKEYE, VR_MORRIS, VR_AYALA, VR_HANK, VR_DICK,
	VR_DWIGHT, VR_RAJEEV, VR_STANLEY, VR_DRAGON, VR_WILDCAT, VR_GRANDEE, VR_ARSENAL, VR_ASH, VR_EXEC, VR_EXEC_DRUNK,
	VR_COWBOY, VR_JACK_CYGAN, VR_SIOUX, VR_JERRY, VR_CALAVERA, VR_DISCO, VR_ESKIMO, VR_HUSTLER,
	VR_PICKUP, VR_JEEP,
	VR_IMP_LADY_4, VR_IMP_LADY_5, VR_IMP_LADY_6, VR_IMP_LADY_7,
};

static BOOLEAN IsImpSlot( ProfileID profile )
{
	return( profile == VR_IMP_LADY_4 || profile == VR_IMP_LADY_5 || profile == VR_IMP_LADY_6 || profile == VR_IMP_LADY_7 );
}
#define VR_NUM_PROFILES_OF_ITS_OWN	( sizeof( gVRProfiles ) / sizeof( gVRProfiles[0] ) )

// A few of the old slots, checked against 1.13's names for them: if 1.13 renumbers
// its cast, the conversion of old maps must be looked at again.
static_assert( VR_TNT == DEVIN + VR_PROFILE_SHIFT, "V:R's TNT is not at Devin's old slot plus the shift" );
static_assert( VR_NATSUKO == FATHER + VR_PROFILE_SHIFT, "V:R's Natsuko is not at Father Walker's old slot plus the shift" );
static_assert( VR_BABYFACE == DARREL + VR_PROFILE_SHIFT, "V:R's Babyface is not at Darrel's old slot plus the shift" );
static_assert( VR_DICK == DARYL + VR_PROFILE_SHIFT, "V:R's Dick is not at Daryl's old slot plus the shift" );
static_assert( VR_IGGY == IGGY, "V:R's Iggy is not 1.13's Iggy" );
static_assert( VR_BUBBA == BUBBA, "V:R's Bubba is not 1.13's Bubba" );
static_assert( VR_JOEY == JOEY, "V:R's Joey is not 1.13's Joey" );
static_assert( VR_GORDON == GORDON, "V:R's Gordon is not 1.13's Gordon" );
static_assert( VR_DARREL == DARREL, "V:R's Darrel is not 1.13's Darrel" );
static_assert( VR_PACOS == PACOS, "V:R's Pacos is not 1.13's Pacos" );

// The characters merged with 1.13's: the slot each had in the old executable and
// in V:R's maps, and the 1.13 number he has now.
static const struct { ProfileID oldSlot; ProfileID now; } gMergedWith113[] =
{
	{ 140, VR_IGGY }, { 101, VR_BUBBA }, { 71, VR_JOEY }, { 72, VR_GORDON }, { 84, VR_DARREL }, { 90, VR_PACOS },
};
static_assert( VR_FIRST_FREE_PROFILE <= NUM_PROFILES, "NUM_PROFILES is too small for V:R's characters" );
static_assert( VR_NUM_PROFILES == NUM_PROFILES, "VR_NUM_PROFILES (Vengeance/VRProfileID.h) and NUM_PROFILES disagree" );

BOOLEAN VRIsVRProfile( ProfileID profile )
{
	for ( UINT32 i = 0; i < VR_NUM_PROFILES_OF_ITS_OWN; ++i )
	{
		if ( gVRProfiles[i] == profile )
			return( TRUE );
	}
	return( FALSE );
}

ProfileID VROldSlot( ProfileID profile )
{
	for ( UINT32 i = 0; i < sizeof( gMergedWith113 ) / sizeof( gMergedWith113[0] ); ++i )
	{
		if ( gMergedWith113[i].now == profile )
			return( gMergedWith113[i].oldSlot );
	}

	if ( profile >= VR_PROFILE_SHIFT )
		return( (ProfileID)( profile - VR_PROFILE_SHIFT ) );

	return( profile );
}

ProfileID VRProfileFromOldMap( ProfileID profile, FLOAT dMajorMapVersion )
{
	// maps of format 8.0 and later were saved by this code base and use the new numbers
	if ( dMajorMapVersion >= 8.0f )
		return( profile );

	// six went from their old slots to 1.13's numbers for them, not to numbers of V:R's
	for ( UINT32 i = 0; i < sizeof( gMergedWith113 ) / sizeof( gMergedWith113[0] ); ++i )
	{
		if ( gMergedWith113[i].oldSlot == profile )
			return( gMergedWith113[i].now );
	}

	// an old map names a V:R character or vehicle by its old slot
	if ( profile < VR_PROFILE_SHIFT )
	{
		ProfileID moved = (ProfileID)( profile + VR_PROFILE_SHIFT );
		if ( VRIsVRProfile( moved ) && !IsImpSlot( moved ) )
			return( moved );
	}

	return( profile );
}
