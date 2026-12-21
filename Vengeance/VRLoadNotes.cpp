// Where the load of a saved game stands, and why it failed (VRLoadNotes.h).

#include "VRLoadNotes.h"
#include "BufferMan.h"
#include <cstdio>
#include <vector>

static BOOLEAN gfUnfinished = FALSE;
static UINT32 guiFinished = 0;
static std::string gStep;

struct VRLoadStep { std::string name; INT32 iStart; };
static std::vector<VRLoadStep> gSteps;

// The step before a new one: where its first read began is known now.
static void CloseStep( void )
{
	if ( !gSteps.empty() && gSteps.back().iStart < 0 )
		gSteps.back().iStart = giBufferNextReadAt;
}

void VRNoteLoadBegins( void )
{
	gfUnfinished = TRUE;
	gStep = "the header and the game options";
	gszBufferLoadFailedAt = NULL;
	giBufferLoadFailedOffset = 0;
	gSteps.clear();
	giBufferNextReadAt = 0;
}

void VRNoteLoadStep( const CHAR16* szStep )
{
	gStep.clear();
	for ( ; szStep && *szStep; ++szStep )
		gStep += ( *szStep < 128 ) ? (char)*szStep : '?';

	CloseStep();
	const VRLoadStep step = { gStep, -1 };
	gSteps.push_back( step );
	giBufferNextReadAt = -1;
}

void VRReportLoadSteps( void ( *Line )( const CHAR8* szStep, INT32 iStart ) )
{
	CloseStep();
	for ( size_t i = 0; i < gSteps.size(); ++i )
		Line( gSteps[ i ].name.c_str(), gSteps[ i ].iStart );
}

void VRNoteLoadIsOver( void )
{
	gfUnfinished = FALSE;
	++guiFinished;
}

void VRLoadFails( const CHAR8* szWhy )
{
	// a read that ran past the end has noted itself, with its place in the file
	if ( !gfBufferLoadFailed )
	{
		gszBufferLoadFailedAt = szWhy;
		giBufferLoadFailedOffset = -1;
	}
	gfBufferLoadFailed = TRUE;
}

BOOLEAN VRLoadIsUnfinished( void )
{
	return( gfUnfinished );
}

UINT32 VRLoadsFinished( void )
{
	return( guiFinished );
}

std::string VRDescribeLoad( void )
{
	std::string text = "last step \"" + gStep + "\"";
	if ( gszBufferLoadFailedAt )
	{
		text += ", failed at \"";
		text += gszBufferLoadFailedAt;
		text += "\"";
		if ( giBufferLoadFailedOffset >= 0 )
		{
			char szPlace[ 64 ];
			sprintf( szPlace, ", byte %d of %d", giBufferLoadFailedOffset, giLoadBufferSize );
			text += szPlace;
		}
	}
	return( text );
}
