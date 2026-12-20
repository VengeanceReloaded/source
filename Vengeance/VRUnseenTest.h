#ifndef VR_UNSEEN_TEST_H
#define VR_UNSEEN_TEST_H

// The test step "unseen" (VRTest.h): 1.13's features that reach V:R but that nobody had seen running in it (Andrzej,
// 19 December 2026: "We need to focus on finishing the promised 1.13 port."): disease, sandstorm and snow, mercs'
// opinions of each other, driving in a battle, shields, traps and mines in use, turncoats, hacking a computer, gear
// templates, fortifying by plan. docs/113-features-survey.md names them. Nothing here runs outside a test.

typedef void ( *VRUnseenLog )( const char* format, ... );

void VRUnseenTest( const char* szLine, VRUnseenLog Log );

#endif
