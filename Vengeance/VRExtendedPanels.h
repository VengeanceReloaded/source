#ifndef VR_EXTENDED_PANELS_H
#define VR_EXTENDED_PANELS_H

// Extended panels: more about the selected merc, in the free space of the tactical team panel between
// the last slot and the radar map. Layout and colour thresholds come from Extended_Panels.INI or the
// PRESET_FILE it names. How many panels fit depends on the interface width (640, 800 or 1024), not on
// the resolution. Unlike old V:R, all thresholds are read from the sections and keys the file has.

#include "types.h"

class SOLDIERTYPE;

// Extended_Panels.INI and its preset
void VRLoadExtendedPanels( void );

// RenderTEAMPanel, after a merc's name; the font's destination must be the save buffer.
void VRDrawExtendedPanels( SOLDIERTYPE* pSoldier );

// For tests: the layout, how many panels fit, and a merc's rows, one line per call of pfnLine.
void VRDescribeExtendedPanels( SOLDIERTYPE* pSoldier, void (*pfnLine)( const char* szLine ) );

#endif
