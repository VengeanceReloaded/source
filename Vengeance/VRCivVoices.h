#ifndef VR_CIV_VOICES_H
#define VR_CIV_VOICES_H

// The voices of generated soldiers, militia and civilian groups.
// Battle sounds: V:R's sets 101 to 112 by group, or by personality, rank and sex for army and militia.
// Voice taunts: V:R's recordings lie under Voice\, split by rank or named by group; 1.13's layout
// (VoiceTaunts\...) is the fallback. Women of groups with men's voices only use the prison guards'.
// Civilian quotes: groups above 14 use 1.13's CIV<n>.edt, n = 2 * group + 10 (hostile: + 11).

#include "types.h"

class SOLDIERTYPE;

// TacticalCreateSoldier, after 1.13's choice: V:R's set if his team or group has one.
void VRChooseBattleSoundSet( SOLDIERTYPE* pSoldier );

// PlayVoiceTaunt: the folder above his numbered voices, ending in a backslash. FALSE: no V:R recordings.
BOOLEAN VRVoiceTauntFolder( SOLDIERTYPE* pCiv, CHAR8* szFolder );

// PlayVoiceTaunt: 1.13's szName, except after a kill by explosion, for which 1.13 has no shout:
// "KILL_EXPLOSION" if the voice has it, else "KILL". A head blown off keeps its own shout.
const CHAR8* VRVoiceTauntName( const CHAR8* szVoiceFolder, INT32 iTauntType, SOLDIERTYPE* pTarget, const CHAR8* szName );

// TellPlayerAboutNoise: TRUE if the heard text is a taunt's sound file, in 1.13's layout or V:R's; else it
// would be shown as words.
BOOLEAN VRHeardVoiceTaunt( const CHAR8* szName );

// PossiblyStartEnemyTaunt: 1.13 lets only hostile members shout. Some groups also do while friendly, but
// only at their own enemies, or about what happens to themselves.
BOOLEAN VRFriendlyMemberTaunts( SOLDIERTYPE* pCiv, INT32 iTauntType, SOLDIERTYPE* pTarget );

// Shows a recording's words (Voice\VoiceTauntWords.txt) as 1.13 shows a written taunt. pListener NULL: a
// taunt played without a noise. Off: TAUNT_VOICE_SUBTITLES = FALSE in Taunts_Settings.ini.
void VRShowVoiceTauntWords( SOLDIERTYPE* pListener, SOLDIERTYPE* pSpeaker, const CHAR8* szFile );

// For tests: the last words shown, and how many so far.
const CHAR16* VRLastShownVoiceTauntWords( INT32* piCount );

// Written taunts spoken in new voices: <key>.ogg (VRWrittenTauntKey, 8 hex digits) in the voice's folder,
// which counts as recorded once it holds a voice.txt. A line without a recording is shown as words.
// Army: personality from the AI attitude; Voice\Written\Army\<Male|Female>\<Regular|Elite>\<personality>.
// Militia: from rank and slot, as orders switch the attitude;
// Voice\Written\Militia\<Male|Female>\<Green|Regular|Elite>\<personality>.
// Who says which line: VR_TauntPersonalities.txt and VR_MilitiaTaunts.txt in TableData\EnemyTaunts.
// TAUNT_WRITTEN_VOICE_SHARE (default 50): percent of those with V:R's recorded voices who use the new one.

enum { VR_PROFESSIONAL, VR_SMARTMOUTH, VR_BRUTE, VR_HOTSHOT, VR_NUM_PERSONALITIES };
enum { VR_OVER_THEIR_HEAD, VR_CONFIDENT, VR_HEROIC, VR_VENGEFUL, VR_NUM_MILITIA_PERSONALITIES };

// -1 for anyone whose lines do not go by personality.
INT8 VRTauntPersonality( SOLDIERTYPE* pSoldier );
const CHAR8* VRPersonalityName( INT8 bPersonality );

// -1 for anyone but a generated militiaman.
INT8 VRMilitiaPersonality( SOLDIERTYPE* pSoldier );
const CHAR8* VRMilitiaPersonalityName( INT8 bPersonality );

// StartEnemyTaunt: 1 he may say it, 0 it is another personality's or voice's, -1 1.13's choice by attitude.
INT8 VRTauntFitsSpeaker( SOLDIERTYPE* pCiv, const CHAR16* szText );

// For tests: lines in the army's and the militia's table.
INT32 VRTauntPersonalityLines();
INT32 VRMilitiaTauntLines();

// TRUE, and his folder, if he speaks with a new voice.
BOOLEAN VRWrittenTauntVoice( SOLDIERTYPE* pSoldier, CHAR8* szFolder );

// StartEnemyTaunt: TRUE if 1.13 should choose him a written taunt although voice taunts are on.
BOOLEAN VRSpeaksWrittenTaunts( SOLDIERTYPE* pSoldier );

// FNV-1a over the letters and digits in lower case.
UINT32 VRWrittenTauntKey( const CHAR16* szText );

// StartEnemyTaunt: says it as a noise the squad hears. FALSE if not recorded; 1.13 then shows the words.
BOOLEAN VRSayWrittenTaunt( SOLDIERTYPE* pCiv, const CHAR16* szText );

// The last voice taunt a merc heard, and how many so far.
const CHAR8* VRLastHeardVoiceTaunt( INT32* piCount );

// DetermineCivQuoteEntry: TRUE if V:R has a quote file for him where 1.13 has none.
BOOLEAN VRCivQuoteFile( SOLDIERTYPE* pCiv, UINT16* pusQuoteFile );

// Files 86 and 87 for workers of an oil rig (VRForemen.h), else 1.13's.
UINT16 VRMinersQuoteFile( UINT16 usQuoteFile );

#endif
