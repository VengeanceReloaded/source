#ifndef VR_MUSIC_H
#define VR_MUSIC_H

// Music of V:R's own that 1.13's music lists have no place for.
//
// V:R's tracks for the tactical screen, the laptop and the battles carry the numbered
// names 1.13's lists load (MUSIC\Tactical_NN and so on; renamed in V:R's data on
// 13 December 2026, Andrzej: "Rename V:R tracks to work again."), so they need no code.
// What is left is the credits: 1.13 has no credits music, its credits screen keeps
// the main menu's. The old executable played "credits" or "credits B" there, one of
// them at random each time a song starts. Those are MUSIC\Credits_NN now, read like
// 1.13's own lists (.mp3, .ogg or .wav, numbers 00 to 99).
//
// Without any such file the credits keep the main menu's music, as in 1.13.

#include "types.h"

// The music mode of the credits. A number of V:R's own, clear of 1.13's MusicMode
// values (Utils/Music Control.h) and below 128, because 1.13 remembers the previous
// mode in a signed byte.
#define VR_MUSIC_CREDITS	100

// InitializeMusicLists (Utils/Music Control.cpp), after 1.13's lists are read.
void VRInitializeMusicLists( void );

// StartMusicBasedOnMode (Utils/Music Control.cpp), for a mode 1.13 has no case for:
// the file to play, or NULL if the mode is not one of V:R's or has no track.
STR VRSongForMusicMode( UINT8 ubMusicMode );

// The player has chosen Credits on the main menu (Ja2/MainMenuScreen.cpp). The menu
// puts its own music back when it is entered again.
void VRStartCreditsMusic( void );

// The credits screen (Ja2/Credits.cpp) draws V:R's own picture (Interface\Credits.sti),
// on which 1.13's developer faces are not: their clickable spots and blinking eyes
// stay off, as in old V:R (6935ccd). TRUE in V:R.
BOOLEAN VRCreditsWithoutDeveloperFaces( void );

#endif
