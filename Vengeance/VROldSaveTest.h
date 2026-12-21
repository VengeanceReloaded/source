#ifndef VR_OLD_SAVE_TEST_H
#define VR_OLD_SAVE_TEST_H

// Test step "oldsave": campaigns saved in old V:R (VROldSave.h).
//   oldsave copy <file> <slot>     copy oldsaves\<file> into save slot 1 to 18; do it before the
//                                  load screen opens, which reads its slots then
//   oldsave header <slot>          what the load screen reads, and whether the save would load

//   oldsave version <slot> <1.13 version> <V:R version>   rewrite the versions, to see refusals
//   oldsave enter <column> <row> <level>   on the strategic map: load that sector; then press SPACE
//   oldsave report                 after a load: where each block began and what came across

typedef void ( *VROldSaveLog )( const char* format, ... );
void VROldSaveTest( const char* szLine, VROldSaveLog Log );

#endif
