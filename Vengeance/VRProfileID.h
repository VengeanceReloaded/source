#ifndef VR_PROFILE_ID_H
#define VR_PROFILE_ID_H

// ProfileID: the type of a merc profile number.
//
// 1.13 keeps profile numbers in single bytes, which caps the game at 255 profiles.
// V:R needs more. The widening is done in two stages:
//
//   1. Every variable, field, parameter and return value that carries a profile
//      number is declared as ProfileID instead of UINT8. While ProfileID is still
//      one byte this changes nothing in the built game or in its save files.
//   2. ProfileID becomes two bytes. That changes save layouts and file formats
//      and is done separately, with a V:R save version.
//
// Stage 1 is driven by the compiler: building with VR_PROFILEID_ANALYSIS makes
// ProfileID two bytes and turns the "possible loss of data" warning back on, so
// every place where a profile number still flows into a byte is reported. See
// Vengeance/tools/profileid_analysis.cmd. That build is for the report only; its
// executable must not be used.

#ifdef VR_PROFILEID_ANALYSIS
typedef unsigned short	ProfileID;
#else
typedef unsigned char	ProfileID;
#endif

#endif
