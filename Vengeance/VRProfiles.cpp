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

// The sector of the map being read, from its file name ("O3.dat", "i10_b1.dat"); 0 when unknown.
static INT32 giMapColumn = 0;
static INT32 giMapRow = 0;

void VRMapBeingLoaded( const char* szFileName )
{
	giMapColumn = 0;
	giMapRow = 0;

	if ( !szFileName )
		return;

	// the name without its folders
	const char* szName = szFileName;
	for ( const char* sz = szFileName; *sz; ++sz )
	{
		if ( *sz == '\\' || *sz == '/' )
			szName = sz + 1;
	}

	const char cRow = (char)( ( szName[0] >= 'a' && szName[0] <= 'z' ) ? szName[0] - 'a' + 'A' : szName[0] );
	if ( cRow < 'A' || cRow > 'P' )
		return;

	INT32 iColumn = 0;
	const char* sz = szName + 1;
	while ( *sz >= '0' && *sz <= '9' )
		iColumn = iColumn * 10 + ( *sz++ - '0' );

	// "O3.dat" and "O3_a.dat" are O3; a name that goes on otherwise is not a sector's map
	if ( iColumn < 1 || iColumn > 16 || ( *sz != '.' && *sz != '_' && *sz != '\0' ) )
		return;

	giMapColumn = iColumn;
	giMapRow = cRow - 'A' + 1;
}

// The three old slots that mean a boss of V:R's in his home map and one of Kingpin's hitmen elsewhere.
static const struct { ProfileID oldSlot; ProfileID boss; INT32 iHomeColumn; INT32 iHomeRow; } gBossOrHitman[] =
{
	{ 140, VR_IGGY,   3, 15 },	// O3; elsewhere Jim
	{ 141, VR_MORRIS, 10, 9 },	// I10; elsewhere Jack
	{ 143, VR_AYALA,  9, 1 },	// A9; elsewhere Ray
};

ProfileID VRProfileFromOldMap( ProfileID profile, FLOAT dMajorMapVersion )
{
	// maps of format 8.0 and later were saved by this code base and use the new numbers
	if ( dMajorMapVersion >= 8.0f )
		return( profile );

	for ( UINT32 i = 0; i < sizeof( gBossOrHitman ) / sizeof( gBossOrHitman[0] ); ++i )
	{
		if ( gBossOrHitman[i].oldSlot == profile )
		{
			// a map whose sector is not known is read as before: the boss
			if ( giMapColumn == 0 || ( giMapColumn == gBossOrHitman[i].iHomeColumn && giMapRow == gBossOrHitman[i].iHomeRow ) )
				return( gBossOrHitman[i].boss );
			return( profile );
		}
	}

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
