#include "VRMusic.h"
#include "Music Control.h"
#include "FileMan.h"
#include "random.h"
#include <stdio.h>
#include <string>
#include <vector>

static std::vector<std::string> gVRCreditsSongs;

void VRInitializeMusicLists( void )
{
	gVRCreditsSongs.clear();

	for ( UINT32 i = 0; i < 100; ++i )
	{
		CHAR8 zName[64];
		CHAR8 zFile[64];

		sprintf( zName, "MUSIC\\Credits_%02d", i );
		if ( SoundFileExists( zName, zFile ) )
		{
			gVRCreditsSongs.push_back( zFile );
		}
	}
}

STR VRSongForMusicMode( UINT8 ubMusicMode )
{
	if ( ubMusicMode != VR_MUSIC_CREDITS || gVRCreditsSongs.empty() )
	{
		return NULL;
	}

	// One of them at random each time a song starts, as the old executable chose.
	return const_cast<STR>( gVRCreditsSongs[ Random( (UINT32)gVRCreditsSongs.size() ) ].c_str() );
}

BOOLEAN VRCreditsWithoutDeveloperFaces( void )
{
	return( TRUE );
}

void VRStartCreditsMusic( void )
{
	if ( !gVRCreditsSongs.empty() )
	{
		SetMusicMode( VR_MUSIC_CREDITS );
	}
}
