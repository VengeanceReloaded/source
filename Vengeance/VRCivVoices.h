#ifndef VR_CIV_VOICES_H
#define VR_CIV_VOICES_H

// The voices of V:R's generated people: soldiers, militia and the members of
// civilian groups who have no profile.
//
// Battle sounds (BattleSnds\bad<set>_*): grunts, curses, death cries. 1.13 gives a
//   man one of the sets 0 to 5 and a woman one of 6 to 11. V:R has recorded sets
//   of its own, 101 to 112, for the militia and for seven civilian groups, and the
//   old executable handed them out when a soldier was created. So does
//   VRChooseBattleSoundSet. Two things differ from the old executable: a child
//   keeps 1.13's set (children's files are named kid<set>, so the old code left a
//   child of these groups mute), and a woman of a group V:R has recorded only men
//   for takes the set of the prison's women guards (111; the old code gave her
//   the men's). Andrzej, 5 Dec 2026.
//   1.13 counts the recordings of each set in a table that had room for 8 sets,
//   fewer than the 12 it hands out itself; the table now holds every set a
//   soldier can have (Tactical/Soldier Control.cpp).
//   1.13 has since named the death cry "dying" where the old executable looked
//   for "die"; V:R's files are renamed by the data conversion.
//
// Voice taunts: what they shout in a fight. 1.13 looks for the recordings in
//   VoiceTaunts\Army, VoiceTaunts\Militia or VoiceTaunts\Civgroup<number>, then in
//   Male or Female, then in a numbered folder for each voice. V:R's recordings
//   came first and lie differently, under Voice: the army and the militia are
//   split by rank as well (Voice\Army\Male\Elite\01), and a civilian group has a
//   folder with its name and, for most groups, men's voices only
//   (Voice\Kingpin\01). VRVoiceTauntFolder names V:R's folder. Where V:R has no
//   recording, 1.13's own layout is still looked at, so new recordings can follow
//   1.13's rules. One thing differs from the old executable: a woman of a group
//   that has men's voices only shouts with the voice of the prison's women guards
//   (Voice\Warden\Female), not with a man's voice.
//   Who taunts: 1.13 lets any member of a civilian group shout once he is
//   hostile. The old executable had a list of groups whose members shouted
//   whether hostile or not; those groups shout while friendly too, but only at
//   their own enemies (VRFriendlyMemberTaunts).
//   A taunt has no written words: with voice taunts on, 1.13 (and the old
//   executable) plays the recording instead of a written taunt. With
//   TAUNT_MAKE_NOISE the recording travels as a noise named after its file, and the
//   merc who hears it plays it; the name must be recognised as a file for that
//   (VRHeardVoiceTaunt), or it is shown as the words.
//
// Civilian quotes (NPCData\CIV<number>.edt): what a civilian says when clicked on.
//   For a group above the fourteen of the original game 1.13 takes the number
//   from the group: twice the group number plus 10 while the group is friendly,
//   plus 11 when it is hostile. V:R's groups follow that rule with their new
//   numbers (CIV272.edt and CIV273.edt for group 131, and so on); the files are
//   renamed by the data conversion and need no code. The guards of the prison
//   are in a group 1.13 has a name for and no quotes; V:R gives them files 88
//   and 89 (VRCivQuoteFile).
//   The workers of an oil rig speak from files 86 and 87 where miners speak from
//   1.13's two files (VRMinersQuoteFile). A sector is an oil rig if one of its
//   facilities has a rig manager's job (VRForemen.h).

#include "types.h"

class SOLDIERTYPE;

// TacticalCreateSoldier (Tactical/Soldier Create.cpp): a new soldier has been given
// one of 1.13's battle sound sets. Gives him V:R's set if his team or group has one.
void VRChooseBattleSoundSet( SOLDIERTYPE* pSoldier );

// PlayVoiceTaunt (Tactical/Civ Quotes.cpp): writes the folder that holds this
// soldier's voices into szFolder, ending in a backslash; the numbered folder of
// one voice comes below it. FALSE, and szFolder untouched, if V:R has no
// recordings for him.
BOOLEAN VRVoiceTauntFolder( SOLDIERTYPE* pCiv, CHAR8* szFolder );

// TellPlayerAboutNoise (Tactical/opplist.cpp): a voice taunt travels as a noise whose
// text is the name of its sound file (TAUNT_MAKE_NOISE); the merc who hears it plays
// the file. TRUE if the heard text is such a name, in 1.13's layout (VoiceTaunts\...)
// or in V:R's (Voice\...); the game then plays it. 1.13 knew only its own layout, so
// a name of V:R's was shown in the speech bubble and the log as if it were the words,
// and the recording was never heard. The old executable knew only V:R's.
// Remembers the last name it said TRUE to, for the tests.
BOOLEAN VRHeardVoiceTaunt( const CHAR8* szName );

