#ifndef VR_LOAD_NOTES_H
#define VR_LOAD_NOTES_H

// Where the load of a saved game stands, and why it failed: 1.13's reasons go to the debug output,
// which a release build does not write.

#include "types.h"
#include <string>

void VRNoteLoadBegins( void );					// the file is in memory
void VRNoteLoadStep( const CHAR16* szStep );	// the progress bar's next step
void VRNoteLoadIsOver( void );					// everything read and resolved

// Fails the load (gfBufferLoadFailed); for V:R's readers of old saves.
void VRLoadFails( const CHAR8* szWhy );

BOOLEAN VRLoadIsUnfinished( void );	// running, or failed
UINT32 VRLoadsFinished( void );
std::string VRDescribeLoad( void );	// last step, and the last failed read

// Every step of the last load and where in the file its first read began (-1: read nothing).
void VRReportLoadSteps( void ( *Line )( const CHAR8* szStep, INT32 iStart ) );

#endif
