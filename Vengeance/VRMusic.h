#ifndef VR_MUSIC_H
#define VR_MUSIC_H

// Credits music, which 1.13 lacks: MUSIC\Credits_NN (.mp3, .ogg or .wav, 00 to 99).
// Without such files the main menu's music goes on. Other V:R tracks use 1.13's own lists.

#include "types.h"

// clear of 1.13's MusicMode and below 128: 1.13 keeps the previous mode in a signed byte
#define VR_MUSIC_CREDITS	100

// after 1.13's lists are read
void VRInitializeMusicLists( void );

// NULL if not a V:R mode, or no track
STR VRSongForMusicMode( UINT8 ubMusicMode );

// the main menu restores its own music
void VRStartCreditsMusic( void );

// V:R's Credits.sti lacks 1.13's developer faces: no clickable spots or blinking eyes
BOOLEAN VRCreditsWithoutDeveloperFaces( void );

#endif
