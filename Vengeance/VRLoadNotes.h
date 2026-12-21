#ifndef VR_LOAD_NOTES_H
#define VR_LOAD_NOTES_H

// Where the load of a saved game stands, and why it failed. 1.13's loader tells the player only that
// the load failed; its reasons go to the debug output, which a release build does not write. The test
// driver writes these notes to its log (VRTest.cpp, VROldSaveTest.cpp).

#include "types.h"
#include <string>

void VRNoteLoadBegins( void );					// LoadSavedGame: the file is in memory
void VRNoteLoadStep( const CHAR16* szStep );	// ReportLoadProgress: the progress bar's next step
void VRNoteLoadIsOver( void );					// LoadSavedGame: everything is read and resolved

// Makes the load fail (gfBufferLoadFailed) and notes why, for V:R's readers of old saves.
void VRLoadFails( const CHAR8* szWhy );

BOOLEAN VRLoadIsUnfinished( void );	// a load has begun and not come to its end: it is running, or it failed
UINT32 VRLoadsFinished( void );		// how many have come to their end
std::string VRDescribeLoad( void );	// its last step, and the last read that failed, if one did

// Every step of the last load with the place in the file where its first read began (-1: it read
// nothing by itself). For an old V:R save compare with tools/oldsave_reader.py.
void VRReportLoadSteps( void ( *Line )( const CHAR8* szStep, INT32 iStart ) );

#endif
