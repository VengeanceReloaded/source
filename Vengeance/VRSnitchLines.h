#ifndef VR_SNITCH_LINES_H
#define VR_SNITCH_LINES_H

// A snitch's report as old V:R had it (Andrzej, 13 December 2026: "Reintroduce snitching
// lines and variants."; completeness check L47 and L48, old commits 08a25cf, c2f2c77,
// d0a4c6f and 00bbd43).
//
// A report is spoken in up to three parts, one after the other: the name of the merc it is
// about, the line, and the name of a second merc (only line 4, "annoyed about $MERCNICK2$",
// has one). 1.13 has one text and one recording for each line and one set of names.
//
// Variants. Each line may have up to ten variants. Variant N (2 to 10) of line L has its
// text at record L + (N-1) * 10 of the snitch's MERCEDT\SNITCH\VVV.EDT and its recording in
// SPEECH\SNITCH\VVV_LLL_N.ogg (VVV the voice set, LLL the line). The variants are counted from
// the first one up to the first that has no text, and one of them is picked at random.
//
// Second name. The name of the second merc is spoken from SPEECH\SNITCH\NAMES_ALT\VVV_PPP
// (PPP his profile), recorded with the intonation of the end of a sentence; without one
// there, from NAMES\VVV_PPP as the first name.
//
// No gap. 1.13 starts the next part when it notices that the previous one has stopped
// playing, which leaves an audible pause. V:R starts it when the previous part's length has
// run out, 50 ms before its end, so that the parts run into each other.

#include "types.h"
#include "soundman.h"
#include "faces.h"

#define VR_SNITCH_LINE_TYPES		10		// lines in one block of a snitch's text file
#define VR_SNITCH_LINE_VARIANTS		10		// blocks: the line and nine variants
#define VR_SNITCH_PARTS_OVERLAP_MS	50		// a part starts this long before the previous one ends

// Loads the text of a snitch's line into zDialogueText (iDataSize bytes, the size of a record)
// and returns the variant picked: 0 for the line itself, 1 to 9 for the variants.
// A variant whose recording is missing while the line's own exists is not picked, so text and
// voice always belong together.
UINT8 VRSnitchLoadLine( UINT32 usVoiceSet, UINT16 usQuoteNum, UINT32 iDataSize, STR16 zDialogueText );

// The recording of a snitch's line, or of one of its variants: zFile gets the file name
// (with ending). Falls back to the line's own recording if the variant has none.
void VRSnitchLineSoundFile( UINT32 usVoiceSet, UINT16 usQuoteNum, UINT8 ubVariant, CHAR8* zFile );

// The recording of the second merc's name in a report: NAMES_ALT, else NAMES.
void VRSnitchSecondNameSoundFile( UINT32 usVoiceSet, UINT16 usTargetProfile, CHAR8* zFile );

// The parts of a report (hooks in Tactical/GAP.cpp and Tactical/Faces.cpp).
// Plays a part and notes when the next one is due: ubPart counts from 0, ubParts is how many there are.
UINT32 VRPlaySnitchPart( CHAR8* zSoundFile, SOUNDPARMS* pParms, UINT8 ubPart, UINT8 ubParts );
// Plays the next part of the report as 1.13 did (speech volume, its gaps for the face's mouth) and notes when the one after is due.
UINT32 VRPlaySnitchNextPart( CHAR8* zSoundFile, AudioGapList* pGapList );
// TRUE once the part playing now has run its length (less the overlap if another part follows).
BOOLEAN VRSnitchPartTimeIsUp( void );

// ---- for tests (VRTest.h: the step snitch)
typedef void (*VRSnitchLog)( const char* format, ... );
// While set, every report writes what it picked, and every part when it started and how long it is.
void VRSnitchSetLog( VRSnitchLog Log );
// The step's words after "snitch":
//   table                                   for every snitch voice set and line, the variants with their text and recording
//   pick <voice> <line> <times>             pick the line that many times and count the variants
//   say <merc> <voice> <line> <target> [<target2>]
//                                           the merc (a profile on the team) speaks the report with the voice set for
//                                           this run; the log then says what was picked and when each part started
void VRSnitchTest( const char* szArgs, VRSnitchLog Log );

#endif
