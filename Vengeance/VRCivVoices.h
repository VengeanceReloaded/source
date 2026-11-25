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
//   child of these groups mute), and a woman keeps 1.13's set where V:R has
//   recorded only men (the old code gave her the men's).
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
//   that has men's voices only does not shout with a man's voice.
//   Who taunts at all is 1.13's rule now: any member of a civilian group once he
//   is hostile. The old executable had a list of groups.
//
// Civilian quotes (NPCData\CIV<number>.edt): what a civilian says when clicked on.
//   For a group above the fourteen of the original game 1.13 takes the number
//   from the group: twice the group number plus 10 while the group is friendly,
//   plus 11 when it is hostile. V:R's groups follow that rule with their new
//   numbers (CIV272.edt and CIV273.edt for group 131, and so on); the files are
//   renamed by the data conversion and need no code. The guards of the prison
//   are in a group 1.13 has a name for and no quotes; V:R gives them files 88
//   and 89 (VRCivQuoteFile).
//   Not ported: the quotes of oil rig workers (files 86 and 87). They need the
//   oil rig as a facility with a job of its own, which is part of V:R's mine
//   foremen and comes with them.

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

// DetermineCivQuoteEntry (Tactical/Civ Quotes.cpp): TRUE if V:R has a quote file
// for this civilian where 1.13 has none; its number is written to pusQuoteFile.
BOOLEAN VRCivQuoteFile( SOLDIERTYPE* pCiv, UINT16* pusQuoteFile );

#endif