// PossiblyStartEnemyTaunt (Tactical/Civ Quotes.cpp): TRUE if a friendly member of a
// civilian group may shout this taunt. 1.13 lets a member shout once he is hostile;
// the old executable let the groups of a list shout whether hostile or not, also at
// the player's mercs. Andrzej's choice of 5 Dec 2026 between the two: the groups of
// the old list shout while friendly too, but only at their own enemies (the army, a
// rival group, creatures), never at the player's mercs, militia or bystanders; with
// nobody aimed at, only about what happens to themselves (hit, bleeding, gas, a
// blast, blinded or deafened, reloading, out of ammunition).
BOOLEAN VRFriendlyMemberTaunts( SOLDIERTYPE* pCiv, INT32 iTauntType, SOLDIERTYPE* pTarget );

// TellPlayerAboutNoise (the merc who heard a voice taunt) and PlayVoiceTaunt (a taunt
// played without a noise, pListener NULL): shows the words of the recording, if it
// has any, as 1.13 shows a written taunt: speech bubble and message log, with the
// speaker's name if he is seen. Neither 1.13 nor the old executable had words for a
// voice taunt; Andrzej's choice of 5 Dec 2026, "lines without words, like groans or
// hurt sounds should be left without text". The words are data:
// Voice\VoiceTauntWords.txt, a line per recording, "<file under Voice><TAB><words>",
// plain ASCII, written from a transcription of the recordings
// (stock-test\tools\subtitle_voice_taunts.py). TAUNT_VOICE_SUBTITLES = FALSE in
// Taunts_Settings.ini turns them off.
void VRShowVoiceTauntWords( SOLDIERTYPE* pListener, SOLDIERTYPE* pSpeaker, const CHAR8* szFile );

// The last words shown for a voice taunt and how many have been shown, for the tests.
const CHAR16* VRLastShownVoiceTauntWords( INT32* piCount );

// Written taunts spoken in new voices (Andrzej, 5 Dec 2026: "giving voice to all
// currently unvoiced text taunts"; a few new designed voices beside V:R's recorded
// ones, a soldier keeping one voice for the whole fight). Besides V:R's recorded
// voices of his kind, a soldier may have one of the new voices in
// Voice\Written\<kind>\<NN>\ (kinds: Army\Male, Army\Female, Militia\Male,
// Militia\Female, Cockeye Thugs, Traconian Army; a voice is a numbered folder with a
// voice.txt in it). Which one is his follows from his number among all of them, as
// 1.13 chooses a voice. A soldier with a new voice does not play V:R's recordings: he
// picks a written taunt as 1.13 does (attitude, target, the merc he is aimed at, the
// line he answers) and says it in his voice: <key>.ogg in his folder, the key being
// VRWrittenTauntKey of the written text, as 8 hex digits. Its words are shown from
// Voice\VoiceTauntWords.txt like any other recording's. A written taunt without a
// recording in his voice is shown as words alone, as 1.13 does with voice taunts off.

// TRUE, and his folder in szFolder, if this soldier speaks with one of the new voices.
BOOLEAN VRWrittenTauntVoice( SOLDIERTYPE* pSoldier, CHAR8* szFolder );

// StartEnemyTaunt: TRUE if the soldier says written taunts in a new voice, so 1.13's
// written taunts are chosen for him although voice taunts are on.
BOOLEAN VRSpeaksWrittenTaunts( SOLDIERTYPE* pSoldier );

// The file key of a written taunt: FNV-1a over its letters and digits in lower case.
UINT32 VRWrittenTauntKey( const CHAR16* szText );

// StartEnemyTaunt, the written taunt chosen: says it in the soldier's new voice (as a
// noise the squad hears, like any voice taunt). FALSE if he has no new voice or the
// line is not recorded in it; 1.13 then shows the words.
BOOLEAN VRSayWrittenTaunt( SOLDIERTYPE* pCiv, const CHAR16* szText );

// The last voice taunt a merc heard (VRHeardVoiceTaunt) and how many have been heard.
const CHAR8* VRLastHeardVoiceTaunt( INT32* piCount );

// DetermineCivQuoteEntry (Tactical/Civ Quotes.cpp): TRUE if V:R has a quote file
// for this civilian where 1.13 has none; its number is written to pusQuoteFile.
BOOLEAN VRCivQuoteFile( SOLDIERTYPE* pCiv, UINT16* pusQuoteFile );

// The same function: the quote file of a miner in the loaded sector, given the one
// 1.13 has chosen.
UINT16 VRMinersQuoteFile( UINT16 usQuoteFile );

#endif
