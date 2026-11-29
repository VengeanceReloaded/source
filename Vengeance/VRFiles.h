#ifndef VR_FILES_H
#define VR_FILES_H

// V:R's own entries in the laptop's Files program.
//
// The MIA files: seven reports about people missing in action (Conrad, Frazzler,
// Fish, Bubba, Iggy, Joey, Miguel), supplied "by the Agency" when the food route
// quest starts. They are laid out like the six files about wanted men that the
// original game has: a picture with text beside and below it, twelve records of
// BinaryData\Files.edt each, following straight after those six.
//
// Their file numbers, 7 to 13, are the old executable's. 1.13 itself uses 0 to 6
// and 100 to 199 (its text-only "additional files", which cannot show a picture).
// In the list of files each is called "MIA #1" to "MIA #7", in every language, as
// the old executable had it.
//
// Also here: whose picture a file shows. Two of the six wanted men of V:R's story
// (the Dentist and Mendax) sat in the slots of 1.13's T-Rex and Elgin and have
// numbers of their own now (VRProfiles.h); their files show their faces, not
// those of the 1.13 characters who have the slots back.
//
// Different from the old executable: nothing. (Its tables for these files were
// one entry too long and one too short; neither mattered, and neither is copied.)

#include "types.h"

#define VR_FILE_MIA_FIRST	7
#define VR_FILE_MIA_COUNT	7

// TRUE if this file number is one of V:R's own.
BOOLEAN VRIsOwnFile( INT32 iFileCode );

// DisplayFilesList (Laptop/files.cpp): what the list of files calls one of V:R's
// files.
STR16 VRFileSender( INT32 iFileCode );

// HandleSpecialTerroristFile (the same file), for one of V:R's files: the first
// record of its text in Files.edt, and how many records it has.
UINT32 VRFileFirstRecord( INT32 iFileCode );
UINT32 VRFileRecordCount( INT32 iFileCode );

// The same function, for every file with a picture: the profile whose big face
// is shown. pusUsualProfiles is 1.13's table, which it reads at the file number
// plus one.
UINT16 VRFilePictureProfile( INT32 iFileCode, const UINT16* pusUsualProfiles );

// NPC_ACTION_DECIDE_ACTIVE_TERRORISTS (Tactical/Interface Dialogue.cpp), with which
// Carmen hands over the files on the wanted men: 1.13 adds all six. V:R adds those
// of its own wanted men, so that the laptop shows who is wanted and nobody else
// (Andrzej, 29 November 2026: "they have to be synced"): Slay, Morris, the Dentist
// and Mendax, the four of V:R's list (VRSpecialEnemies.cpp; keep the two in step).
// The files on MOM and the Impostor stay in Files.edt, unused. Always TRUE: 1.13's
// loop is not run.
BOOLEAN VRAddWantedMenFiles( void );

// InternalStartQuest (Strategic/Quests.cpp), through VRStory: the MIA files are
// put into the laptop.
void VRAddMIAFiles( void );

#endif
