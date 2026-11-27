#ifndef VR_EXTENDED_PANELS_H
#define VR_EXTENDED_PANELS_H

// Extended panels (anv, V:R): more about the selected merc, written into the free
// space of the tactical team panel between the last merc's slot and the radar map.
//
// What is shown is laid out by Extended_Panels.INI: up to 32 panels (columns) of
// rows, each row a fact about the merc (his record, his traits, his contract, a
// stat) or a text of the file's own; colours mark a value as awesome, great,
// normal, poor or awful by thresholds from the same file. [General Settings]
// PRESET_FILE can name another file (ExtendedPanels/Preset_1.INI and so on) that
// holds the layout instead.
//
// How many panels fit is worked out from the team panel, not from the screen: the
// tactical interface is 640, 800 or 1024 pixels wide whatever the resolution, a
// merc's slot takes 83 of them and the radar map 135. With V:R's settings that is
// two panels for a squad of six and one for a squad of eight at 1024, one for a
// squad of six at 800, and none elsewhere.
//
// It is drawn when the team panel is drawn in full, for the selected merc, on the
// player's turn.
//
// This is a rewrite of the old executable's code with the same settings files.
// The file is read once, into numbers; nothing is looked up by name while
// drawing, nothing is allocated, and every text has a bounded length.
//
// Different from the old executable, on purpose:
//   - Thresholds are read where the settings file has them. The old code looked
//     for the battles thresholds in [Assists Tresholds], for the level thresholds
//     in [Achievements Tresholds] and for all four hit percentage thresholds under
//     one key that the file does not have, so those three always had the built-in
//     values. Now [Battles Tresholds], [Level Tresholds] and the four keys of
//     [Hit Percentage Tresholds] count.
//   - The hit percentage is coloured by its own thresholds; the old code used
//     those of the achievements.
//   - "Battles" is fights fought plus fights resolved automatically, as in the
//     personnel file; the old code added the fights fought twice.
//   - Kills are totalled as the personnel file totals them today (zombies count).
//   - A panel's width leaves the right margin free; the old code took the left
//     margin off twice and never used the right one for the width.
//   - A row that would not fit inside the team panel is left out.
//   - A merc with more traits than the layout has rows for gets "More..." in the
//     last of them, as before, and the list stops there; the old code went on
//     writing past the end of its four entries.
//   - The labels "Shots fired" and "Successful hits" are taken from the personnel
//     file's texts up to the number's place, whatever the language; the old code
//     cut off the last four letters.

#include "types.h"

class SOLDIERTYPE;

// VRLoadExternalOptions: reads Extended_Panels.INI (and the preset it names).
void VRLoadExtendedPanels( void );

// RenderTEAMPanel (Tactical/Interface Panels.cpp), after a merc's name has been
// written, the save buffer being the font's destination: draws the panels if this
// is the selected merc and it is the player's turn.
void VRDrawExtendedPanels( SOLDIERTYPE* pSoldier );

// For a test: the layout as it was read and how many panels fit now, and for one
// merc every row with its label, value and colours. Each call writes one line
// through pfnLine.
void VRDescribeExtendedPanels( SOLDIERTYPE* pSoldier, void (*pfnLine)( const char* szLine ) );

#endif
