#ifndef VR_FILES_H
#define VR_FILES_H

// V:R's entries in the laptop's Files program: seven MIA reports, handed over when the food route quest
// starts. File numbers 7 to 13; 1.13 uses 0 to 6 and 100 to 199. Their texts follow the six wanted men's
// in BinaryData\Files.edt.

#include "types.h"

#define VR_FILE_MIA_FIRST	7
#define VR_FILE_MIA_COUNT	7

BOOLEAN VRIsOwnFile( INT32 iFileCode );

// name in the list of files
STR16 VRFileSender( INT32 iFileCode );

// first text record in Files.edt, and how many
UINT32 VRFileFirstRecord( INT32 iFileCode );
UINT32 VRFileRecordCount( INT32 iFileCode );

// Whose big face a file shows. pusUsualProfiles is 1.13's table, read at the file number plus one.
UINT16 VRFilePictureProfile( INT32 iFileCode, const UINT16* pusUsualProfiles );

// Carmen's files, only for V:R's wanted men: Slay, Morris, the Dentist, Mendax (keep in step with
// VRSpecialEnemies.cpp). Always TRUE: skips 1.13's loop.
BOOLEAN VRAddWantedMenFiles( void );

void VRAddMIAFiles( void );

#endif
