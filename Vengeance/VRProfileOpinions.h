#ifndef VR_PROFILE_OPINIONS_H
#define VR_PROFILE_OPINIONS_H

// Saving the dynamic opinion tables of a merc profile.
//
// Every profile has a table with one row per other profile
// (MERCPROFILESTRUCT::usDynamicOpinionFlagmask and sDynamicOpinionLongTerm). 1.13
// writes these tables to the save in full, which is 25 bytes for every pair of
// profiles: 1.6 MB with 255 profiles, 25 MB with V:R's 1000.
//
// V:R writes only the rows that hold something. Most pairs never do: opinions only
// arise between characters who have met, and unused profile numbers have none at
// all. A new game stores two bytes per profile.
//
// Format, per profile: UINT16 number of rows, then for each row the other profile's
// number (ProfileID), the OPINION_FLAGMASKS_NUMBER flag masks (UINT32 each) and the
// long-term opinion (INT8).
//
// In memory the tables are unchanged, so nothing that uses them had to change.

#include "types.h"
#include "FileMan.h"

class MERCPROFILESTRUCT;

BOOLEAN VRSaveProfileOpinions( HWFILE hFile, const MERCPROFILESTRUCT* pProfile );
BOOLEAN VRLoadProfileOpinions( HWFILE hFile, MERCPROFILESTRUCT* pProfile );
BOOLEAN VRLoadProfileOpinions( CHAR8** ppBuffer, MERCPROFILESTRUCT* pProfile );

#endif
