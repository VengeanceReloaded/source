#ifndef VR_PROFILE_OPINIONS_H
#define VR_PROFILE_OPINIONS_H

// Saves only the non-empty rows of the dynamic opinion tables; in full they would take 25 MB with
// 1000 profiles. Per profile: UINT16 row count, then per row the other profile (ProfileID),
// OPINION_FLAGMASKS_NUMBER flag masks (UINT32) and the long-term opinion (INT8).

#include "types.h"
#include "FileMan.h"
#include <vector>

class MERCPROFILESTRUCT;

void VRAppendProfileOpinions( std::vector<UINT8>& buffer, const MERCPROFILESTRUCT* pProfile );
BOOLEAN VRLoadProfileOpinions( HWFILE hFile, MERCPROFILESTRUCT* pProfile );
BOOLEAN VRLoadProfileOpinions( CHAR8** ppBuffer, MERCPROFILESTRUCT* pProfile );

#endif
