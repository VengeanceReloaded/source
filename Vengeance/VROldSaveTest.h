#ifndef VR_OLD_SAVE_TEST_H
#define VR_OLD_SAVE_TEST_H

// The test step "oldsave" (VRTest.h): campaigns saved in old V:R (VROldSave.h).
//
//   oldsave copy <file> <slot>     copy oldsaves\<file> (a folder of the test install, kept out of
//                                  git; the originals are in C:\Vengeance\backups) into save slot
//                                  <slot> (1 to 18, numbered as "saveslot" numbers them) of the
//                                  profile the game runs with. Do it before the load screen opens:
//                                  the screen looks at its slots when it opens.
//   oldsave header <slot>          write to the log what the load screen reads from that slot's
//                                  header (day, time, sector, mercs, money, difficulty, whether a
//                                  sector was loaded) and whether the game would load it or why not

//   oldsave version <slot> <1.13 version> <V:R version>
//                                  rewrite the versions in the header of a save copied into the slot,
//                                  to see how the game refuses saves it cannot load
//   oldsave enter <column> <row> <level>
//                                  on the strategic map: load that sector, as its "enter sector"
//                                  button does; then SPACE goes to the tactical screen
//   oldsave report                 after a loaded old save: where each block that V:R's readers read
//                                  began, and what came across: the day and money, every member of
//                                  the player's team (slot, profile, life, assignment, sector,
//                                  insertion, squad, items), the quests begun and facts set, the
//                                  number of emails, the travel groups, the militia, the enemies
//                                  stationed, and the game options; in a loaded sector also where
//                                  the team stands and what lies there

typedef void ( *VROldSaveLog )( const char* format, ... );
void VROldSaveTest( const char* szLine, VROldSaveLog Log );

#endif
