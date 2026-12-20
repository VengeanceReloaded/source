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

typedef void ( *VROldSaveLog )( const char* format, ... );
void VROldSaveTest( const char* szLine, VROldSaveLog Log );

#endif
