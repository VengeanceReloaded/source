#ifndef VR_SNITCH_LINES_H
#define VR_SNITCH_LINES_H

// A snitch's report, in up to three parts: merc's name, line, second merc's name (line 4 only).
// Differs from 1.13: up to ten variants a line, picked at random: variant N of line L is record
// L + (N-1) * 10 of MERCEDT\SNITCH\VVV.EDT and SPEECH\SNITCH\VVV_LLL_N.ogg (VVV voice set, LLL line).
// The second name comes from NAMES_ALT (sentence-end intonation), else NAMES. No pause between parts.

#include "types.h"
#include "soundman.h"
#include "faces.h"

#define VR_SNITCH_LINE_TYPES		10		// lines in one block of the text file
#define VR_SNITCH_LINE_VARIANTS		10		// blocks: the line and nine variants
#define VR_SNITCH_PARTS_OVERLAP_MS	50		// a part starts this long before the previous one ends

// iDataSize: bytes in a record. Returns the variant: 0 the line itself, 1 to 9.
// Skips a variant without a recording if the line has one, so text and voice match.
UINT8 VRSnitchLoadLine( UINT32 usVoiceSet, UINT16 usQuoteNum, UINT32 iDataSize, STR16 zDialogueText );

void VRSnitchLineSoundFile( UINT32 usVoiceSet, UINT16 usQuoteNum, UINT8 ubVariant, CHAR8* zFile );

// NAMES_ALT, else NAMES.
void VRSnitchSecondNameSoundFile( UINT32 usVoiceSet, UINT16 usTargetProfile, CHAR8* zFile );

// For Tactical/GAP.cpp and Faces.cpp. ubPart counts from 0. Notes when the next part is due.
UINT32 VRPlaySnitchPart( CHAR8* zSoundFile, SOUNDPARMS* pParms, UINT8 ubPart, UINT8 ubParts );
// Next part, with 1.13's speech volume and mouth gaps.
UINT32 VRPlaySnitchNextPart( CHAR8* zSoundFile, AudioGapList* pGapList );
// TRUE once the part has run its length, less the overlap if another follows.
BOOLEAN VRSnitchPartTimeIsUp( void );

// --- for tests
typedef void (*VRSnitchLog)( const char* format, ... );
void VRSnitchSetLog( VRSnitchLog Log );
// table                            variants of every snitch voice set and line
// pick <voice> <line> <times>      count the variants picked
// say <merc> <voice> <line> <target> [<target2>]   speak a report with that voice set
void VRSnitchTest( const char* szArgs, VRSnitchLog Log );

#endif
